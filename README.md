# BrowserCtrl

BrowserCtrl is an experimental native Windows browser built with **C++ and Chromium Embedded Framework (CEF)**. It does not use Electron or WebView2.

## Current features

- Native Win32 application window
- CEF single-executable subprocess startup
- Embedded Chromium browser view
- Address bar with URL entry and search queries
- Back, forward, reload, and stop controls
- Address bar synchronization with the active page
- Window title synchronization with the page title
- Dedicated GUI module under src/gui for the browser window, toolbar, address bar, and interface event handling
- CMake configuration with CEF runtime/resource staging

## Requirements

- Windows 10/11, 64-bit
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.21 or newer
- A Windows x64 CEF binary distribution

CEF is not downloaded automatically. This avoids silently downloading a large Chromium distribution during configuration and lets you select the CEF version.

## Get CEF

1. Open the [CEF downloads page](https://cef-builds.spotifycdn.com/index.html).
2. Download a Windows 64-bit **Standard Distribution** archive compatible with your Visual Studio toolchain.
3. Extract it outside this repository, for example to C:/dev/cef.
4. Point CEF_ROOT at the extracted distribution root.

The CEF root should contain CMakeLists.txt, include, libcef_dll, Debug, Release, and Resources.

## Configure and build

Run these commands from a Visual Studio Developer PowerShell or another terminal where the Visual Studio C++ build tools are available:

    cmake -S . -B build -A x64 -DCEF_ROOT="C:/dev/cef"
    cmake --build build --config Release

The CMake post-build step copies the selected CEF configuration and the shared Resources directory beside BrowserCtrl.exe.

## Security status

**This is a development prototype, not a browser to use as a daily driver or distribute.** The current startup configuration disables the Chromium sandbox to simplify early integration. The sandbox must be enabled and verified before a public or production release. Do not browse untrusted sites with an experimental build.

CEF and Chromium have their own license and notice requirements. Review the license files included with the CEF distribution before shipping BrowserCtrl.

## Project layout

    BrowserCtrl/
    ├── CMakeLists.txt
    ├── README.md
    ├── .gitignore
    └── src/
        ├── main.cpp
        ├── client_app.h
        ├── client_app.cpp
        ├── client_handler.h
        ├── client_handler.cpp
        └── gui/
            ├── browser_window.h
            └── browser_window.cpp
