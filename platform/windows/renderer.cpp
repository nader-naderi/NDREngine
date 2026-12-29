#include "renderer.hpp"
#include "shaders.hpp"
#include <DirectXMath.h>
#include <d3dcompiler.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace ndr::win {
namespace {
using namespace DirectX;
struct Vertex { Vec3 position,normal; };
static_assert(std::is_standard_layout_v<Instance> && sizeof(Instance)==40);
static_assert(sizeof(Vertex)==24);
void check(HRESULT hr,const char* operation) {
    if (FAILED(hr)) {
        std::ostringstream s;
        s<<operation<<" failed (HRESULT 0x"<<std::hex<<static_cast<unsigned long>(hr)<<")";
        throw std::runtime_error(s.str());
    }
}
ComPtr<ID3DBlob> compile(const char* entry,const char* profile) {
    ComPtr<ID3DBlob> code,errors;
    UINT flags=D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    flags|=D3DCOMPILE_DEBUG|D3DCOMPILE_SKIP_OPTIMIZATION;
#else
    flags|=D3DCOMPILE_OPTIMIZATION_LEVEL3;
#endif
    auto hr=D3DCompile(shaderSource,sizeof(shaderSource)-1,"embedded.hlsl",nullptr,nullptr,
        entry,profile,flags,0,code.GetAddressOf(),errors.GetAddressOf());
    if(errors) std::cerr.write(static_cast<const char*>(errors->GetBufferPointer()),
        static_cast<std::streamsize>(errors->GetBufferSize()))<<"\n";
    check(hr,"D3DCompile");
    return code;
}
std::vector<Vertex> cube() {
    std::vector<Vertex> result; result.reserve(36);
    auto face=[&](Vec3 n,Vec3 u,Vec3 v){
        Vec3 c=n*.5f;
        Vec3 a=c-u*.5f-v*.5f,b=c+u*.5f-v*.5f;
        Vec3 d=c-u*.5f+v*.5f,e=c+u*.5f+v*.5f;
        for(auto p:{a,b,e,a,e,d}) result.push_back({p,n});
    };
    face({1,0,0},{0,0,-1},{0,1,0});
    face({-1,0,0},{0,0,1},{0,1,0});
    face({0,1,0},{1,0,0},{0,0,-1});
    face({0,-1,0},{1,0,0},{0,0,1});
    face({0,0,1},{1,0,0},{0,1,0});
    face({0,0,-1},{-1,0,0},{0,1,0});
    return result;
}
}
Renderer::Renderer(const Window& w):width_(w.width()),height_(w.height()) {
    if (!width_||!height_) throw std::runtime_error("invalid initial render size");
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount=2; sd.BufferDesc.Width=width_; sd.BufferDesc.Height=height_;
    sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow=w.handle(); sd.SampleDesc.Count=1;
    sd.Windowed=TRUE; sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
    D3D_FEATURE_LEVEL requested[]={D3D_FEATURE_LEVEL_11_0};
    D3D_FEATURE_LEVEL acquired{};
    auto create=[&](D3D_DRIVER_TYPE type,UINT flags){
        return D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,flags,requested,1,
            D3D11_SDK_VERSION,&sd,swap_.ReleaseAndGetAddressOf(),
            device_.ReleaseAndGetAddressOf(),&acquired,context_.ReleaseAndGetAddressOf());
    };
    UINT flags=0;
#ifdef _DEBUG
    flags|=D3D11_CREATE_DEVICE_DEBUG;
#endif
    auto hr=create(D3D_DRIVER_TYPE_HARDWARE,flags);
    if (hr==DXGI_ERROR_SDK_COMPONENT_MISSING) hr=create(D3D_DRIVER_TYPE_HARDWARE,0);
    if (FAILED(hr)) {
        std::cerr<<"[D3D11] Hardware creation failed; trying WARP\n";
        hr=create(D3D_DRIVER_TYPE_WARP,0);
    }
    check(hr,"D3D11CreateDeviceAndSwapChain");
    ComPtr<IDXGIFactory> factory;
    check(swap_->GetParent(IID_PPV_ARGS(factory.GetAddressOf())),"GetParent DXGI factory");
    check(factory->MakeWindowAssociation(w.handle(),DXGI_MWA_NO_ALT_ENTER),"MakeWindowAssociation");
    createTargets();
    createPipeline();
}
Renderer::~Renderer() noexcept {
    if(context_) { context_->ClearState(); context_->Flush(); }
}
void Renderer::createTargets() {
    ComPtr<ID3D11Texture2D> back;
    check(swap_->GetBuffer(0,IID_PPV_ARGS(back.GetAddressOf())),"GetBuffer");
    check(device_->CreateRenderTargetView(back.Get(),nullptr,target_.ReleaseAndGetAddressOf()),"CreateRenderTargetView");
    D3D11_TEXTURE2D_DESC d{};
    d.Width=width_; d.Height=height_; d.MipLevels=1; d.ArraySize=1;
    d.Format=DXGI_FORMAT_D24_UNORM_S8_UINT; d.SampleDesc.Count=1;
    d.Usage=D3D11_USAGE_DEFAULT; d.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    check(device_->CreateTexture2D(&d,nullptr,depth_.ReleaseAndGetAddressOf()),"CreateTexture2D depth");
    check(device_->CreateDepthStencilView(depth_.Get(),nullptr,depthView_.ReleaseAndGetAddressOf()),"CreateDepthStencilView");
}
void Renderer::resize(unsigned w,unsigned h) {
    if (!w||!h||(w==width_&&h==height_)) return;
    context_->OMSetRenderTargets(0,nullptr,nullptr);
    target_.Reset(); depthView_.Reset(); depth_.Reset();
    check(swap_->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"ResizeBuffers");
    width_=w; height_=h; createTargets();
}
void Renderer::createPipeline() {
    auto vertex=compile("VSMain","vs_5_0"),pixel=compile("PSMain","ps_5_0");
    check(device_->CreateVertexShader(vertex->GetBufferPointer(),vertex->GetBufferSize(),nullptr,vs_.GetAddressOf()),"CreateVertexShader");
    check(device_->CreatePixelShader(pixel->GetBufferPointer(),pixel->GetBufferSize(),nullptr,ps_.GetAddressOf()),"CreatePixelShader");
    D3D11_INPUT_ELEMENT_DESC elements[]={
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"INSTANCEPOS",0,DXGI_FORMAT_R32G32B32_FLOAT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"INSTANCESCALE",0,DXGI_FORMAT_R32G32B32_FLOAT,1,12,D3D11_INPUT_PER_INSTANCE_DATA,1},
        {"INSTANCECOLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,24,D3D11_INPUT_PER_INSTANCE_DATA,1}
    };
    check(device_->CreateInputLayout(elements,5,vertex->GetBufferPointer(),vertex->GetBufferSize(),layout_.GetAddressOf()),"CreateInputLayout");
    auto mesh=cube(); vertexCount_=static_cast<unsigned>(mesh.size());
    D3D11_BUFFER_DESC b{}; b.ByteWidth=static_cast<UINT>(mesh.size()*sizeof(Vertex));
    b.Usage=D3D11_USAGE_IMMUTABLE; b.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{}; data.pSysMem=mesh.data();
    check(device_->CreateBuffer(&b,&data,vertices_.GetAddressOf()),"CreateBuffer vertices");
    b={}; b.ByteWidth=sizeof(XMFLOAT4X4); b.Usage=D3D11_USAGE_DEFAULT;
    b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    check(device_->CreateBuffer(&b,nullptr,camera_.GetAddressOf()),"CreateBuffer camera");
    D3D11_RASTERIZER_DESC r{};
    r.FillMode=D3D11_FILL_SOLID; r.CullMode=D3D11_CULL_NONE;
    r.DepthClipEnable=TRUE;
    check(device_->CreateRasterizerState(&r,raster_.GetAddressOf()),"CreateRasterizerState");
}
void Renderer::ensureCapacity(std::size_t count) {
    if (count<=capacity_) return;
    constexpr auto maxCount=std::numeric_limits<UINT>::max()/sizeof(Instance);
    if (count>maxCount) throw std::length_error("instance buffer too large");
    const auto newCapacity=std::min(maxCount,std::max(count,std::max<std::size_t>(1024,capacity_*2ull)));
    D3D11_BUFFER_DESC b{};
    b.ByteWidth=static_cast<UINT>(newCapacity*sizeof(Instance));
    b.Usage=D3D11_USAGE_DYNAMIC; b.BindFlags=D3D11_BIND_VERTEX_BUFFER;
    b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    ComPtr<ID3D11Buffer> next;
    check(device_->CreateBuffer(&b,nullptr,next.GetAddressOf()),"CreateBuffer instances");
    instances_=std::move(next); capacity_=static_cast<unsigned>(newCapacity);
}
bool Renderer::visible() {
    auto hr=swap_->Present(0,DXGI_PRESENT_TEST);
    if(hr==DXGI_STATUS_OCCLUDED) return false;
    check(hr,"Present test"); return true;
}
bool Renderer::draw(std::span<const Instance> items,float orbit,float distance,bool vsync) {
    if (!width_||!height_) return false;
    auto* target=target_.Get();
    context_->OMSetRenderTargets(1,&target,depthView_.Get());
    constexpr float clear[]={.025f,.045f,.075f,1.f};
    context_->ClearRenderTargetView(target,clear);
    context_->ClearDepthStencilView(depthView_.Get(),D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL,1,0);
    D3D11_VIEWPORT viewport{0,0,static_cast<float>(width_),static_cast<float>(height_),0,1};
    context_->RSSetViewports(1,&viewport);
    context_->RSSetState(raster_.Get());
    if (!items.empty()) {
        ensureCapacity(items.size());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        check(context_->Map(instances_.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Map instances");
        std::memcpy(mapped.pData,items.data(),items.size_bytes());
        context_->Unmap(instances_.Get(),0);
        auto eye=XMVectorSet(std::sin(orbit)*distance,distance*.68f,std::cos(orbit)*distance,1);
        auto view=XMMatrixLookAtLH(eye,XMVectorZero(),XMVectorSet(0,1,0,0));
        auto projection=XMMatrixPerspectiveFovLH(XM_PIDIV4,
            static_cast<float>(width_)/static_cast<float>(height_),.1f,600.f);
        XMFLOAT4X4 vp; XMStoreFloat4x4(&vp,view*projection);
        context_->UpdateSubresource(camera_.Get(),0,nullptr,&vp,0,0);
        ID3D11Buffer* buffers[]={vertices_.Get(),instances_.Get()};
        const UINT strides[]={sizeof(Vertex),sizeof(Instance)},offsets[]={0,0};
        context_->IASetVertexBuffers(0,2,buffers,strides,offsets);
        context_->IASetInputLayout(layout_.Get());
        context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context_->VSSetShader(vs_.Get(),nullptr,0);
        ID3D11Buffer* cb=camera_.Get(); context_->VSSetConstantBuffers(0,1,&cb);
        context_->PSSetShader(ps_.Get(),nullptr,0);
        context_->DrawInstanced(vertexCount_,static_cast<UINT>(items.size()),0,0);
    }
    auto hr=swap_->Present(vsync?1:0,0);
    if(hr==DXGI_STATUS_OCCLUDED) return false;
    check(hr,"Present"); return true;
}
}
