#include <windows.h>
#include <commctrl.h>

#include <string>

#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_command_line.h"
#include "include/cef_sandbox_win.h"

#include "client_app.h"
#include "client_handler.h"

namespace {
constexpr wchar_t kWindowClass[] = L"BrowserCtrlWindow";
constexpr int kAddressBarId = 1001;
constexpr int kGoButtonId = 1002;
constexpr int kToolbarHeight = 40;

HWND g_address_bar = nullptr;
HWND g_go_button = nullptr;
CefRefPtr<BrowserCtrlHandler> g_handler;

std::wstring ReadAddressBar() {
  const int length = GetWindowTextLengthW(g_address_bar);
  std::wstring value(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(g_address_bar, value.data(), length + 1);
  value.resize(static_cast<size_t>(length));
  return value;
}

std::string ToUtf8(const std::wstring& value) {
  if (value.empty()) {
    return {};
  }

  const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1,
                                       nullptr, 0, nullptr, nullptr);
  if (size <= 1) {
    return {};
  }

  std::string result(static_cast<size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1,
                      result.data(), size, nullptr, nullptr);
  result.resize(static_cast<size_t>(size - 1));
  return result;
}

void NavigateToAddress() {
  if (!g_handler) {
    return;
  }

  auto browser = g_handler->GetBrowser();
  if (!browser) {
    return;
  }

  std::wstring address = ReadAddressBar();
  if (address.empty()) {
    return;
  }

  // Treat input without a URI scheme as a search query or a host name.
  if (address.find(L"://") == std::wstring::npos &&
      address.rfind(L"about:", 0) != 0) {
    if (address.find(L' ') != std::wstring::npos) {
      address = L"https://www.google.com/search?q=" + address;
    } else {
      address = L"https://" + address;
    }
  }

  browser->GetMainFrame()->LoadURL(ToUtf8(address));
}

void ResizeBrowser(HWND window) {
  RECT client{};
  GetClientRect(window, &client);

  const int width = client.right - client.left;
  const int height = client.bottom - client.top;

  if (g_address_bar) {
    MoveWindow(g_address_bar, 8, 8, width - 92, 25, TRUE);
  }
  if (g_go_button) {
    MoveWindow(g_go_button, width - 76, 8, 68, 25, TRUE);
  }

  if (g_handler) {
    auto browser = g_handler->GetBrowser();
    if (browser) {
      HWND browser_window = browser->GetHost()->GetWindowHandle();
      if (browser_window) {
        MoveWindow(browser_window, 0, kToolbarHeight, width,
                   height - kToolbarHeight, TRUE);
      }
    }
  }
}

LRESULT CALLBACK WindowProc(HWND window, UINT message,
                            WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE: {
      g_address_bar = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"EDIT", L"https://example.com",
          WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
          8, 8, 500, 25, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddressBarId)),
          GetModuleHandleW(nullptr), nullptr);

      g_go_button = CreateWindowExW(
          0, L"BUTTON", L"Go",
          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          516, 8, 68, 25, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGoButtonId)),
          GetModuleHandleW(nullptr), nullptr);

      if (!g_address_bar || !g_go_button) {
        return -1;
      }
      return 0;
    }

    case WM_SIZE:
      ResizeBrowser(window);
      return 0;

    case WM_COMMAND:
      if (LOWORD(wparam) == kGoButtonId ||
          (LOWORD(wparam) == kAddressBarId &&
           HIWORD(wparam) == EN_RETURN)) {
        NavigateToAddress();
        return 0;
      }
      break;

    case WM_CLOSE:
      if (g_handler) {
        auto browser = g_handler->GetBrowser();
        if (browser) {
          browser->GetHost()->CloseBrowser(false);
          return 0;
        }
      }
      DestroyWindow(window);
      return 0;

    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }

  return DefWindowProcW(window, message, wparam, lparam);
}

HWND CreateMainWindow(HINSTANCE instance) {
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = WindowProc;
  window_class.hInstance = instance;
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = kWindowClass;

  if (!RegisterClassExW(&window_class)) {
    return nullptr;
  }

  return CreateWindowExW(
      0, kWindowClass, L"BrowserCtrl",
      WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
      nullptr, nullptr, instance, nullptr);
}
}  // namespace

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int show_command) {
  CefMainArgs main_args(instance);
  CefRefPtr<BrowserCtrlApp> app(new BrowserCtrlApp);

  const int exit_code = CefExecuteProcess(main_args, app, nullptr);
  if (exit_code >= 0) {
    return exit_code;
  }

  CefSettings settings;
  settings.no_sandbox = true;
  settings.multi_threaded_message_loop = false;
  CefString(&settings.browser_subprocess_path).FromWString(
      L"BrowserCtrl.exe");

  if (!CefInitialize(main_args, settings, app, nullptr)) {
    return 1;
  }

  HWND window = CreateMainWindow(instance);
  if (!window) {
    CefShutdown();
    return 1;
  }

  ShowWindow(window, show_command);
  UpdateWindow(window);

  g_handler = new BrowserCtrlHandler();

  RECT client{};
  GetClientRect(window, &client);

  CefWindowInfo window_info;
  window_info.SetAsChild(window, CefRect(
      0, kToolbarHeight,
      client.right - client.left,
      client.bottom - client.top - kToolbarHeight));

  CefBrowserSettings browser_settings;
  if (!CefBrowserHost::CreateBrowser(
          window_info, g_handler, "https://example.com",
          browser_settings, nullptr, nullptr)) {
    DestroyWindow(window);
    CefShutdown();
    return 1;
  }

  CefRunMessageLoop();
  g_handler = nullptr;
  CefShutdown();
  return 0;
}
