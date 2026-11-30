#include "settings_window.h"

#include "settings/browser_settings.h"
#include "settings/settings_validation.h"
#include "ui_theme.h"

#include <windows.h>

#include <algorithm>

#include <string>

namespace BrowserCtrl::GUI {
namespace {

constexpr wchar_t kWindowClass[] = L"NorthstarGeneralSettingsWindow";
constexpr int kHomePageEditId = 7201;
constexpr int kRestoreSessionId = 7202;
constexpr int kOpenHomePageId = 7203;
constexpr int kSaveSettingsId = 7204;
constexpr int kHomePagePanelId = 7205;
constexpr int kStartupPanelId = 7206;

HWND g_window = nullptr;
HWND g_home_page_edit = nullptr;
HWND g_status = nullptr;
BrowserCtrl::Settings::BrowserSettingsStore* g_store = nullptr;

std::wstring ReadText(HWND control) {
  const int length = GetWindowTextLengthW(control);
  std::wstring value(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(control, value.data(), length + 1);
  value.resize(static_cast<size_t>(length));
  return value;
}

void LoadControls() {
  if (!g_store || !g_home_page_edit) return;
  const auto settings = g_store->Load();
  SetWindowTextW(g_home_page_edit, settings.home_page.c_str());
  CheckRadioButton(g_window, kRestoreSessionId, kOpenHomePageId,
      settings.restore_last_session ? kRestoreSessionId : kOpenHomePageId);
  if (g_status) SetWindowTextW(g_status, L"Changes are saved to this Windows profile.");
}

void SaveControls(HWND owner) {
  if (!g_store) return;
  BrowserCtrl::Settings::BrowserSettings settings = g_store->Load();
  settings.home_page = ReadText(g_home_page_edit);
  settings.restore_last_session =
      IsDlgButtonChecked(owner, kRestoreSessionId) == BST_CHECKED;
  if (!BrowserCtrl::Settings::IsValidHomePage(settings.home_page)) {
    MessageBoxW(owner, L"Enter a valid HTTP or HTTPS home page address.",
                L"Northstar Settings", MB_OK | MB_ICONINFORMATION);
    SetFocus(g_home_page_edit);
    return;
  }
  if (!g_store->Save(settings)) {
    SetWindowTextW(g_status, L"Could not save settings. Check profile folder access.");
    MessageBoxW(owner, L"Northstar could not save the settings file.",
                L"Northstar Settings", MB_OK | MB_ICONWARNING);
    return;
  }
  SetWindowTextW(g_status, L"Saved. New tabs use this home page; startup behavior applies next launch.");
}

void CreateText(HWND parent, const wchar_t* text, int x, int y,
                int width, int height, DWORD style = SS_LEFT) {
  CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | style,
      x, y, width, height, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
}

LRESULT CALLBACK SettingsWindowProc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE: {
      CreateText(window, L"General", 28, 22, 600, 34, SS_LEFT);
      CreateText(window,
          L"Choose how Northstar starts and which page it opens as your home page.",
          28, 58, 700, 38);
      CreateWindowExW(0, L"STATIC", L"",
          WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
          24, 110, 720, 118, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHomePagePanelId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateText(window, L"Home page", 44, 118, 300, 24);
      CreateText(window, L"Home page address", 44, 142, 180, 22);
      g_home_page_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL,
          44, 168, 670, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHomePageEditId)),
          GetModuleHandleW(nullptr), nullptr);

      CreateWindowExW(0, L"STATIC", L"",
          WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
          24, 244, 720, 142, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStartupPanelId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateText(window, L"On startup", 44, 252, 300, 24);
      CreateWindowExW(0, L"BUTTON", L"Restore the tabs from my previous session",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON | WS_GROUP,
          44, 278, 660, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRestoreSessionId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Open my home page",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON,
          44, 316, 660, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpenHomePageId)),
          GetModuleHandleW(nullptr), nullptr);

      g_status = CreateWindowExW(0, L"STATIC", L"",
          WS_CHILD | WS_VISIBLE | SS_LEFT,
          28, 404, 560, 24, window, nullptr,
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Save settings",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
          628, 438, 116, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaveSettingsId)),
          GetModuleHandleW(nullptr), nullptr);
      if (!g_home_page_edit || !g_status) return -1;
      ApplyTheme(window);
      LoadControls();
      return 0;
    }
    case WM_DRAWITEM:
      if (DrawThemedPanel(reinterpret_cast<const DRAWITEMSTRUCT*>(lparam)))
        return TRUE;
      break;
    case WM_SIZE: {
      const int width = LOWORD(lparam);
      const int height = HIWORD(lparam);
      HWND home_panel = GetDlgItem(window, kHomePagePanelId);
      if (home_panel) MoveWindow(home_panel, 24, 110,
                                 std::max(300, width - 48), 118, TRUE);
      HWND startup_panel = GetDlgItem(window, kStartupPanelId);
      if (startup_panel) MoveWindow(startup_panel, 24, 244,
                                     std::max(300, width - 48), 142, TRUE);
      if (g_home_page_edit)
        MoveWindow(g_home_page_edit, 44, 168, std::max(180, width - 100), 30, TRUE);
      if (g_status)
        MoveWindow(g_status, 28, height - 56, std::max(180, width - 190), 24, TRUE);
      HWND save = GetDlgItem(window, kSaveSettingsId);
      if (save) MoveWindow(save, width - 144, height - 50, 116, 32, TRUE);
      return 0;
    }
    case WM_COMMAND:
      if (LOWORD(wparam) == kSaveSettingsId) {
        SaveControls(window);
        return 0;
      }
      return 0;
    case WM_CLOSE:
      DestroyWindow(window);
      return 0;
    case WM_DESTROY:
      g_window = nullptr;
      g_home_page_edit = nullptr;
      g_status = nullptr;
      g_store = nullptr;
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

}  // namespace

void ShowSettingsWindow(
    HWND owner, BrowserCtrl::Settings::BrowserSettingsStore* store) {
  if (!store) return;
  if (g_window && IsWindow(g_window)) {
    ShowWindow(g_window, SW_SHOW);
    SetForegroundWindow(g_window);
    LoadControls();
    return;
  }
  g_store = store;
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = SettingsWindowProc;
  window_class.hInstance = GetModuleHandleW(nullptr);
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = kWindowClass;
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    g_store = nullptr;
    return;
  }
  g_window = CreateWindowExW(WS_EX_TOOLWINDOW, kWindowClass,
      L"Northstar — Settings",
      WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 790, 550,
      owner, nullptr, window_class.hInstance, nullptr);
  if (!g_window) {
    g_store = nullptr;
    return;
  }
  ShowWindow(g_window, SW_SHOW);
  UpdateWindow(g_window);
}

}  // namespace BrowserCtrl::GUI
