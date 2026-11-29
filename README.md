# BrowserCtrl

BrowserCtrl is a native Windows browser built with **C++ and Chromium Embedded Framework (CEF)**. It is not based on Electron or WebView2.

## Current status

This is the initial application scaffold:

- Native Win32 window and address bar
- CEF subprocess entry point and initialization
- Embedded browser view with navigation
- Browser view resizing with the main window
- CMake-based build configuration

## Requirements

- Windows 10/11, 64-bit
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.21 or newer
- A matching **Windows x64 CEF binary distribution**

CEF is not downloaded automatically by this project. This avoids silently downloading a large Chromium distribution during configuration and lets you choose the CEF version.

## Get CEF

1. Open the [CEF downloads page](https://cef-builds.spotifycdn.com/index.html).
2. Download a Windows 64-bit **Standard Distribution** archive. Choose a CEF build compatible with your installed Visual Studio toolchain.
3. Extract it somewhere outside this repository, for example `C:\\dev\\cef`.
4. Configure the project with `CEF_ROOT` pointing to that extracted directory.

The extracted CEF directory should contain `CMakeLists.txt`, `include\\`, `libcef_dll\\`, and `cmake\\`.

## Configure and build

From a Visual Studio Developer PowerShell or a terminal with the Visual Studio C++ build tools available:

```powershell
cmake -S . -B build -A x64 -DCEF_ROOT="C:/dev/cef"
cmake --build build --config Release
```

If CMake cannot locate CEF, verify that `CEF_ROOT` points to the extracted distribution root, not its `include` or `Release` subdirectory.

The exact CEF runtime DLLs and resource files must be present beside the built executable (or in the layout expected by the selected CEF distribution). Runtime staging is the next build-system task; this starter intentionally does not copy an assumed set of version-specific CEF files.

## Project layout

```
BrowserCtrl/
├── CMakeLists.txt
├── README.md
├── .gitignore
└── src/
    ├── main.cpp
    ├── client_app.h
    ├── client_app.cpp
    ├── client_handler.h
    └── client_handler.cpp
```

## Notes

- CEF and Chromium are distributed under their respective licenses. Review the license files included with the CEF distribution before shipping BrowserCtrl.
- Do not commit the extracted CEF distribution or generated build directory to this repository.
- This is an early development scaffold, not yet a distributable browser package.
