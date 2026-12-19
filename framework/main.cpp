#include "headers/menu.hpp"
#include "headers/render.hpp"
#include "headers/textures.hpp"
#include "headers/model.hpp"
#include "tests/replay.hpp"
#include "../thirdparty/imgui/imgui_impl_win32.h"
#include "../thirdparty/imgui/imgui_impl_dx11.h"
#include <windows.h>
#include <shellapi.h>
#include <filesystem>
#include <string>
#include <string_view>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
namespace {
using namespace euphoria;
UINT width=0,height=0;

struct Options {
    std::wstring mode,scene;       // --capture, --replay or --widgets; another background picture
    std::vector<int> frames;       // --frames 600,960: replaces the list of captured frames
};

LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(ImGui::GetCurrentContext()&&ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp))return 1;
    if(msg==WM_SIZE&&wp!=SIZE_MINIMIZED){
        width=LOWORD(lp);
        height=HIWORD(lp);
        return 0;
    }
    if(msg==WM_DESTROY){
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

std::filesystem::path Output(){
    std::wstring name(32768,L'\0');
    const auto n=GetModuleFileNameW(nullptr,name.data(),static_cast<DWORD>(name.size()));
    if(!n||n>=name.size())return {};
    name.resize(n);
    return std::filesystem::path(name).parent_path().parent_path()/L"work"/L"previews";
}

// Every text role is baked at the size it has on screen, so a new window size bakes the atlas again.
bool LoadFonts(HINSTANCE instance,Assets& assets,float scale){
    auto* atlas=ImGui::GetIO().Fonts;
    atlas->Clear();
    static constexpr ImWchar symbols[]{0xe000,0xe0ff,0};
    for(int i=0;i<FaceCount;i++){
        const int file=i>=Icons?103:i==Title||i==Brand?102:101;
        const auto [data,size]=dx11::Textures::Bytes(instance,file);
        if(!data)return false;
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas=false;
        cfg.OversampleH=3;
        cfg.OversampleV=2;
        cfg.RasterizerMultiply=i==Body||i==Nav||i==Key?1.12f:i==Small?1.06f:i==Title||i==Brand?1.04f:1.f;   // stroke weight of the reference
        const float px=faceSize[i]*scale;
        // Use the same embedded fonts as the offline replay on every machine.
        ImFont* font=atlas->AddFontFromMemoryTTF(const_cast<BYTE*>(data),static_cast<int>(size),px,&cfg,i>=Icons?symbols:nullptr);
        if(!(assets.fonts[i]=font))return false;
    }
    return atlas->Build();
}

struct Client {
    HINSTANCE instance;
    dx11::Render render;
    dx11::Textures textures;
    dx11::Model model;
    Assets assets;
    float baked=0;
    // returns false only when the resources are damaged
    bool Fonts(Menu& menu,ImVec2 display){
        const float scale=std::max(.1f,std::min(display.x/1920,display.y/1080));
        if(std::abs(scale-baked)<.002f)return true;
        baked=scale;
        ImGui_ImplDX11_InvalidateDeviceObjects();
        if(!LoadFonts(instance,assets,scale))return false;
        menu.Use(assets);
        return true;
    }
    void Draw(Menu& menu){
        ImGui::Render();
        model.Draw(menu.figures);
        render.Draw();
    }
};

int Preview(Client& client,Menu& menu,const Options& options){
    const bool movie=options.mode==L"--replay";
    const auto root=Output();
    std::error_code ec;
    if(root.empty())return 5;
    std::filesystem::create_directories(root,ec);
    if(ec)return 5;
    struct Shot { int n; std::wstring name; bool wide; };
    std::vector<Shot> shots{
        {40,L"desktop",true},{620,L"aim",false},{1250,L"colour",false},{1700,L"key",false},{2100,L"aim-scrolled",false},
        {2330,L"points",false},{2690,L"variation",false},{2780,L"players",false},{3070,L"drag",false},{3290,L"box-3d",false},
        {3470,L"tray",false},{4060,L"nested-colour",false},{4400,L"reorder",false},{4700,L"bar",false},{5270,L"circle",false},
        {5460,L"circle-drag",false},{5820,L"police",false},{5890,L"citizen",false},{5960,L"object",false},{6200,L"offscreen",false},
        {6280,L"character",false},{6420,L"bag",false},{6600,L"weapon",false},{6670,L"custom",false},{6815,L"friends",false},
        {6890,L"functions",false},{6950,L"settings",false},{7110,L"functions-scrolled",false}};
    if(!options.frames.empty()){
        shots.clear();
        for(int n:options.frames)shots.push_back({n,L"frame-"+std::to_wstring(n),true});
    }
    ImGui::GetStyle().MouseCursorScale=.75f;         // the reference is a reduced recording
    for(int step=0;step<tests::steps;step++){
        tests::Input(menu,step);
        if(!client.Fonts(menu,ImGui::GetIO().DisplaySize))return 3;
        ImGui_ImplDX11_NewFrame();
        ImGui::GetIO().MouseDrawCursor=movie||!options.frames.empty();
        ImGui::NewFrame();
        menu.Draw();
        const bool whole=step%3==0;
        const Shot* shot=nullptr;
        for(const auto& s:shots)if(whole&&s.n==step/3)shot=&s;
        if(!whole||(!movie&&!shot)){ImGui::Render();continue;}
        client.Draw(menu);
        const auto p=menu.state.pos,s=menu.Size();
        const bool wide=movie||shot->wide;
        if(!client.render.Capture(wide?0:UINT(p.x)-4,wide?0:UINT(p.y)-4,wide?1920:UINT(s.x)+9,wide?1080:UINT(s.y)+9,
              movie?std::filesystem::path{}:root/(shot->name+L".png")))return movie?6:7;
    }
    return menu.state.page==Functions?0:8;
}

int Run(HINSTANCE instance,const Options& options){
    const bool playback=options.mode==L"--capture"||options.mode==L"--replay";
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc);
    wc.style=CS_CLASSDC;
    wc.lpfnWndProc=WindowProc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.lpszClassName=L"EuphoriaImGuiPreview";
    if(!RegisterClassExW(&wc))return 1;
    HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"Euphoria",playback?WS_POPUP:WS_OVERLAPPEDWINDOW,
        playback?0:CW_USEDEFAULT,playback?0:CW_USEDEFAULT,playback?1920:1600,playback?1080:940,
        nullptr,nullptr,instance,nullptr);
    if(!hwnd)return 1;
    Client client{instance};
    auto& render=client.render;
    if(!render.Init(hwnd))return 2;
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    if(!LoadFonts(instance,client.assets,client.baked=1))return 3;
    if(!ImGui_ImplWin32_Init(hwnd)||!ImGui_ImplDX11_Init(render.device.Get(),render.context.Get()))return 4;
    if(!client.textures.Load(instance,render,client.assets,options.scene.empty()?nullptr:options.scene.c_str()))return 9;
    if(!client.model.Load(instance,render,client.textures,client.assets))return 10;
    int status=0;
    {
        Menu menu(client.assets);
        if(playback)status=Preview(client,menu,options);
        else{
            ShowWindow(hwnd,SW_MAXIMIZE);
            bool running=true;
            while(running){
                MSG msg{};
                while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                    if(msg.message==WM_QUIT)running=false;
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
                if(!running)break;
                if(IsIconic(hwnd)){WaitMessage();continue;}
                if(width&&height){
                    if(!render.Resize(width,height)){status=2;break;}
                    width=height=0;
                }
                RECT client_area{};
                GetClientRect(hwnd,&client_area);
                if(!client.Fonts(menu,{float(client_area.right),float(client_area.bottom)})){status=3;break;}
                ImGui_ImplDX11_NewFrame();
                ImGui_ImplWin32_NewFrame();
                ImGui::NewFrame();
                if(options.mode==L"--widgets"&&!io.WantTextInput)
                    for(int i=0;i<PageCount;i++)if(ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_F1+i),false))menu.Select(i);
                menu.Draw();
                client.Draw(menu);
                const auto hr=render.swap->Present(1,0);
                if(hr==DXGI_STATUS_OCCLUDED)Sleep(60);
                else if(FAILED(hr)){status=2;break;}
            }
        }
    }
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if(IsWindow(hwnd))DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName,instance);
    return status;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    Options options;
    int count=0;
    if(wchar_t** args=CommandLineToArgvW(GetCommandLineW(),&count)){
        for(int i=1;i<count;i++){
            const std::wstring_view arg=args[i];
            if(arg==L"--scene"&&i+1<count)options.scene=args[++i];
            else if(arg==L"--frames"&&i+1<count){
                for(wchar_t* at=args[++i];*at;){
                    wchar_t* end=at;
                    options.frames.push_back(static_cast<int>(std::wcstol(at,&end,10)));
                    at=*end?end+1:end;
                }
            }else options.mode=arg;
        }
        LocalFree(args);
    }
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    const int result=Run(instance,options);
    CoUninitialize();
    return result;
}
