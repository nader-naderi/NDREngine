#pragma once
namespace ndr::win {
// Original HLSL, embedded so the demo needs no asset files or working-directory assumptions.
inline constexpr char shaderSource[]=R"HLSL(
cbuffer Camera : register(b0) { row_major float4x4 viewProjection; };
struct VSIn {
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 offset : INSTANCEPOS;
    float3 scale : INSTANCESCALE;
    float4 color : INSTANCECOLOR;
};
struct VSOut {
    float4 position : SV_Position;
    float3 normal : NORMAL;
    float4 color : COLOR0;
    float3 world : TEXCOORD0;
};
VSOut VSMain(VSIn v) {
    VSOut o;
    o.world=v.position*v.scale+v.offset;
    o.position=mul(float4(o.world,1),viewProjection);
    o.normal=normalize(v.normal/max(abs(v.scale),0.0001));
    o.color=v.color;
    return o;
}
float4 PSMain(VSOut i) : SV_Target {
    float light=saturate(dot(normalize(i.normal),normalize(float3(-0.45,0.8,0.32))));
    float3 rgb=i.color.rgb*(0.32+0.68*light);
    // Procedural ground grid; distinguish only near the floor.
    if (i.world.y<0.015 && i.normal.y>0.9) {
        float2 g=abs(frac(i.world.xz*0.25-0.5)-0.5);
        float line=1-smoothstep(0.0,0.025,min(g.x,g.y));
        rgb=lerp(rgb,rgb+float3(0.08,0.11,0.13),line);
    }
    return float4(rgb,1);
}
)HLSL";
}
