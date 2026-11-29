#include <windows.h>
#include <commctrl.h>

#include <memory>
#include <string>

#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_parser.h"

#include "client_app.h"
#include "client_handler.h"

namespace {
constexpr wchar_t kWindowClass[] = L"BrowserCtrlWindow";
constexpr int kBackButtonId = 1001;
constexpr int kForwardButtonId = 1002;
constexpr int kReloadButtonId = 1003;
constexpr int kAddressBarId = 1004;
constexpr int kGoButtonId = 1005;
constexpr int kToolbarHeight = 42;

constexpr UINT kAddressChangedMessage = WM_APP + 1;
constexpr UINT kTitleChangedMessage = WM_APP + 2;
constexpr UINT kBrowserCreatedMessage = WM_APP + 3;
constexpr UINT kNavigationStateMessage = WM_APP + 4;

HWND g_main_window = nullptr;
HWND g_back_button = nullptr;
HWND g_forward_button = nullptr;
HWND g_reload_button = nullptr;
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

bool HasUriScheme(const std::wstring& value) {
  const size_t colon = value.find(L':');
  const size_t delimiter = value.find_first_of(L"/?#");
  if (colon == std::wstring::npos ||
      (delimiter != std::wstring::npos && colon > delimiter) || colon == 0) {
    return false;
  }

  if (!((value[0] >= L'A' && value[0] <= L'Z') ||
        (value[0] >= L'a' && value[0] <= L'z'))) {
    return false;
  }

  for (size_t i = 1; i < colon; ++i) {
    const wchar_t c = value[i];
    if (!((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') ||
          (c >= L'0' && c <= L'9') || c == L'+' || c == L'-' || c == L'.')) {
      return false;
    }
  }
  return true;
}

std::string ToUtf8(const std::wstring& value) {
  return CefString(value).ToString();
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

  const bool has_space = address.find_first_of(L" \t\r\n") != std::wstring::npos;
  if (has_space) {
    const CefString encoded = CefURIEncode(ToUtf8(address), true);
    address = L"https://www.google.com/search?q=" + encoded.ToWString();
  } else if (!HasUriScheme(address)) {
    address = L"https://" + address;
  }

  browser->GetMainFrame()->LoadURL(ToUtf8(address));
}

void ResizeControls(HWND window) {
  RECT client{};
  GetClientRect(window, &client);

  const int width = client.right - client.left;
  const int address_left = 8 + 3 * 70 + 3 * 4;
  const int address_width = width - address_left - 84;

  if (g_back_button) MoveWindow(g_back_button, 8, 8, 70, 26, TRUE);
  if (g_forward_button) MoveWindow(g_forward_button, 82, 8, 70, 26, TRUE);
  if (g_reload_button) MoveWindow(g_reload_button, 156, 8, 70, 26, TRUE);
  if (g_address_bar) {
    MoveWindow(g_address_bar, address_left, 8,
               address_width > 80 ? address_width : 80, 26, TRUE);
  }
  if (g_go_button) {
    MoveWindow(g_go_button, width - 76, 8, 68, 26, TRUE);
  }

  if (g_handler) {
    auto browser = g_handler->GetBrowser();
    if (browser) {
      HWND browser_window = browser->GetHost()->GetWindowHandle();
      if (browser_window) {
        MoveWindow(browser_window, 0, kToolbarHeight, client.right,
                   client.bottom > kToolbarHeight
                       ? client.bottom - kToolbarHeight
                       : 0,
                   TRUE);
      }
    }
  }
}

LRESULT CALLBACK AddressBarSubclassProc(HWND window, UINT message,
                                        WPARAM wparam, LPARAM lparam,
                                        UINT_PTR subclass_id,
                                        DWORD_PTR reference_data) {
  if (message == WM_KEYDOWN && wparam == VK_RETURN) {
    NavigateToAddress();
    return 0;
  }

  if (message == WM_KEYDOWN && wparam == 'L' &&
      (GetKeyState(VK_CONTROL) & 0x8000)) {
    SetFocus(window);
    SendMessageW(window, EM_SETSEL, 0, -1);
    return 0;
  }

  return DefSubclassProc(window, message, wparam, lparam);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message,
                            WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE: {
      g_back_button = CreateWindowExW(
          0, L"BUTTON", L"Back", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          8, 8, 70, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBackButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_forward_button = CreateWindowExW(
          0, L"BUTTON", L"Forward", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          82, 8, 70, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kForwardButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_reload_button = CreateWindowExW(
          0, L"BUTTON", L"Reload", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          156, 8, 70, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kReloadButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_address_bar = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"EDIT", L"https://example.com",
          WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
          230, 8, 500, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddressBarId)),
          GetModuleHandleW(nullptr), nullptr);
      g_go_button = CreateWindowExW(
          0, L"BUTTON", L"Go", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
          740, 8, 68, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGoButtonId)),
          GetModuleHandleW(nullptr), nullptr);

      if (!g_back_button || !g_forward_button || !g_reload_button ||
          !g_address_bar || !g_go_button) {
        return -1;
      }

      SetWindowSubclass(g_address_bar, AddressBarSubclassProc, 1, 0);
      return 0;
    }

    case WM_SIZE:
      ResizeControls(window);
      return 0;

    case WM_COMMAND:
      if (!g_handler) return 0;
      if (LOWORD(wparam) == kGoButtonId) {
        NavigateToAddress();
        return 0;
      }
      if (LOWORD(wparam) == kBackButtonId ||
          LOWORD(wparam) == kForwardButtonId ||
          LOWORD(wparam) == kReloadButtonId) {
        auto browser = g_handler->GetBrowser();
        if (!browser) return 0;
        if (LOWORD(wparam) == kBackButtonId && browser->CanGoBack()) {
          browser->GoBack();
        } else if (LOWORD(wparam) == kForwardButtonId &&
                   browser->CanGoForward()) {
          browser->GoForward();
        } else if (LOWORD(wparam) == kReloadButtonId) {
          if (browser->IsLoading()) {
            browser->GetHost()->StopLoad();
          } else {
            browser->Reload();
          }
        }
        return 0;
      }
      break;

    case kAddressChangedMessage: {
      std::unique_ptr<std::wstring> address(
          reinterpret_cast<std::wstring*>(lparam));
      if (address && g_address_bar) {
        SetWindowTextW(g_address_bar, address->c_str());
      }
      return 0;
    }

    case kTitleChangedMessage: {
      std::unique_ptr<std::wstring> title(
          reinterpret_cast<std::wstring*>(lparam));
      if (title) {
        const std::wstring caption =
            title->empty() ? L"BrowserCtrl" : *title + L" - BrowserCtrl";
        SetWindowTextW(window, caption.c_str());
      }
      return 0;
    }

    case kBrowserCreatedMessage:
      ResizeControls(window);
      return 0;

    case kNavigationStateMessage: {
      const WPARAM state = wparam;
      EnableWindow(g_back_button, (state & 2u) != 0);
      EnableWindow(g_forward_button, (state & 4u) != 0);
      SetWindowTextW(g_reload_button, (state & 1u) ? L"Stop" : L"Reload");
      return 0;
    }

    case WM_CLOSE:
      if (g_handler && !g_handler->IsClosing()) {
        auto browser = g_handler->GetBrowser();
        if (browser) {
          // Let CEF process beforeunload before Windows destroys the host.
          browser->GetHost()->CloseBrowser(false);
          return 0;
        }
      }
      break;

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

  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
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
  // Development scaffold only: enable the Chromium sandbox before release.
  settings.no_sandbox = true;
  settings.multi_threaded_message_loop = false;
  CefString(&settings.browser_subprocess_path).FromWString(L"");

  if (!CefInitialize(main_args, settings, app, nullptr)) {
    return 1;
  }

  g_main_window = CreateMainWindow(instance);
  if (!g_main_window) {
    CefShutdown();
    return 1;
  }

  g_handler = new BrowserCtrlHandler();
  g_handler->SetMainWindow(g_main_window);

  ShowWindow(g_main_window, show_command);
  UpdateWindow(g_main_window);

  RECT client{};
  GetClientRect(g_main_window, &client);

  CefWindowInfo window_info;
  window_info.SetAsChild(
      g_main_window,
      CefRect(0, kToolbarHeight, client.right,
              client.bottom > kToolbarHeight
                  ? client.bottom - kToolbarHeight
                  : 0));

  CefBrowserSettings browser_settings;
  if (!CefBrowserHost::CreateBrowser(
          window_info, g_handler, "https://example.com",
          browser_settings, nullptr, nullptr)) {
    DestroyWindow(g_main_window);
    g_handler = nullptr;
    CefShutdown();
    return 1;
  }

  CefRunMessageLoop();
  g_handler = nullptr;
  CefShutdown();
  return 0;
}
