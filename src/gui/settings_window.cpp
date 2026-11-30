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
constexpr int kSidebarPanelId = 7205;
constexpr int kContentPanelId = 7206;
constexpr int kGeneralNavId = 7207;
constexpr int kStartupNavId = 7208;
constexpr int kAboutNavId = 7209;

enum class SettingsPage { General, Startup, About };

HWND g_window = nullptr;
HWND g_home_page_edit = nullptr;
HWND g_status = nullptr;
HWND g_general_nav = nullptr;
HWND g_startup_nav = nullptr;
HWND g_about_nav = nullptr;
HWND g_general_heading = nullptr;
HWND g_general_description = nullptr;
HWND g_home_page_label = nullptr;
HWND g_home_page_hint = nullptr;
HWND g_startup_heading = nullptr;
HWND g_startup_description = nullptr;
HWND g_restore_session = nullptr;
HWND g_open_home_page = nullptr;
HWND g_about_heading = nullptr;
HWND g_about_description = nullptr;
HWND g_save_button = nullptr;
BrowserCtrl::Settings::BrowserSettingsStore* g_store = nullptr;
SettingsPage g_page = SettingsPage::General;

std::wstring ReadText(HWND control) {
  const int length = GetWindowTextLengthW(control);
  std::wstring value(static_cast<size_t>(length) + 1, L'\\0');
  GetWindowTextW(control, value.data(), length + 1);
  value.resize(static_cast<size_t>(length));
  return value;
}

void CreateText(HWND parent, const wchar_t* text, int x, int y,
                int width, int height, DWORD style = SS_LEFT) {
  CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | style,
      x, y, width, height, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
}

HWND CreateNavButton(HWND parent, int id, const wchar_t* label, int y) {
  return CreateWindowExW(0, L"BUTTON", label,
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
      30, y, 166, 42, parent,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
      GetModuleHandleW(nullptr), nullptr);
}

void LoadControls() {
  if (!g_store || !g_home_page_edit) return;
  const auto settings = g_store->Load();
  SetWindowTextW(g_home_page_edit, settings.home_page.c_str());
  CheckRadioButton(g_window, kRestoreSessionId, kOpenHomePageId,
      settings.restore_last_session ? kRestoreSessionId : kOpenHomePageId);
  if (g_status) SetWindowTextW(g_status, L"Settings are stored locally in this Windows profile.");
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
  SetWindowTextW(g_status,
      L"Saved. New tabs use this home page; startup behavior applies next launch.");
}

void SetPage(SettingsPage page) {
  g_page = page;
  const bool general = page == SettingsPage::General;
  const bool startup = page == SettingsPage::Startup;
  const bool about = page == SettingsPage::About;
  for (HWND control : {g_general_heading, g_general_description,
                       g_home_page_label, g_home_page_edit, g_home_page_hint}) {
    if (control) ShowWindow(control, general ? SW_SHOW : SW_HIDE);
  }
  for (HWND control : {g_startup_heading, g_startup_description,
                       g_restore_session, g_open_home_page}) {
    if (control) ShowWindow(control, startup ? SW_SHOW : SW_HIDE);
  }
  for (HWND control : {g_about_heading, g_about_description}) {
    if (control) ShowWindow(control, about ? SW_SHOW : SW_HIDE);
  }
  if (g_save_button) ShowWindow(g_save_button, about ? SW_HIDE : SW_SHOW);
  if (g_general_nav) SendMessageW(g_general_nav, BM_SETSTYLE,
      general ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, TRUE);
  if (g_startup_nav) SendMessageW(g_startup_nav, BM_SETSTYLE,
      startup ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, TRUE);
  if (g_about_nav) SendMessageW(g_about_nav, BM_SETSTYLE,
      about ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, TRUE);
  if (g_status) {
    SetWindowTextW(g_status, about
        ? L"Northstar is a native Windows browser powered by Chromium Embedded Framework."
        : L"Changes are applied when you save.");
  }
  if (g_window) InvalidateRect(g_window, nullptr, TRUE);
}

void LayoutSettings(HWND window) {
  RECT bounds{};
  GetClientRect(window, &bounds);
  const int width = bounds.right - bounds.left;
  const int height = bounds.bottom - bounds.top;
  const int content_width = std::max(320, width - 264);
  const int content_height = std::max(280, height - 154);
  if (HWND sidebar = GetDlgItem(window, kSidebarPanelId))
    MoveWindow(sidebar, 20, 112, 196, content_height, TRUE);
  if (HWND content = GetDlgItem(window, kContentPanelId))
    MoveWindow(content, 232, 112, content_width, content_height, TRUE);
  if (g_general_nav) MoveWindow(g_general_nav, 34, 132, 168, 44, TRUE);
  if (g_startup_nav) MoveWindow(g_startup_nav, 34, 184, 168, 44, TRUE);
  if (g_about_nav) MoveWindow(g_about_nav, 34, 236, 168, 44, TRUE);

  const int left = 264;
  const int available = std::max(240, width - left - 44);
  if (g_general_heading) MoveWindow(g_general_heading, left, 142, available, 38, TRUE);
  if (g_general_description) MoveWindow(g_general_description, left, 184, available, 44, TRUE);
  if (g_home_page_label) MoveWindow(g_home_page_label, left, 254, available, 24, TRUE);
  if (g_home_page_edit) MoveWindow(g_home_page_edit, left, 282, available, 36, TRUE);
  if (g_home_page_hint) MoveWindow(g_home_page_hint, left, 326, available, 40, TRUE);

  if (g_startup_heading) MoveWindow(g_startup_heading, left, 142, available, 38, TRUE);
  if (g_startup_description) MoveWindow(g_startup_description, left, 184, available, 44, TRUE);
  if (g_restore_session) MoveWindow(g_restore_session, left, 254, available, 32, TRUE);
  if (g_open_home_page) MoveWindow(g_open_home_page, left, 300, available, 32, TRUE);

  if (g_about_heading) MoveWindow(g_about_heading, left, 142, available, 38, TRUE);
  if (g_about_description) MoveWindow(g_about_description, left, 190, available, 90, TRUE);
  if (g_status) MoveWindow(g_status, 24, height - 48, std::max(200, width - 190), 24, TRUE);
  if (g_save_button) MoveWindow(g_save_button, width - 150, height - 56, 122, 36, TRUE);
}

LRESULT CALLBACK SettingsWindowProc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE: {
      CreateText(window, L"Settings", 24, 22, 600, 38);
      CreateText(window,
          L"Make Northstar work the way you do. Your preferences stay on this device.",
          24, 62, 760, 30);
      CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
          20, 112, 196, 420, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSidebarPanelId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
          232, 112, 700, 420, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kContentPanelId)),
          GetModuleHandleW(nullptr), nullptr);

      g_general_nav = CreateNavButton(window, kGeneralNavId, L"◈   General", 132);
      g_startup_nav = CreateNavButton(window, kStartupNavId, L"◷   On startup", 184);
      g_about_nav = CreateNavButton(window, kAboutNavId, L"ⓘ   About", 236);

      g_general_heading = CreateWindowExW(0, L"STATIC", L"Home page",
          WS_CHILD | WS_VISIBLE | SS_LEFT, 264, 142, 620, 38, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_general_description = CreateWindowExW(0, L"STATIC",
          L"Choose the page that opens when you create a new tab.",
          WS_CHILD | WS_VISIBLE | SS_LEFT, 264, 184, 620, 44, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_home_page_label = CreateWindowExW(0, L"STATIC", L"Home page address",
          WS_CHILD | WS_VISIBLE | SS_LEFT, 264, 254, 620, 24, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_home_page_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL,
          264, 282, 620, 36, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHomePageEditId)),
          GetModuleHandleW(nullptr), nullptr);
      g_home_page_hint = CreateWindowExW(0, L"STATIC",
          L"Use a complete HTTP or HTTPS address. Example: https://example.com",
          WS_CHILD | WS_VISIBLE | SS_LEFT, 264, 326, 620, 40, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);

      g_startup_heading = CreateWindowExW(0, L"STATIC", L"On startup",
          WS_CHILD | SS_LEFT, 264, 142, 620, 38, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_startup_description = CreateWindowExW(0, L"STATIC",
          L"Choose what Northstar should do when it starts.",
          WS_CHILD | SS_LEFT, 264, 184, 620, 44, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_restore_session = CreateWindowExW(0, L"BUTTON",
          L"Restore the tabs from my previous session",
          WS_CHILD | WS_TABSTOP | BS_AUTORADIOBUTTON | WS_GROUP,
          264, 254, 620, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRestoreSessionId)),
          GetModuleHandleW(nullptr), nullptr);
      g_open_home_page = CreateWindowExW(0, L"BUTTON", L"Open my home page",
          WS_CHILD | WS_TABSTOP | BS_AUTORADIOBUTTON,
          264, 300, 620, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpenHomePageId)),
          GetModuleHandleW(nullptr), nullptr);

      g_about_heading = CreateWindowExW(0, L"STATIC", L"About Northstar",
          WS_CHILD | SS_LEFT, 264, 142, 620, 38, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_about_description = CreateWindowExW(0, L"STATIC",
          L"Northstar is a native Windows browser built with C++, Win32, and Chromium Embedded Framework.\\n\\nYour browsing profile and settings are stored locally on this Windows device.",
          WS_CHILD | SS_LEFT, 264, 190, 620, 90, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);

      g_status = CreateWindowExW(0, L"STATIC", L"",
          WS_CHILD | WS_VISIBLE | SS_LEFT, 24, 576, 700, 24, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      g_save_button = CreateWindowExW(0, L"BUTTON", L"Save changes",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
          800, 566, 122, 36, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaveSettingsId)),
          GetModuleHandleW(nullptr), nullptr);

      if (!g_home_page_edit || !g_status || !g_general_nav ||
          !g_startup_nav || !g_about_nav || !g_save_button) return -1;
      ApplyTheme(window);
      LayoutSettings(window);
      LoadControls();
      SetPage(SettingsPage::General);
      return 0;
    }
    case WM_DRAWITEM:
      if (DrawThemedPanel(reinterpret_cast<const DRAWITEMSTRUCT*>(lparam)))
        return TRUE;
      break;
    case WM_SIZE:
      LayoutSettings(window);
      return 0;
    case WM_COMMAND:
      switch (LOWORD(wparam)) {
        case kGeneralNavId: SetPage(SettingsPage::General); return 0;
        case kStartupNavId: SetPage(SettingsPage::Startup); return 0;
        case kAboutNavId: SetPage(SettingsPage::About); return 0;
        case kSaveSettingsId: SaveControls(window); return 0;
      }
      return 0;
    case WM_CLOSE:
      DestroyWindow(window);
      return 0;
    case WM_DESTROY:
      g_window = nullptr;
      g_home_page_edit = nullptr;
      g_status = nullptr;
      g_general_nav = nullptr;
      g_startup_nav = nullptr;
      g_about_nav = nullptr;
      g_general_heading = nullptr;
      g_general_description = nullptr;
      g_home_page_label = nullptr;
      g_home_page_hint = nullptr;
      g_startup_heading = nullptr;
      g_startup_description = nullptr;
      g_restore_session = nullptr;
      g_open_home_page = nullptr;
      g_about_heading = nullptr;
      g_about_description = nullptr;
      g_save_button = nullptr;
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
    SetPage(SettingsPage::General);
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
  g_window = CreateWindowExW(0, kWindowClass, L"Northstar — Settings",
      WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1020, 720,
      owner, nullptr, window_class.hInstance, nullptr);
  if (!g_window) {
    g_store = nullptr;
    return;
  }
  ShowWindow(g_window, SW_SHOW);
  UpdateWindow(g_window);
}

}  // namespace BrowserCtrl::GUI
