#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <filesystem>
#include <vector>

namespace euphoria::dx11 {
struct Render {
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swap;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> target;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> staging;
    std::vector<BYTE> pixels;
    bool Init(HWND window);
    bool Resize(UINT width=0,UINT height=0);
    void Draw();
    bool Capture(UINT x,UINT y,UINT width,UINT height,const std::filesystem::path& png={});
};
}
