#pragma once
#include "window.hpp"
#include "ndr/scene.hpp"
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <span>

namespace ndr::win {
using Microsoft::WRL::ComPtr;
class Renderer {
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IDXGISwapChain> swap_;
    ComPtr<ID3D11RenderTargetView> target_;
    ComPtr<ID3D11Texture2D> depth_;
    ComPtr<ID3D11DepthStencilView> depthView_;
    ComPtr<ID3D11VertexShader> vs_;
    ComPtr<ID3D11PixelShader> ps_;
    ComPtr<ID3D11InputLayout> layout_;
    ComPtr<ID3D11Buffer> vertices_,instances_,camera_;
    ComPtr<ID3D11RasterizerState> raster_;
    unsigned width_{},height_{},vertexCount_{},capacity_{};
    void createTargets();
    void createPipeline();
    void ensureCapacity(std::size_t count);
public:
    explicit Renderer(const Window& window);
    ~Renderer() noexcept;
    Renderer(const Renderer&)=delete;
    Renderer& operator=(const Renderer&)=delete;
    void resize(unsigned width,unsigned height);
    // Returns false if the swap chain reports that the window is occluded.
    bool draw(std::span<const Instance> instances,float orbit,float distance,bool vsync);
    bool visible();
};
}
