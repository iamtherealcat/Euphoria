# Euphoria

![Euphoria interface on the Code Engine background](docs/preview.png)

A point selector and a drag-and-drop layout editor show how individual settings affect a character preview.

Built with Dear ImGui and C++ for Windows. All controls operate locally on the interface and its sample data.

## Try it

1. In **Aim**, select individual points on the figure. Open the key field and compare **Toggle** with **Hold**.
2. Under **Players**, expand **ESP elements**. Drag a label onto the preview, then move it between existing labels or to another edge.
3. Select an element and press **Delete** or drag it to the bin. Press **Insert** to hide or restore the interface.

## Build on Windows

Install **Visual Studio 2026** with **Desktop development with C++**, the x64 MSVC toolchain, and a Windows SDK. The project uses C++20 and DirectX 11.

Open [Euphoria.sln](Euphoria.sln), select **Release | x64** and press **Ctrl+F5**. The build writes to `bin/Release/Euphoria.exe`.

To run the optional offline check, open PowerShell 7 in the repository root.

```powershell
.\build.ps1 -Test
```

Start reading the code in [framework/helpers/preview.cpp](framework/helpers/preview.cpp).

## Source layout

- [framework/gui.cpp](framework/gui.cpp) contains the main interface implementation. [framework/main.cpp](framework/main.cpp) hosts the Win32 application.
- [Widgets](framework/widgets) and [helpers](framework/helpers) implement the controls and drawing utilities. [Headers](framework/headers) expose their interfaces.
- [Data](framework/data) holds the resources. [Settings](framework/settings) includes the Visual Studio property sheet.
- [Dear ImGui](thirdparty/imgui) ships with its [license](thirdparty/imgui/LICENSE.txt).

## Design reference and rights

This independent UI recreation is based on [I Built a Custom ImGui Cheat Menu for a Client](https://www.youtube.com/watch?v=Tt7Gmqd68Ls) by Lyapos Designer. The Aim and ESP views share a rotating 3D figure rendered with DirectX 11. The model and five textures in `framework/data/model` come from Valve’s Counter-Strike 2 FBI agent (`ctm_fbi_variantc`). Rights to these assets remain with Valve. The original ROB RUN inventory icons are omitted and the text uses Inter.

This unofficial study grants no rights to the reference, artwork or trademarks. Check the separate license terms for Dear ImGui, fonts and other dependencies before redistribution.
