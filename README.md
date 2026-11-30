# Northstar

Northstar is an experimental native Windows browser built with **C++ and Chromium Embedded Framework (CEF)**. The application UI is native Win32; web content is rendered by Chromium through CEF. It does not use Electron or WebView2.

## Browser features

- Multi-tab browsing with a native tab strip, tab switching, creation, and closing
- Compact icon-led browser toolbar with a tab strip, responsive navigation actions, and hover tooltips
- File, Edit, View, History, Bookmarks, Tools, and Help commands are grouped in the toolbar menu
- Shared dark Fluent-inspired Win32 theme with custom tabs, rounded buttons, and card-style settings panels
- Report-style download and extension lists with selectable rows and separate status and detail columns
- Popup windows are redirected into managed tabs and retain the source tab's request context
- Omnibox supports URLs, hostnames, localhost ports, and search queries
- Back, forward, reload, and stop controls
- Find-in-page, page zoom, and keyboard shortcuts
- Bookmarks, browsing history, and session restore
- Persistent normal-profile Chromium cache and cookies
- Native download manager with progress, pause, resume, cancel, retry, open, show-in-folder, and clear-finished actions
- Private tabs with isolated in-memory CEF request contexts
- Unpacked CEF extension discovery and loading
- Built-in network-level ad and tracker request blocking with persistent custom rules and preferences
- Windows VPN profile discovery, connect, and disconnect through Windows RAS
- Live toolbar indicator that polls Windows-reported VPN connection state and opens the VPN manager
- Native password manager with a locally DPAPI-encrypted vault and cryptographically random password generation
- Navigable settings center with General, On startup, and About sections

## Password manager and settings

Open **Menu → Tools → Password manager...** to add, edit, remove, reveal, copy, or generate password entries. The vault is stored in `%LOCALAPPDATA%/BrowserCtrl/password-vault.bin` and encrypted with Windows DPAPI for the current Windows user. The vault is decrypted only while its window is open and is cleared from the application's in-memory model when that window closes.

**Security limitation:** this first version does not use a separate master password, does not sync, and does not automatically fill website forms. DPAPI ties the encrypted file to the Windows user account; it is not a defense against malware or another process already running as that same user. Copying a password places it on the Windows clipboard, where it remains until another application replaces or clears it. Northstar is still an experimental browser and should not be used for sensitive accounts until its Chromium sandbox and Windows build are properly verified.

Open **Menu → Tools → Settings...** to choose an HTTP or HTTPS home page and whether startup restores the previous session or opens the home page. The settings center has General, On startup, and About sections with a persistent sidebar and card-style content panel. New tabs use the configured home page. Settings are stored separately in `%LOCALAPPDATA%/BrowserCtrl/settings.ini`; changing the startup option affects the next launch.

## Private browsing

Use the **Private** toolbar button or press **Ctrl+Shift+N** to open a private tab.

Private tabs use a separate CEF request context with an empty cache path. Their cookies, cache, and site storage are not written to the normal profile. Private tab URLs are excluded from browsing history and session restore, and private download records are not written to the persistent download history. Popups opened by a private tab retain that tab's private request context.

Private browsing is local-device privacy, not anonymity. Websites, network operators, and services you sign in to may still observe activity. Files explicitly downloaded remain on disk, and bookmarks explicitly created from private tabs are saved to the normal profile. Close all private tabs to release their in-memory browsing context.

## Extensions

BrowserCtrl scans this folder at startup:

    %LOCALAPPDATA%/BrowserCtrl/Extensions/

Place each unpacked extension in its own subfolder. Each extension folder must contain a manifest.json at its root. Open **Extensions** in the toolbar to manage unpacked extensions. Choose **Install folder...** and select a folder containing a root `manifest.json`; BrowserCtrl copies it into the managed Extensions directory. Each extension can be enabled or disabled, removed from the active set, or opened in File Explorer. Disabled extensions are marked with a BrowserCtrl metadata file and are omitted from the next startup load list. Removed extension files are moved to a sibling `RemovedExtensions` folder so the running Chromium process does not lose files it may still be using.

Extension changes are saved immediately but take effect after restarting Northstar because CEF receives extension paths during process startup. Northstar validates bounded `manifest.json` files, displays the manifest version and extension version, and labels Manifest V2 as legacy. Use **API support** in the Extensions window to open CEF's `chrome://extensions-support` page and inspect the APIs exposed by the exact CEF build in use. Manifest V3 support still depends on the specific APIs an extension requires; a valid MV3 manifest does not guarantee that every Chrome API is available.

Northstar does not install directly from the Chrome Web Store, download CRX packages, or install ZIP archives. Use a trusted unpacked extension folder for local installation. The Chrome Web Store's Manifest V2 retirement and CEF's own API coverage mean compatibility is not equivalent to Google Chrome. Only use extensions from sources you trust.

## Ad blocking

Northstar's ad blocker is enabled by default. It filters matching HTTP(S) subresource requests in CEF before they reach the network loader, using a small built-in host-domain list plus custom block rules. Navigations in every frame and downloads are excluded. Open **Tools → Ad blocking...** to enable or disable filtering, add blocked domains, add allowlist exceptions, and remove custom entries. Custom block and allow rules are saved locally in `%LOCALAPPDATA%/BrowserCtrl/adblock-rules.txt` and loaded on startup. Allowlist entries take precedence over both built-in and custom block rules and match the exact domain plus its subdomains. The enabled/disabled preference and custom rules are saved locally. This is an initial host-list filter, not a full EasyList-compatible engine; it does not remove cosmetic page elements, and some ads may still appear.

## VPN integration

The **VPN: Off / VPN: On** toolbar indicator polls Windows' reported RAS connection state every five seconds; select it to open the VPN manager. Open **Tools → VPN status...** to view saved Windows VPN profiles, connect, disconnect, manually refresh connection status, or open Windows VPN settings. Profiles are identified by both their entry name and phonebook path, so duplicate names in different phonebooks remain distinct when checking status and disconnecting. The manager shows the phonebook path beside each profile. Windows RAS errors are displayed using the RAS message or a Windows system-message fallback; canceling the native connection dialog is reported as a cancellation rather than a connection failure. Northstar uses Windows Remote Access Service (RAS) and the profile already configured in Windows. Connecting opens the standard Windows RAS dialog; Windows handles authentication and Northstar does not collect or store VPN passwords. A compatible VPN profile and provider/server are still required. This is a system-level Windows connection, not a Northstar-operated VPN service or a per-browser tunnel. The indicator reflects Windows' reported connection state only; it does not verify that every app or destination is routed through the tunnel.

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| Ctrl+L / Alt+D | Focus and select the address bar |
| Ctrl+F | Open find-in-page |
| Escape (in find) | Close find-in-page and return to the page |
| F6 | Cycle focus between address bar, tabs, and page |
| Tab / Shift+Tab | Move between keyboard-accessible browser controls |
| Ctrl++ / Ctrl+- | Zoom in / out |
| Ctrl+0 | Reset zoom |
| Ctrl+J | Open downloads |
| Ctrl+T | Open a normal tab |
| Ctrl+Shift+N | Open a private tab |
| Ctrl+W | Close the active tab |
| Ctrl+R / F5 | Reload |
| Ctrl+Tab / Ctrl+Shift+Tab | Next / previous tab |
| Ctrl+PageDown / Ctrl+PageUp | Next / previous tab |
| Ctrl+1 ... Ctrl+9 | Select tab 1 ... 9 |
| Ctrl+Shift+V | Toggle the vertical tab rail |
| Alt+Left / Alt+Right | Back / forward |

## Requirements

- Windows 10/11, 64-bit
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.21 or newer
- A Windows x64 CEF Standard Distribution (CEF 136 or newer)

CEF is not downloaded automatically. Choose the CEF build compatible with your Visual Studio toolchain.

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

The CMake post-build step copies the selected CEF configuration and shared Resources directory beside Northstar.exe.

## Profile data

The normal profile remains stored under the legacy-compatible directory (preserved so existing BrowserCtrl profiles are not lost):

    %LOCALAPPDATA%/BrowserCtrl/

This includes the persistent Chromium cache, bookmarks, history, session, download history, ad-block rules, and the Extensions folder. Private contexts use in-memory storage rather than a subfolder of the normal profile.

## Project layout

    BrowserCtrl/
    ├── CMakeLists.txt
    ├── README.md
    ├── docs/
    │   ├── architecture.md
    │   └── development.md
    ├── tests/
    │   ├── test_repo_checks.py
    │   └── test_project_layout.py
    ├── tools/
    │   ├── check_repo.py
    │   ├── check_source_hygiene.py
    │   └── project_layout.py
    └── src/
        ├── main.cpp
        ├── client_app.h/.cpp
        ├── client_handler.h/.cpp
        ├── adblock/
        │   ├── adblocker.h/.cpp
        │   ├── adblock_rules.h/.cpp
        │   └── adblock_store.h/.cpp
        ├── engine/
        │   ├── browser_layout.h/.cpp
        │   └── browser_window_config.h/.cpp
        ├── extensions/
        │   ├── extension_manager.h/.cpp
        │   └── extension_validation.h/.cpp
        ├── gui/
        │   ├── browser_window.h/.cpp
        │   ├── address_utils.h/.cpp
        │   ├── list_view_utils.h/.cpp
        │   ├── password_manager_window.h/.cpp
        │   ├── settings_window.h/.cpp
        │   └── ui_theme.h/.cpp
        ├── privacy/
        │   ├── privacy_context.h/.cpp
        │   └── privacy_policy.h/.cpp
        ├── passwords/
        │   ├── password_vault.h/.cpp
        │   └── password_generator.h/.cpp
        ├── settings/
        │   ├── browser_settings.h/.cpp
        │   └── settings_validation.h/.cpp
        ├── tabs/
        │   ├── vertical_tabs.h/.cpp
        │   └── vertical_tabs_model.h/.cpp
        ├── profile/
        │   ├── browser_store.h/.cpp
        │   └── profile_paths.h/.cpp
        └── vpn/
            ├── system_vpn.h/.cpp
            └── windows_vpn_provider.h/.cpp

## Development

See [docs/development.md](docs/development.md) for module boundaries and the steps required to add a connected source module. The repository layout is checked by `tools/project_layout.py` and `tests/test_project_layout.py`.

## Current limitations and security status

**This is an early browser prototype, not a daily-driver browser and not ready to distribute.** The Chromium sandbox is currently disabled in startup configuration and must be correctly enabled and verified before release. Browser windows use CEF's Chrome style to enable extension support. Do not use this build for sensitive accounts or untrusted browsing.

Private mode does not conceal activity from websites or network operators, and downloaded files remain on disk. Extension support is an initial CEF integration, not full Chrome Web Store compatibility. Password manager limitations include no separate master password, sync, or website autofill. Settings currently cover the home page and startup behavior; sync, site-permission controls, configurable download location, and complete bookmark/history management UI are not yet implemented. URL retry reuses the saved URL; it cannot recreate POST/form submissions or expired signed URLs.

CEF and Chromium have their own license and notice requirements. Review the license files included with the CEF distribution before shipping Northstar.
