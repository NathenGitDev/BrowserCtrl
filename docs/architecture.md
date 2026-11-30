# Northstar architecture

## Overview

Northstar is a native Windows application. Win32 owns the application windows and controls; CEF owns Chromium browser instances and web rendering. The project deliberately avoids embedding a second UI framework.

## Main components

- `src/main.cpp`: process entry point, CEF initialization, main-window creation, session restore, and shutdown.
- `src/client_app.*`: CEF application/browser-process integration.
- `src/client_handler.*`: shared CEF client handlers and per-tab/per-download runtime state; connects CEF resource callbacks to ad filtering.
- `src/adblock/adblocker.*`: enabled state, request filtering decisions, custom rule management, and blocked-request statistics.
- `src/adblock/adblock_store.*`: bounded local rule-file parsing and atomic persistence for custom block and allow rules plus the enabled preference.
- `src/vpn/system_vpn.*`: browser-facing VPN profile/status/connect/disconnect facade; the main Win32 window polls reported Windows RAS state for its toolbar indicator.
- `src/vpn/windows_vpn_provider.*`: Windows RAS profile discovery, native connection dialog, phonebook-aware active-connection matching and disconnect requests, RAS/Windows error text, and VPN settings launcher. Northstar does not operate VPN servers or implement its own tunnel protocol.
- `src/passwords/password_vault.*`: bounded vault serialization, Windows DPAPI encryption/decryption, atomic encrypted-file replacement, and in-memory record lifecycle.
- `src/passwords/password_generator.*`: cryptographically random password generation through the Windows CNG system RNG.
- `src/settings/browser_settings.*`: persistent home-page and startup-session preferences.
- `src/settings/settings_validation.*`: HTTP/HTTPS home-page validation shared by settings load and save.
- `src/adblock/adblock_rules.*`: URL host extraction and the built-in blocked-domain list.
- `src/gui/browser_window.*`: Win32 window procedures, responsive icon-led toolbar, optional vertical tab rail, popup menu commands, keyboard focus cycling, and download-manager window.
- `src/gui/address_utils.*`: address-bar scheme detection, search classification, and UTF-8 conversion shared by GUI navigation actions.
- `src/gui/list_view_utils.*`: shared Win32 report-list column and cell helpers used by the downloads and extensions windows.
- `src/gui/password_manager_window.*`: native password vault editor, reveal/copy controls, and password generator.
- `src/gui/settings_window.*`: native settings center with General, On startup, and About navigation; persists the existing home-page and startup-session preferences.
- `src/gui/ui_theme.*`: shared dark Win32 theme, custom-drawn rounded buttons and tab items, reusable surface panels, and Windows dark-title-bar integration.
- `src/profile/browser_store.*`: INI-backed bookmarks, history, session, download history, and cache-directory paths.
- `src/engine/browser_window_config.*`: shared CEF child-window geometry and Chrome runtime-style configuration.
- `src/tabs/vertical_tabs.*`: bounded vertical-rail sizing and shared tab-label formatting.
- `src/tabs/vertical_tabs_model.*`: session-scoped rail visibility and preferred-width state used by the Win32 browser window.
- `src/privacy/privacy_policy.*`: centralized identification of the in-memory private request context.
- `src/profile/profile_paths.*`: resolution and creation of persistent profile and cache directories.
- `src/extensions/extension_validation.*`: bounded JSON manifest parsing, MV2/MV3 metadata validation, and filesystem-safety validation for unpacked extensions. The Extensions UI links to CEF's `chrome://extensions-support` API inventory; it does not imply full Chrome Web Store parity.

The feature-folder inventory is maintained in `tools/project_layout.py` and tested by `tests/test_project_layout.py`. See `docs/development.md` for the rules for adding and connecting new modules.

## Thread and message ownership

The application currently uses CEF's single-threaded message loop integration (`multi_threaded_message_loop = false`) through `CefRunMessageLoop()`. CEF browser callbacks and the main Win32 window procedure therefore run on the browser-process UI thread.

The optional vertical tab rail is controlled by the main Win32 window and mirrors `BrowserCtrlHandler` tab identifiers. The shared browser-layout helper reserves the same sidebar width for both initial CEF child creation and subsequent resizes, so toggling the rail does not detach or recreate tabs. The rail is session-only and defaults to the horizontal tab strip on launch.

CEF callbacks should not directly mutate unrelated Win32 controls. They post private `WM_APP` messages to the main window. Heap-owned message payloads must be wrapped in `std::unique_ptr` by the receiver and deleted if `PostMessageW` fails.

Keep browser identifiers attached to asynchronous tab-specific messages. A queued event from a tab that is no longer active must not overwrite the active tab's address bar or title.

## Lifecycle

1. `wWinMain` calls `CefExecuteProcess` before browser-process initialization.
2. The profile store is created and CEF is initialized.
3. The native main window and shared `BrowserCtrlHandler` are connected.
4. Tabs are requested from the saved session (or a default page is opened).
5. On close, the session is saved and browser instances are closed through CEF.
6. The main window is destroyed after the final browser's `OnBeforeClose` callback.
7. `CefShutdown` runs after the CEF message loop exits.

Do not use a single global close-notification flag to infer which browser caused a Win32 close message. Child-browser lifecycle events and main-window close requests are separate concerns.

## Persistence

`BrowserStore` writes application metadata to `%LOCALAPPDATA%/BrowserCtrl/profile.ini`. Northstar keeps this legacy-compatible directory so existing BrowserCtrl profiles remain available. Chromium cache data, the custom ad-block rules file, DPAPI-encrypted password vault, and general settings file are stored below the same application directory. The vault is protected for the current Windows user; it has no separate master password or sync. The INI store is intentionally separate from CEF's cache/profile data.

The current persistence layer is synchronous and uses Win32 profile APIs. If it grows, move it behind a storage interface and add migration/versioning before changing the on-disk format.

## Known architectural debt

- The GUI module still contains many unrelated responsibilities and global HWND state.
- `BrowserCtrlHandler` owns tab and download state in one class.
- The profile store does not report write failures or version its schema.
- The download list mixes active in-memory records with completed persisted records.
- The Chromium sandbox is disabled. This prototype is not suitable for sensitive or untrusted browsing.
- Automated CI currently checks source hygiene only; a Windows build and interactive CEF test still require a compatible CEF SDK and Windows environment.

These are explicit refactoring targets, not guarantees that the current implementation is production-ready.
