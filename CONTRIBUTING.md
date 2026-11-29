# Contributing to BrowserCtrl

BrowserCtrl is an experimental Windows desktop browser built with C++17, Win32, and CEF. Keep changes small, reviewable, and compatible with the CEF version documented in the README.

## Before changing code

1. Read [the architecture notes](docs/architecture.md).
2. Check the CEF API version and threading requirements for any CEF callback or method you touch.
3. Keep Win32 window ownership and CEF browser lifecycle responsibilities explicit.
4. Do not enable the Chromium sandbox by changing a single flag. Sandbox support requires the complete CEF Windows integration and must be tested as a separate security change.

## Code conventions

- Use UTF-8 source files and LF line endings.
- Use two spaces for C++ indentation.
- Follow the repository `.clang-format` file.
- Prefer small functions with clear ownership and error handling.
- Avoid adding more unrelated global state to the GUI module.
- Keep CEF callbacks short. Transfer UI work to the Win32 thread with posted messages when needed.
- Do not retain `CefDownloadItem` objects beyond their callback. Retain only CEF callback interfaces when their API explicitly permits it.
- Check Win32 API return values where failure changes application behavior.

Format C++ files with:

```powershell
Get-ChildItem src -Recurse -Include *.cpp,*.h | ForEach-Object {
  clang-format -i $_.FullName
}
```

## Build

Use the CEF distribution and build commands in the README. Build both Debug and Release when practical.

## Before submitting

- Run the source-hygiene workflow locally: `python tools/check_source_hygiene.py`.
- Build with the documented Visual Studio/CMake configuration when a compatible CEF SDK is available.
- Exercise tab creation/closing, navigation, popup handling, downloads, session restore, and window shutdown.
- Include the exact build/test result in the pull request. Do not mark unrun tests as passing.
- Keep security limitations and known regressions documented.
