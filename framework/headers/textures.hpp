#pragma once
#include "render.hpp"
#include <wincodec.h>
#include <algorithm>
#include "menu.hpp"

namespace euphoria::dx11 {
using View=Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>;
struct Bitmap { UINT width=0,height=0; std::vector<BYTE> pixels; };   // RGBA

inline bool Decode(IWICBitmapDecoder* decoder,IWICImagingFactory* factory,Bitmap& out){
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> convert;
    if(FAILED(decoder->GetFrame(0,&frame))||FAILED(factory->CreateFormatConverter(&convert))||
       FAILED(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))||
       FAILED(convert->GetSize(&out.width,&out.height))||!out.width||!out.height||out.width>8192||out.height>8192)return false;
    out.pixels.resize(size_t(out.width)*out.height*4);
    return SUCCEEDED(convert->CopyPixels(nullptr,out.width*4,UINT(out.pixels.size()),out.pixels.data()));
}
inline View Upload(Render& render,const Bitmap& image,bool mips){
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=image.width;desc.Height=image.height;
    desc.ArraySize=desc.SampleDesc.Count=1;
    desc.MipLevels=mips?0:1;
    desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|(mips?D3D11_BIND_RENDER_TARGET:0);
    desc.MiscFlags=mips?D3D11_RESOURCE_MISC_GENERATE_MIPS:0;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    View view;
    if(FAILED(render.device->CreateTexture2D(&desc,nullptr,&texture)))return {};
    render.context->UpdateSubresource(texture.Get(),0,nullptr,image.pixels.data(),image.width*4,0);
    if(FAILED(render.device->CreateShaderResourceView(texture.Get(),nullptr,&view)))return {};
    if(mips)render.context->GenerateMips(view.Get());
    return view;
}
// Small blurred copy for the glass: average blocks of 4x4 pixels, then three box passes in each direction.
inline Bitmap Blur(const Bitmap& image,int radius){
    Bitmap out{image.width/4,image.height/4,{}};
    const int w=int(out.width),h=int(out.height);
    std::vector<float> a(size_t(w)*h*3),b(a.size());
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int k=0;k<3;k++){
        int sum=0;
        for(int v=0;v<4;v++)for(int u=0;u<4;u++)sum+=image.pixels[(size_t(y*4+v)*image.width+x*4+u)*4+k];
        a[(size_t(y)*w+x)*3+k]=float(sum)/16;
    }
    auto pass=[&](int lines,int length,size_t line,size_t step){
        for(int i=0;i<lines;i++)for(int k=0;k<3;k++){
            auto at=[&](int n)->float{return a[size_t(i)*line+size_t(std::clamp(n,0,length-1))*step+k];};
            float sum=0;
            for(int n=-radius;n<=radius;n++)sum+=at(n);
            for(int n=0;n<length;n++){
                b[size_t(i)*line+size_t(n)*step+k]=sum/float(2*radius+1);
                sum+=at(n+radius+1)-at(n-radius);
            }
        }
        std::swap(a,b);
    };
    for(int i=0;i<3;i++){pass(h,w,size_t(w)*3,3);pass(w,h,3,size_t(w)*3);}
    out.pixels.resize(size_t(w)*h*4);
    for(size_t i=0;i<size_t(w)*h;i++){
        for(int k=0;k<3;k++)out.pixels[i*4+k]=BYTE(std::clamp(a[i*3+k]+.5f,0.f,255.f));
        out.pixels[i*4+3]=255;
    }
    return out;
}
struct Textures {
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    View scene,glass;
    bool Resource(HINSTANCE instance,int id,Bitmap& image){
        const auto [data,size]=Bytes(instance,id);
        Microsoft::WRL::ComPtr<IWICStream> stream;
        Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
        return data&&SUCCEEDED(factory->CreateStream(&stream))&&SUCCEEDED(stream->InitializeFromMemory(const_cast<BYTE*>(data),size))&&
            SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder))&&Decode(decoder.Get(),factory.Get(),image);
    }
    static std::pair<const BYTE*,DWORD> Bytes(HINSTANCE instance,int id){
        const HRSRC info=FindResourceW(instance,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!info)return {};
        return {static_cast<const BYTE*>(LockResource(LoadResource(instance,info))),SizeofResource(instance,info)};
    }
    // Another picture can stand in for the built-in scene, for example while comparing with the reference.
    bool Load(HINSTANCE instance,Render& render,Assets& assets,const wchar_t* picture){
        if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return false;
        Bitmap image;
        if(picture){
            Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
            if(FAILED(factory->CreateDecoderFromFilename(picture,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder))||
               !Decode(decoder.Get(),factory.Get(),image))return false;
        }else if(!Resource(instance,401,image))return false;
        scene=Upload(render,image,false);
        glass=Upload(render,Blur(image,3),false);
        assets.scene=reinterpret_cast<ImTextureID>(scene.Get());
        assets.glass=reinterpret_cast<ImTextureID>(glass.Get());
        return scene&&glass;
    }
};
}
