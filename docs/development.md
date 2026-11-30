# Northstar development guide

## Feature module boundaries

BrowserCtrl keeps related implementation files together under src. A feature folder may contain several focused modules; a header and implementation pair should own one coherent responsibility rather than acting as a catch-all.

Current module boundaries:

- adblock: request filtering policy, host-rule matching, and bounded local persistence, connected through CEF request handlers.
- engine: browser child-window geometry and CEF window configuration.
- extensions: extension discovery/management and filesystem validation.
- gui: main window orchestration, address parsing, reusable native list-view helpers, password manager window, and general settings window.
- passwords: DPAPI-protected local vault storage and CNG-backed random password generation.
- settings: persistent home-page/startup preferences and URL validation.
- privacy: creation of private request contexts and classification policy.
- profile: bookmark/history/session/download persistence and profile-directory setup.
- vpn: Windows RAS profile discovery, user-mediated connect/disconnect through Windows' standard connection dialog, active profile identity keyed by entry name plus phonebook path, Windows error-message fallback, and periodic UI status polling.

## Adding a module

1. Put the new header and implementation beside the feature they belong to.
2. Keep platform or CEF details inside the module that owns them.
3. Add every new .cpp file to the browser executable source list in CMakeLists.txt.
4. Update the relevant caller to include the module header; avoid duplicate implementations.
5. Update README.md and docs/architecture.md when the public project layout changes.
6. Add or update repository checks when a module boundary is important to preserve.

Do not create empty placeholder files just to increase the number of files in a directory. Split code when a distinct responsibility can be named and tested.
