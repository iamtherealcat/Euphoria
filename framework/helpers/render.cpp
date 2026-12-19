#include "../headers/render.hpp"
#include <wincodec.h>
#include <cstring>
#include "../../thirdparty/imgui/imgui.h"
#include "../../thirdparty/imgui/imgui_impl_dx11.h"

namespace euphoria::dx11 {
using Microsoft::WRL::ComPtr;
bool Render::Init(HWND window) {
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount=2;
    desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow=window;
    desc.SampleDesc.Count=1;
    desc.Windowed=TRUE;
    desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    auto create=[&](D3D_DRIVER_TYPE type) {
        return D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
            &desc,swap.ReleaseAndGetAddressOf(),device.ReleaseAndGetAddressOf(),nullptr,
            context.ReleaseAndGetAddressOf());
    };
    if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE)) && FAILED(create(D3D_DRIVER_TYPE_WARP))) return false;
    return Resize();
}
bool Render::Resize(UINT width,UINT height) {
    target.Reset();
    staging.Reset();
    context->OMSetRenderTargets(0,nullptr,nullptr);
    if(width && height && FAILED(swap->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0))) return false;
    ComPtr<ID3D11Texture2D> buffer;
    return SUCCEEDED(swap->GetBuffer(0,IID_PPV_ARGS(&buffer))) &&
           SUCCEEDED(device->CreateRenderTargetView(buffer.Get(),nullptr,&target));
}
void Render::Draw() {
    constexpr float clear[]={10.f/255,11.f/255,14.f/255,1};
    context->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);
    context->ClearRenderTargetView(target.Get(),clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
bool Render::Capture(UINT x,UINT y,UINT width,UINT height,const std::filesystem::path& png) {
    ComPtr<ID3D11Texture2D> buffer;
    if(FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&buffer)))) return false;
    D3D11_TEXTURE2D_DESC desc{};
    buffer->GetDesc(&desc);
    if(x+width>desc.Width || y+height>desc.Height) return false;
    if(!staging) {
        desc.Usage=D3D11_USAGE_STAGING;
        desc.BindFlags=0;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        desc.MiscFlags=0;
        if(FAILED(device->CreateTexture2D(&desc,nullptr,&staging))) return false;
    }
    context->CopyResource(staging.Get(),buffer.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if(FAILED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped))) return false;
    const UINT stride=width*4;
    pixels.resize(stride*height);
    for(UINT j=0;j<height;++j) {
        const auto* src=static_cast<BYTE*>(mapped.pData)+(y+j)*mapped.RowPitch+4*x;
        std::memcpy(pixels.data()+j*stride,src,stride);
    }
    context->Unmap(staging.Get(),0);
    if(png.empty()) {
        DWORD written=0;
        const HANDLE pipe=GetStdHandle(STD_OUTPUT_HANDLE);
        return GetFileType(pipe)==FILE_TYPE_PIPE &&
            WriteFile(pipe,pixels.data(),static_cast<DWORD>(pixels.size()),&written,nullptr) && written==pixels.size();
    }
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    for(size_t i=0;i<pixels.size();i+=4) std::swap(pixels[i],pixels[i+2]);
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(png.c_str(),GENERIC_WRITE)) &&
        SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) &&
        SUCCEEDED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
        SUCCEEDED(frame->SetSize(width,height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
        IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA) &&
        SUCCEEDED(frame->WritePixels(height,stride,static_cast<UINT>(pixels.size()),pixels.data())) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
}
