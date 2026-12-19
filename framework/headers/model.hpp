#pragma once
#include "textures.hpp"
#include <d3dcompiler.h>
#include <cmath>
#include <cstring>

namespace euphoria::dx11 {
// Draws the preview figure into off-screen surfaces with a depth buffer. The camera comes from euphoria::Figure,
// so the lines of the interface and the picture agree.
struct Model {
    template<class T> using Ptr=Microsoft::WRL::ComPtr<T>;
    struct Vertex { float position[3],normal[3],uv[2]; };
    struct Header { char magic[4]; UINT vertices,indices,parts,bones; };
    struct Part { UINT first,count; };
    struct View3D { float turn[4],lens[4],place[4],tint[4]; };
    static constexpr UINT width=1280,height=1900;
    View surfaces[4],skins[5];
    Ptr<ID3D11RenderTargetView> targets[4];
    Ptr<ID3D11DepthStencilView> depth;
    Ptr<ID3D11Buffer> vertices,indices,constants;
    Ptr<ID3D11VertexShader> vertexShader;
    Ptr<ID3D11PixelShader> pixelShader;
    Ptr<ID3D11InputLayout> layout;
    Ptr<ID3D11SamplerState> sampler;
    Ptr<ID3D11RasterizerState> raster;
    Ptr<ID3D11DepthStencilState> depthState;
    Ptr<ID3D11BlendState> premultiplied;
    std::vector<Part> parts;
    static inline Model* current=nullptr;

    bool Load(HINSTANCE instance,Render& render,Textures& textures,Assets& assets){
        const auto [data,size]=Textures::Bytes(instance,301);
        Header head{};
        if(!data||size<sizeof(head))return false;
        std::memcpy(&head,data,sizeof(head));
        const size_t start=sizeof(head)+head.parts*sizeof(Part)+head.bones*12;
        if(std::memcmp(head.magic,"AGNT",4)||head.parts!=5||head.bones>64||head.vertices>200000||head.indices>2000000||
           size<start+size_t(head.vertices)*sizeof(Vertex)+size_t(head.indices)*4)return false;
        parts.resize(head.parts);
        std::memcpy(parts.data(),data+sizeof(head),head.parts*sizeof(Part));
        auto& device=*render.device.Get();
        auto buffer=[&](const void* bytes,UINT length,UINT bind,Ptr<ID3D11Buffer>& out){
            D3D11_BUFFER_DESC desc{length,D3D11_USAGE_IMMUTABLE,bind,0,0,0};
            D3D11_SUBRESOURCE_DATA init{bytes,0,0};
            return SUCCEEDED(device.CreateBuffer(&desc,&init,&out));
        };
        if(!buffer(data+start,head.vertices*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER,vertices)||
           !buffer(data+start+size_t(head.vertices)*sizeof(Vertex),head.indices*4,D3D11_BIND_INDEX_BUFFER,indices))return false;
        Bitmap image;
        for(int i=0;i<5;i++)if(!textures.Resource(instance,302+i,image)||!(skins[i]=Upload(render,image,true)))return false;
        static constexpr char shader[]=R"(
cbuffer View : register(b0) { float4 turn; float4 lens; float4 place; float4 tint; };
struct In { float3 position:POSITION; float3 normal:NORMAL; float2 uv:TEXCOORD0; };
struct Out { float4 position:SV_POSITION; float3 normal:NORMAL; float2 uv:TEXCOORD0; };
Out VS(In v) {
    Out o;
    float c=turn.x,s=turn.y,z=v.position.z+turn.z;
    float x=v.position.x*c+z*s,w=turn.w-(z*c-v.position.x*s);
    o.position=float4(w*place.x+x*lens.x,w*place.y+(v.position.y-.5)*lens.y,w*(5/4.9)-.5/4.9,w);
    o.normal=float3(v.normal.x*c+v.normal.z*s,v.normal.y,v.normal.z*c-v.normal.x*s);
    o.uv=v.uv;
    return o;
}
Texture2D skin:register(t0); SamplerState smooth:register(s0);
float4 PS(Out v):SV_TARGET {
    float3 n=normalize(v.normal);
    // almost flat light, fitted to the pixels of the reference
    float3 color=skin.Sample(smooth,v.uv).rgb*(.814-.045*n.x-.090*n.y);
    return float4(color*lerp(1,tint.rgb,tint.a),1);
})";
        Ptr<ID3DBlob> vs,ps,error;
        if(FAILED(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"VS","vs_4_0",0,0,&vs,&error))||
           FAILED(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"PS","ps_4_0",0,0,&ps,&error))||
           FAILED(device.CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&vertexShader))||
           FAILED(device.CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&pixelShader)))return false;
        const D3D11_INPUT_ELEMENT_DESC elements[]{
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}};
        if(FAILED(device.CreateInputLayout(elements,3,vs->GetBufferPointer(),vs->GetBufferSize(),&layout)))return false;
        D3D11_BUFFER_DESC uniform{sizeof(View3D),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0};
        D3D11_SAMPLER_DESC sampling{};
        sampling.Filter=D3D11_FILTER_ANISOTROPIC;
        sampling.MaxAnisotropy=4;
        sampling.AddressU=sampling.AddressV=sampling.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
        sampling.MaxLOD=D3D11_FLOAT32_MAX;
        D3D11_RASTERIZER_DESC fill{};
        fill.FillMode=D3D11_FILL_SOLID;
        fill.CullMode=D3D11_CULL_NONE;
        fill.DepthClipEnable=TRUE;
        D3D11_DEPTH_STENCIL_DESC test{};
        test.DepthEnable=TRUE;
        test.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
        test.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        D3D11_BLEND_DESC blend{};
        auto& b=blend.RenderTarget[0];
        b.BlendEnable=TRUE;
        b.SrcBlend=b.SrcBlendAlpha=D3D11_BLEND_ONE;
        b.DestBlend=b.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        if(FAILED(device.CreateBuffer(&uniform,nullptr,&constants))||FAILED(device.CreateSamplerState(&sampling,&sampler))||
           FAILED(device.CreateRasterizerState(&fill,&raster))||FAILED(device.CreateDepthStencilState(&test,&depthState))||
           FAILED(device.CreateBlendState(&blend,&premultiplied)))return false;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=width;desc.Height=height;
        desc.MipLevels=desc.ArraySize=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        for(int i=0;i<4;i++){
            Ptr<ID3D11Texture2D> texture;
            if(FAILED(device.CreateTexture2D(&desc,nullptr,&texture))||FAILED(device.CreateRenderTargetView(texture.Get(),nullptr,&targets[i]))||
               FAILED(device.CreateShaderResourceView(texture.Get(),nullptr,&surfaces[i])))return false;
            assets.figures[i]=reinterpret_cast<ImTextureID>(surfaces[i].Get());
        }
        Ptr<ID3D11Texture2D> texture;
        desc.Format=DXGI_FORMAT_D32_FLOAT;
        desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        if(FAILED(device.CreateTexture2D(&desc,nullptr,&texture))||FAILED(device.CreateDepthStencilView(texture.Get(),nullptr,&depth)))return false;
        assets.figureSize={float(width),float(height)};
        current=this;
        context=render.context.Get();
        assets.blend=[](const ImDrawList*,const ImDrawCmd*){
            current->context->OMSetBlendState(current->premultiplied.Get(),nullptr,~0u);
        };
        return true;
    }
    void Draw(const std::vector<Figure>& figures){
        ID3D11ShaderResourceView* none=nullptr;
        context->PSSetShaderResources(0,1,&none);
        for(size_t i=0;i<figures.size()&&i<4;i++){
            const auto& f=figures[i];
            const float w=f.max.x-f.min.x,h=f.max.y-f.min.y;
            constexpr float clear[4]{};
            context->ClearRenderTargetView(targets[i].Get(),clear);
            context->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
            context->OMSetRenderTargets(1,targets[i].GetAddressOf(),depth.Get());
            const View3D view{{std::cos(f.yaw),std::sin(f.yaw),Figure::axis,Figure::distance},
                {2*f.focal*f.zoom/w,2*f.focal*f.zoom/h,0,0},
                {2*(f.center.x+f.shift.x-f.min.x)/w-1,1-2*(f.center.y+f.shift.y-f.min.y)/h,0,0},
                {f.tint.x,f.tint.y,f.tint.z,f.tint.w}};
            context->UpdateSubresource(constants.Get(),0,nullptr,&view,0,0);
            const D3D11_VIEWPORT port{0,0,w*f.samples,h*f.samples,0,1};
            context->RSSetViewports(1,&port);
            context->RSSetState(raster.Get());
            context->OMSetDepthStencilState(depthState.Get(),0);
            context->OMSetBlendState(nullptr,nullptr,~0u);
            const UINT stride=sizeof(Vertex),offset=0;
            context->IASetInputLayout(layout.Get());
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            context->IASetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&offset);
            context->IASetIndexBuffer(indices.Get(),DXGI_FORMAT_R32_UINT,0);
            context->VSSetShader(vertexShader.Get(),nullptr,0);
            context->VSSetConstantBuffers(0,1,constants.GetAddressOf());
            context->PSSetShader(pixelShader.Get(),nullptr,0);
            context->PSSetConstantBuffers(0,1,constants.GetAddressOf());
            context->PSSetSamplers(0,1,sampler.GetAddressOf());
            for(size_t part=0;part<parts.size();part++){
                context->PSSetShaderResources(0,1,skins[part].GetAddressOf());
                context->DrawIndexed(parts[part].count,parts[part].first,0);
            }
        }
        context->OMSetRenderTargets(0,nullptr,nullptr);
    }
private:
    ID3D11DeviceContext* context=nullptr;
};
}
