# BrowserCtrl

BrowserCtrl is an experimental native Windows browser built with **C++ and Chromium Embedded Framework (CEF)**. The application UI is native Win32; web content is rendered by Chromium through CEF. It does not use Electron or WebView2.

## Implemented browser features

- Multi-tab browsing with tab switching, creation, and closing
- Popup windows are redirected into managed tabs
- Omnibox supports URLs, hostnames, localhost ports, and search queries
- Back, forward, reload, and stop controls
- Find-in-page with previous/next match navigation (Ctrl+F)
- Page zoom controls with reset to 100% (Ctrl++, Ctrl+-, Ctrl+0)
- Page title and address synchronization
- Keyboard shortcuts: Ctrl+L, Ctrl+F, Ctrl+J, Ctrl+T, Ctrl+W, Ctrl+R, F5, Ctrl+plus/minus/0, Ctrl+Tab, Ctrl+Shift+Tab, Ctrl+1 through Ctrl+9, Alt+Left, and Alt+Right
- Bookmark storage and a bookmarks menu
- Browsing history storage and a history menu
- Session restore for up to 50 open tabs
- Persistent Chromium cache and session cookies
- Native download manager with per-download progress, pause, resume, cancel, URL retry, open, show-in-folder, and clear-finished actions
- Persistent history for the 100 most recent completed downloads
- Dedicated GUI and profile-storage modules

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| Ctrl+L | Focus and select the address bar |
| Ctrl+F | Focus find-in-page |
| Ctrl++ / Ctrl+- | Zoom in / out |
| Ctrl+0 | Reset zoom to 100% |
| Ctrl+J | Open downloads manager |
| Ctrl+T | Open a blank tab |
| Ctrl+W | Close the active tab |
| Ctrl+R / F5 | Reload |
| Ctrl+Tab | Next tab |
| Ctrl+Shift+Tab | Previous tab |
| Ctrl+1 ... Ctrl+9 | Select tab 1 ... 9 |
| Alt+Left | Back |
| Alt+Right | Forward |

## Requirements

- Windows 10/11, 64-bit
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.21 or newer
- A Windows x64 CEF Standard Distribution (CEF 136 or newer)

CEF is not downloaded automatically. This lets you choose the CEF build compatible with your Visual Studio toolchain.

## Get CEF

1. Open the CEF downloads page: https://cef-builds.spotifycdn.com/index.html
2. Download a Windows 64-bit Standard Distribution archive (CEF 136 or newer).
3. Extract it outside this repository, for example to C:/dev/cef.
4. Point CEF_ROOT at the extracted distribution root.

The CEF root should contain CMakeLists.txt, include, libcef_dll, Debug, Release, and Resources.

## Configure and build

Run these commands from a Visual Studio Developer PowerShell or another terminal where the Visual Studio C++ build tools are available:

    cmake -S . -B build -A x64 -DCEF_ROOT="C:/dev/cef"
    cmake --build build --config Release

The CMake post-build step copies the selected CEF configuration and shared Resources directory beside BrowserCtrl.exe.

## Profile data

The application stores its profile under:

    %LOCALAPPDATA%/BrowserCtrl/

This includes the persistent Chromium cache, bookmarks, history, and the last open tab session.

## Project layout

    BrowserCtrl/
    ├── CMakeLists.txt
    ├── README.md
    └── src/
        ├── main.cpp
        ├── client_app.h/.cpp
        ├── client_handler.h/.cpp
        ├── gui/
        │   └── browser_window.h/.cpp
        └── profile/
            └── browser_store.h/.cpp

## Current limitations and security status

**This is still an early browser prototype, not a daily-driver browser and not ready to distribute.** The Chromium sandbox is currently disabled in startup configuration and must be correctly enabled and verified before release. Do not use this build for sensitive accounts or untrusted browsing.

It does not yet include a polished settings page, password manager, extensions, sync, private browsing, site-permission controls, configurable download location, a complete bookmark/history management UI, or advanced download settings. URL retry reuses the saved URL; it cannot recreate POST/form submissions or expired signed URLs. Those are separate pieces of browser functionality still to build.

CEF and Chromium have their own license and notice requirements. Review the license files included with the CEF distribution before shipping BrowserCtrl.
