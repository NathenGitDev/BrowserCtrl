#include "browser_window.h"

#include "address_utils.h"
#include "list_view_utils.h"

#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "include/cef_browser.h"
#include "include/cef_parser.h"
#include "client_handler.h"
#include "profile/browser_store.h"
#include "extensions/extension_manager.h"
#include "engine/browser_layout.h"
#include "vpn/system_vpn.h"
#include "password_manager_window.h"
#include "settings_window.h"
#include "tabs/vertical_tabs.h"
#include "passwords/password_vault.h"
#include "settings/browser_settings.h"
#include "ui_theme.h"

namespace BrowserCtrl::GUI {
namespace {
constexpr wchar_t kWindowClass[] = L"BrowserCtrlWindow";
constexpr wchar_t kDownloadsWindowClass[] = L"BrowserCtrlDownloadsWindow";
constexpr wchar_t kExtensionsWindowClass[] = L"BrowserCtrlExtensionsWindow";
constexpr int kBackButtonId = 1001;
constexpr int kForwardButtonId = 1002;
constexpr int kReloadButtonId = 1003;
constexpr int kAddressBarId = 1004;
constexpr int kGoButtonId = 1005;
constexpr int kNewTabButtonId = 1006;
constexpr int kMenuButtonId = 1027;
constexpr int kToggleVerticalTabsId = 1028;
constexpr int kVerticalTabsListId = 1029;
constexpr int kVerticalTabsHeadingId = 1030;
constexpr int kCloseTabButtonId = 1007;
constexpr int kBookmarkButtonId = 1008;
constexpr int kHistoryButtonId = 1009;
constexpr int kDownloadsButtonId = 1016;
constexpr int kPrivateTabButtonId = 1017;
constexpr int kExtensionsButtonId = 1018;
constexpr int kFindEditId = 1010;
constexpr int kFindPreviousId = 1011;
constexpr int kFindNextId = 1012;
constexpr int kZoomOutId = 1013;
constexpr int kZoomResetId = 1014;
constexpr int kZoomInId = 1015;
constexpr int kDownloadsListId = 6101;
constexpr int kPauseDownloadId = 6102;
constexpr int kResumeDownloadId = 6103;
constexpr int kCancelDownloadId = 6104;
constexpr int kOpenDownloadId = 6105;
constexpr int kShowDownloadFolderId = 6106;
constexpr int kClearDownloadsId = 6107;
constexpr int kRetryDownloadId = 6108;
constexpr int kExtensionsListId = 6201;
constexpr int kInstallExtensionId = 6202;
constexpr int kToggleExtensionId = 6203;
constexpr int kRemoveExtensionId = 6204;
constexpr int kOpenExtensionFolderId = 6205;
constexpr int kExtensionApiSupportId = 6206;
constexpr int kExitMenuId = 1020;
constexpr int kFindMenuId = 1021;
constexpr int kAboutMenuId = 1022;
constexpr int kAdBlockMenuId = 1023;
constexpr int kAdBlockDomainEditId = 6301;
constexpr int kAdBlockListId = 6302;
constexpr int kAdBlockAddBlockId = 6303;
constexpr int kAdBlockAddAllowId = 6304;
constexpr int kAdBlockRemoveId = 6305;
constexpr int kAdBlockToggleId = 6306;
constexpr int kVpnMenuId = 1024;
constexpr int kPasswordManagerMenuId = 1025;
constexpr int kSettingsMenuId = 1026;
constexpr int kVpnListId = 6401;
constexpr int kVpnRefreshId = 6402;
constexpr int kVpnSettingsId = 6403;
constexpr int kVpnConnectId = 6404;
constexpr int kVpnDisconnectId = 6405;
constexpr int kVpnToolbarButtonId = 1019;
constexpr UINT_PTR kVpnStatusTimerId = 1;
constexpr UINT kVpnStatusIntervalMs = 5000;
constexpr int kBookmarkMenuBase = 4000;
constexpr int kHistoryMenuBase = 5000;

constexpr int kTabBarHeight = 38;
constexpr int kToolbarHeight = 44;

constexpr UINT kAddressChangedMessage = WM_APP + 1;
constexpr UINT kTitleChangedMessage = WM_APP + 2;
constexpr UINT kBrowserCreatedMessage = WM_APP + 3;
constexpr UINT kNavigationStateMessage = WM_APP + 4;
constexpr UINT kTabsChangedMessage = WM_APP + 5;
constexpr UINT kActiveTabChangedMessage = WM_APP + 6;
constexpr UINT kAllTabsClosedMessage = WM_APP + 7;
constexpr UINT kBrowserShortcutMessage = WM_APP + 8;
constexpr UINT kOpenPopupInTabMessage = WM_APP + 10;
constexpr UINT kDownloadsChangedMessage = WM_APP + 11;
constexpr int kStatusBarHeight = 24;

HWND g_back_button = nullptr;
HWND g_forward_button = nullptr;
HWND g_reload_button = nullptr;
HWND g_address_bar = nullptr;
HWND g_go_button = nullptr;
HWND g_new_tab_button = nullptr;
HWND g_menu_button = nullptr;
HWND g_toolbar_tooltip = nullptr;
HWND g_close_tab_button = nullptr;
HWND g_bookmark_button = nullptr;
HWND g_history_button = nullptr;
HWND g_downloads_button = nullptr;
HWND g_private_tab_button = nullptr;
HWND g_extensions_button = nullptr;
HWND g_extensions_window = nullptr;
HWND g_adblock_window = nullptr;
HWND g_adblock_domain_edit = nullptr;
HWND g_adblock_list = nullptr;
HWND g_adblock_status = nullptr;
HWND g_adblock_toggle_button = nullptr;
HWND g_vpn_window = nullptr;
HWND g_vpn_list = nullptr;
HWND g_vpn_status = nullptr;
HWND g_vpn_connect_button = nullptr;
HWND g_vpn_disconnect_button = nullptr;
HWND g_vpn_toolbar_button = nullptr;
HWND g_extensions_list = nullptr;
HWND g_extension_status = nullptr;
HWND g_downloads_window = nullptr;
HWND g_downloads_list = nullptr;
HWND g_find_bar = nullptr;
HWND g_find_previous = nullptr;
HWND g_find_next = nullptr;
HWND g_zoom_out = nullptr;
HWND g_zoom_reset = nullptr;
HWND g_zoom_in = nullptr;
HWND g_status_bar = nullptr;
HMENU g_history_menu = nullptr;
HMENU g_bookmarks_menu = nullptr;
BrowserStore* g_store = nullptr;
BrowserCtrl::Passwords::PasswordVault* g_password_vault = nullptr;
BrowserCtrl::Settings::BrowserSettingsStore* g_settings_store = nullptr;
BrowserCtrl::Extensions::ExtensionManager* g_extension_manager = nullptr;
std::vector<BrowserEntry> g_menu_entries;
std::vector<BrowserDownloadInfo> g_visible_downloads;
std::vector<BrowserCtrl::Vpn::VpnProfile> g_vpn_entries;
HWND g_tab_control = nullptr;
HWND g_vertical_tabs_list = nullptr;
HWND g_vertical_tabs_heading = nullptr;
std::vector<int> g_vertical_tab_ids;
bool g_vertical_tabs_enabled = false;
int g_vertical_tabs_width = BrowserCtrl::Tabs::kDefaultVerticalTabsWidth;
bool g_find_bar_visible = false;
bool g_session_saved = false;
BrowserCtrlHandler* g_handler = nullptr;

std::wstring ReadAddressBar() {
  const int length = GetWindowTextLengthW(g_address_bar);
  std::wstring value(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(g_address_bar, value.data(), length + 1);
  value.resize(static_cast<size_t>(length));
  return value;
}

std::wstring ReadFindBar() {
  const int length = GetWindowTextLengthW(g_find_bar);
  std::wstring value(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(g_find_bar, value.data(), length + 1);
  value.resize(static_cast<size_t>(length));
  return value;
}

void NavigateToAddress() {
  if (!g_handler) return;
  auto browser = g_handler->GetActiveBrowser();
  if (!browser) return;

  std::wstring address = ReadAddressBar();
  const size_t first = address.find_first_not_of(L" \t\r\n");
  if (first == std::wstring::npos) return;
  const size_t last = address.find_last_not_of(L" \t\r\n");
  address = address.substr(first, last - first + 1);

  if (ShouldSearch(address)) {
    const CefString encoded = CefURIEncode(ToUtf8(address), true);
    address = L"https://www.google.com/search?q=" + encoded.ToWString();
  } else if (!HasUriScheme(address)) {
    address = L"https://" + address;
  }
  browser->GetMainFrame()->LoadURL(ToUtf8(address));
}

void FindInPage(bool forward, bool find_next) {
  auto browser = g_handler ? g_handler->GetActiveBrowser() : nullptr;
  if (!browser || !g_find_bar) return;
  const std::wstring query = ReadFindBar();
  if (query.empty()) {
    browser->StopFinding(true);
    return;
  }
  browser->Find(1, ToUtf8(query), forward, false, find_next);
}

void ChangeZoom(double delta) {
  auto browser = g_handler ? g_handler->GetActiveBrowser() : nullptr;
  if (!browser) return;
  const double current = browser->GetHost()->GetZoomLevel();
  browser->GetHost()->SetZoomLevel(std::clamp(current + delta, -5.0, 5.0));
}

void ResetZoom() {
  auto browser = g_handler ? g_handler->GetActiveBrowser() : nullptr;
  if (browser) browser->GetHost()->SetZoomLevel(0.0);
}

std::wstring FormatDownloadBytes(std::int64_t bytes) {
  if (bytes < 0) return L"Unknown";
  if (bytes < 1024) return std::to_wstring(bytes) + L" B";
  if (bytes < 1024 * 1024)
    return std::to_wstring(bytes / 1024) + L" KB";
  if (bytes < 1024LL * 1024 * 1024)
    return std::to_wstring(bytes / (1024 * 1024)) + L" MB";
  return std::to_wstring(bytes / (1024LL * 1024 * 1024)) + L" GB";
}

std::wstring DescribeDownload(const BrowserDownloadInfo& item) {
  std::wstring text = item.file_name.empty() ? item.url : item.file_name;
  if (item.is_complete) text += L"  —  Complete";
  else if (item.is_canceled) text += L"  —  Canceled";
  else if (item.is_paused) text += L"  —  Paused";
  else if (item.percent_complete >= 0)
    text += L"  —  " + std::to_wstring(item.percent_complete) + L"%";
  else text += L"  —  Downloading";
  if (item.received_bytes >= 0) {
    text += L"  (" + FormatDownloadBytes(item.received_bytes);
    if (item.total_bytes > 0)
      text += L" / " + FormatDownloadBytes(item.total_bytes);
    text += L")";
  }
  return text;
}

void RefreshDownloadsWindow() {
  if (!g_downloads_list || !IsWindow(g_downloads_list) || !g_handler) return;
  int selected_id = -1;
  const int selected = ListView_GetNextItem(g_downloads_list, -1, LVNI_SELECTED);
  if (selected >= 0 && static_cast<size_t>(selected) < g_visible_downloads.size())
    selected_id = g_visible_downloads[static_cast<size_t>(selected)].identifier;

  ListView_DeleteAllItems(g_downloads_list);
  g_visible_downloads = g_handler->GetDownloads();
  if (g_store) {
    const auto saved = g_store->GetDownloads();
    for (size_t i = 0; i < saved.size(); ++i) {
      const auto& entry = saved[i];
      const bool already_listed = std::any_of(
          g_visible_downloads.begin(), g_visible_downloads.end(),
          [&entry](const BrowserDownloadInfo& item) {
            return item.full_path == entry.full_path && item.url == entry.url;
          });
      if (already_listed) continue;
      BrowserDownloadInfo item;
      item.identifier = -static_cast<int>(i) - 1;
      item.file_name = entry.file_name;
      item.full_path = entry.full_path;
      item.url = entry.url;
      item.is_complete = true;
      item.percent_complete = 100;
      item.received_bytes = -1;
      g_visible_downloads.push_back(std::move(item));
    }
  }
  int restore_index = -1;
  for (size_t i = 0; i < g_visible_downloads.size(); ++i) {
    const auto& item = g_visible_downloads[i];
    const std::wstring name = item.file_name.empty() ? item.url : item.file_name;
    const std::wstring status = item.is_complete ? L"Complete" :
        item.is_canceled ? L"Canceled" : item.is_paused ? L"Paused" : L"Downloading";
    const std::wstring progress = item.percent_complete >= 0
        ? std::to_wstring(item.percent_complete) + L"%" : L"—";
    std::wstring size = FormatDownloadBytes(item.received_bytes);
    if (item.total_bytes > 0) size += L" / " + FormatDownloadBytes(item.total_bytes);
    SetListViewCell(g_downloads_list, static_cast<int>(i), 0, name);
    SetListViewCell(g_downloads_list, static_cast<int>(i), 1, status);
    SetListViewCell(g_downloads_list, static_cast<int>(i), 2, progress);
    SetListViewCell(g_downloads_list, static_cast<int>(i), 3, size);
    if (item.identifier == selected_id) restore_index = static_cast<int>(i);
  }
  if (restore_index >= 0)
    ListView_SetItemState(g_downloads_list, restore_index,
                          LVIS_SELECTED | LVIS_FOCUSED,
                          LVIS_SELECTED | LVIS_FOCUSED);
}

bool GetSelectedDownload(BrowserDownloadInfo& result) {
  if (!g_downloads_list || !g_handler) return false;
  const int selected = ListView_GetNextItem(g_downloads_list, -1, LVNI_SELECTED);
  if (selected < 0 || static_cast<size_t>(selected) >= g_visible_downloads.size())
    return false;
  result = g_visible_downloads[static_cast<size_t>(selected)];
  return true;
}

LRESULT CALLBACK DownloadsWindowProc(HWND window, UINT message,
                                      WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_GETMINMAXINFO: {
      auto* limits = reinterpret_cast<MINMAXINFO*>(lparam);
      if (limits) {
        limits->ptMinTrackSize.x = 640;
        limits->ptMinTrackSize.y = 420;
      }
      return 0;
    }
    case WM_CREATE: {
      g_downloads_list = CreateWindowExW(
          WS_EX_CLIENTEDGE, WC_LISTVIEWW, nullptr,
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
              LVS_SHOWSELALWAYS,
          8, 8, 760, 320, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDownloadsListId)),
          GetModuleHandleW(nullptr), nullptr);
      if (g_downloads_list) {
        ListView_SetExtendedListViewStyle(g_downloads_list,
            LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
        AddListViewColumn(g_downloads_list, 0, L"File", 300);
        AddListViewColumn(g_downloads_list, 1, L"Status", 110);
        AddListViewColumn(g_downloads_list, 2, L"Progress", 90);
        AddListViewColumn(g_downloads_list, 3, L"Size", 180);
      }
      const struct ButtonSpec { int id; const wchar_t* label; int width; } buttons[] = {
          {kPauseDownloadId, L"Pause", 64},
          {kResumeDownloadId, L"Resume", 72},
          {kCancelDownloadId, L"Cancel", 64},
          {kRetryDownloadId, L"Retry", 64},
          {kOpenDownloadId, L"Open", 64},
          {kShowDownloadFolderId, L"Show in folder", 112},
          {kClearDownloadsId, L"Clear finished", 112}};
      int x = 8;
      for (const auto& spec : buttons) {
        CreateWindowExW(0, L"BUTTON", spec.label,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            x, 340, spec.width, 28, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(spec.id)),
            GetModuleHandleW(nullptr), nullptr);
        x += spec.width + 6;
      }
      if (!g_downloads_list) return -1;
      ApplyTheme(window);
      RefreshDownloadsWindow();
      return 0;
    }
    case WM_SIZE: {
      const int width = LOWORD(lparam);
      const int height = HIWORD(lparam);
      if (g_downloads_list)
        MoveWindow(g_downloads_list, 8, 8, std::max(100, width - 16),
                   std::max(80, height - 52), TRUE);
      int x = 8;
      const int y = std::max(60, height - 36);
      const struct ButtonSpec { int id; int width; } buttons[] = {
          {kPauseDownloadId, 64}, {kResumeDownloadId, 72},
          {kCancelDownloadId, 64}, {kRetryDownloadId, 64},
          {kOpenDownloadId, 64},
          {kShowDownloadFolderId, 112}, {kClearDownloadsId, 112}};
      for (const auto& spec : buttons) {
        HWND button = GetDlgItem(window, spec.id);
        if (button) MoveWindow(button, x, y, spec.width, 28, TRUE);
        x += spec.width + 6;
      }
      return 0;
    }
    case WM_NOTIFY: {
      const auto* header = reinterpret_cast<const NMHDR*>(lparam);
      if (header && header->idFrom == kDownloadsListId &&
          header->code == NM_DBLCLK) {
        BrowserDownloadInfo item;
        if (GetSelectedDownload(item) && item.is_complete && !item.full_path.empty())
          ShellExecuteW(nullptr, L"open", item.full_path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return 0;
      }
      break;
    }
    case WM_COMMAND: {
      if (!g_handler) return 0;
      BrowserDownloadInfo item;
      if (LOWORD(wparam) == kPauseDownloadId && GetSelectedDownload(item))
        g_handler->PauseDownload(item.identifier);
      else if (LOWORD(wparam) == kResumeDownloadId && GetSelectedDownload(item))
        g_handler->ResumeDownload(item.identifier);
      else if (LOWORD(wparam) == kCancelDownloadId && GetSelectedDownload(item))
        g_handler->CancelDownload(item.identifier);
      else if (LOWORD(wparam) == kRetryDownloadId && GetSelectedDownload(item)) {
        auto active = g_handler->GetActiveBrowser();
        if (active && !item.url.empty())
          active->GetHost()->StartDownload(ToUtf8(item.url));
      } else if (LOWORD(wparam) == kOpenDownloadId && GetSelectedDownload(item)) {
        if (item.is_complete && !item.full_path.empty())
          ShellExecuteW(nullptr, L"open", item.full_path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
      } else if (LOWORD(wparam) == kShowDownloadFolderId && GetSelectedDownload(item)) {
        if (!item.full_path.empty()) {
          const std::wstring args = L"/select,\"" + item.full_path + L"\"";
          ShellExecuteW(nullptr, L"open", L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
        }
      } else if (LOWORD(wparam) == kClearDownloadsId) {
        g_handler->ClearFinishedDownloads();
        if (g_store) g_store->ClearDownloads();
      }
      return 0;
    }
    case WM_CLOSE:
      ShowWindow(window, SW_HIDE);
      return 0;
    case WM_DESTROY:
      g_downloads_window = nullptr;
      g_downloads_list = nullptr;
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

void ShowDownloadsWindow(HWND owner) {
  if (g_downloads_window && IsWindow(g_downloads_window)) {
    ShowWindow(g_downloads_window, SW_SHOW);
    SetForegroundWindow(g_downloads_window);
    RefreshDownloadsWindow();
    return;
  }
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = DownloadsWindowProc;
  window_class.hInstance = GetModuleHandleW(nullptr);
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = kDownloadsWindowClass;
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
  g_downloads_window = CreateWindowExW(
      WS_EX_TOOLWINDOW, kDownloadsWindowClass, L"Northstar — Downloads",
      WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 820, 440,
      owner, nullptr, GetModuleHandleW(nullptr), nullptr);
  if (g_downloads_window) {
    ShowWindow(g_downloads_window, SW_SHOW);
    UpdateWindow(g_downloads_window);
  }
}


void RefreshExtensionsWindow() {
  if (!g_extensions_list || !IsWindow(g_extensions_list) ||
      !g_extension_manager) return;
  ListView_DeleteAllItems(g_extensions_list);
  int row = 0;
  for (const auto& extension : g_extension_manager->GetExtensions()) {
    SetListViewCell(g_extensions_list, row, 0, extension.name);
    std::wstring manifest_label = extension.manifest_version == 2
        ? L"MV2 (legacy)" : L"MV3";
    if (extension.has_service_worker) manifest_label += L" / worker";
    SetListViewCell(g_extensions_list, row, 1, manifest_label);
    SetListViewCell(g_extensions_list, row, 2,
        extension.enabled ? L"Enabled (restart to apply)" : L"Disabled (restart to apply)");
    SetListViewCell(g_extensions_list, row, 3, extension.version);
    SetListViewCell(g_extensions_list, row, 4, extension.directory);
    ++row;
  }
  if (g_extension_status) {
    SetWindowTextW(g_extension_status,
        L"Restart to apply changes. API availability depends on this CEF build.");
  }

}

bool GetSelectedExtension(BrowserCtrl::Extensions::ExtensionInfo& result) {
  if (!g_extensions_list || !g_extension_manager) return false;
  const int selected = ListView_GetNextItem(g_extensions_list, -1, LVNI_SELECTED);
  const auto& extensions = g_extension_manager->GetExtensions();
  if (selected < 0 || static_cast<size_t>(selected) >= extensions.size()) return false;
  result = extensions[static_cast<size_t>(selected)];
  return true;
}

bool BrowseForExtensionFolder(HWND owner, std::wstring& selected_path) {
  const HRESULT com_result = OleInitialize(nullptr);
  if (FAILED(com_result) && com_result != RPC_E_CHANGED_MODE) return false;

  BROWSEINFOW browse{};
  browse.hwndOwner = owner;
  browse.lpszTitle = L"Select an unpacked extension folder containing manifest.json";
  browse.ulFlags = BIF_RETURNONLYFSDIRS;
  if (com_result != RPC_E_CHANGED_MODE) browse.ulFlags |= BIF_NEWDIALOGSTYLE;
  PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&browse);
  if (!item) {
    if (SUCCEEDED(com_result)) OleUninitialize();
    return false;
  }
  wchar_t path[MAX_PATH]{};
  const bool selected = SHGetPathFromIDListW(item, path) != FALSE;
  CoTaskMemFree(item);
  if (SUCCEEDED(com_result)) OleUninitialize();
  if (!selected) return false;
  selected_path = path;
  return true;
}

LRESULT CALLBACK ExtensionsWindowProc(HWND window, UINT message,
                                       WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_GETMINMAXINFO: {
      auto* limits = reinterpret_cast<MINMAXINFO*>(lparam);
      if (limits) {
        limits->ptMinTrackSize.x = 640;
        limits->ptMinTrackSize.y = 400;
      }
      return 0;
    }
    case WM_CREATE: {
      g_extensions_list = CreateWindowExW(
          WS_EX_CLIENTEDGE, WC_LISTVIEWW, nullptr,
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
              LVS_SHOWSELALWAYS,
          8, 8, 680, 300, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExtensionsListId)),
          GetModuleHandleW(nullptr), nullptr);
      if (g_extensions_list) {
        ListView_SetExtendedListViewStyle(g_extensions_list,
            LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
        AddListViewColumn(g_extensions_list, 0, L"Extension", 150);
        AddListViewColumn(g_extensions_list, 1, L"Manifest", 110);
        AddListViewColumn(g_extensions_list, 2, L"State", 160);
        AddListViewColumn(g_extensions_list, 3, L"Version", 90);
        AddListViewColumn(g_extensions_list, 4, L"Folder", 260);
      }
      CreateWindowExW(0, L"BUTTON", L"Install folder...",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 8, 320, 112, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInstallExtensionId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Enable / Disable",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 126, 320, 116, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kToggleExtensionId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Remove",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 248, 320, 76, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRemoveExtensionId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Open folder",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 330, 320, 92, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpenExtensionFolderId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"API support",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 428, 320, 104, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExtensionApiSupportId)),
          GetModuleHandleW(nullptr), nullptr);
      g_extension_status = CreateWindowExW(
          0, L"STATIC", L"Changes require a restart.",
          WS_CHILD | WS_VISIBLE | SS_LEFT, 8, 356, 680, 22, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);
      if (!g_extensions_list || !g_extension_status) return -1;
      ApplyTheme(window);
      RefreshExtensionsWindow();
      return 0;
    }
    case WM_SIZE: {
      const int width = LOWORD(lparam);
      const int height = HIWORD(lparam);
      if (g_extensions_list)
        MoveWindow(g_extensions_list, 8, 8, std::max(100, width - 16),
                   std::max(100, height - 88), TRUE);
      if (g_extension_status)
        MoveWindow(g_extension_status, 8, height - 28,
                   std::max(100, width - 16), 22, TRUE);
      const int y = std::max(116, height - 64);
      const struct ButtonSpec { int id; int x; int width; } buttons[] = {
          {kInstallExtensionId, 8, 112},
          {kToggleExtensionId, 126, 116},
          {kRemoveExtensionId, 248, 76},
          {kOpenExtensionFolderId, 330, 92},
          {kExtensionApiSupportId, 428, 104}};
      for (const auto& spec : buttons) {
        HWND button = GetDlgItem(window, spec.id);
        if (button) MoveWindow(button, spec.x, y, spec.width, 28, TRUE);
      }
      return 0;
    }
    case WM_COMMAND: {
      const int command = LOWORD(wparam);

      if (!g_extension_manager) return 0;
      if (command == kExtensionApiSupportId) {
        if (g_handler) g_handler->CreateTab(L"chrome://extensions-support");
        return 0;
      }
      if (command == kInstallExtensionId) {
        std::wstring source;
        if (BrowseForExtensionFolder(window, source)) {
          if (!g_extension_manager->InstallFromDirectory(source)) {
            MessageBoxW(window,
                L"Could not install this folder. Select an unpacked extension "
                L"with a root manifest.json and a unique folder name.",
                L"Extension install failed", MB_OK | MB_ICONWARNING);
          }
          RefreshExtensionsWindow();
        }
        return 0;
      }
      BrowserCtrl::Extensions::ExtensionInfo selected;
      if (command == kToggleExtensionId &&
          GetSelectedExtension(selected)) {
        if (!g_extension_manager->SetEnabled(selected.directory,
                                             !selected.enabled)) {
          MessageBoxW(window, L"Could not update this extension.",
                      L"Extension manager", MB_OK | MB_ICONWARNING);
        }
        RefreshExtensionsWindow();
      } else if (command == kRemoveExtensionId &&
                 GetSelectedExtension(selected)) {
        const int answer = MessageBoxW(
            window,
            L"Remove this extension from the active extension set? Its files "
            L"will be moved aside until the browser is restarted.",
            L"Remove extension", MB_YESNO | MB_ICONQUESTION);
        if (answer == IDYES &&
            !g_extension_manager->Remove(selected.directory)) {
          MessageBoxW(window, L"Could not remove this extension.",
                      L"Extension manager", MB_OK | MB_ICONWARNING);
        }
        RefreshExtensionsWindow();
      } else if (command == kOpenExtensionFolderId &&
                 GetSelectedExtension(selected)) {
        ShellExecuteW(window, L"open", selected.directory.c_str(),
                      nullptr, nullptr, SW_SHOWNORMAL);
      }
      return 0;
    }
    case WM_CLOSE:
      ShowWindow(window, SW_HIDE);
      return 0;
    case WM_DESTROY:
      g_extensions_window = nullptr;
      g_extensions_list = nullptr;
      g_extension_status = nullptr;
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

void ShowExtensionsWindow(HWND owner) {
  if (g_extensions_window && IsWindow(g_extensions_window)) {
    ShowWindow(g_extensions_window, SW_SHOW);
    SetForegroundWindow(g_extensions_window);
    RefreshExtensionsWindow();
    return;
  }
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = ExtensionsWindowProc;
  window_class.hInstance = GetModuleHandleW(nullptr);
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = kExtensionsWindowClass;
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
  g_extensions_window = CreateWindowExW(
      WS_EX_TOOLWINDOW, kExtensionsWindowClass,
      L"Northstar — Extensions", WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, CW_USEDEFAULT, 720, 440,
      owner, nullptr, GetModuleHandleW(nullptr), nullptr);
  if (g_extensions_window) {
    ShowWindow(g_extensions_window, SW_SHOW);
    UpdateWindow(g_extensions_window);
  }
}

void RefreshTabButtons(HWND window) {
  const auto tabs = g_handler ? g_handler->GetTabs() : std::vector<BrowserTabInfo>{};
  const auto active = g_handler ? g_handler->GetActiveBrowser() : nullptr;
  const int active_id = active ? active->GetIdentifier() : -1;

  if (g_tab_control && IsWindow(g_tab_control)) {
    TabCtrl_DeleteAllItems(g_tab_control);
    int active_index = -1;
    for (size_t i = 0; i < tabs.size(); ++i) {
      std::wstring label = BrowserCtrl::Tabs::BuildVerticalTabLabel(
          tabs[i].title, tabs[i].is_loading, tabs[i].is_private);
      if (label.size() > 48) label = label.substr(0, 45) + L"...";
      TCITEMW item{};
      item.mask = TCIF_TEXT;
      item.pszText = label.data();
      TabCtrl_InsertItem(g_tab_control, static_cast<int>(i), &item);
      if (tabs[i].identifier == active_id) active_index = static_cast<int>(i);
    }
    if (active_index >= 0) TabCtrl_SetCurSel(g_tab_control, active_index);
  }

  if (g_vertical_tabs_list && IsWindow(g_vertical_tabs_list)) {
    const LRESULT previous_top =
        SendMessageW(g_vertical_tabs_list, LB_GETTOPINDEX, 0, 0);
    SendMessageW(g_vertical_tabs_list, LB_RESETCONTENT, 0, 0);
    g_vertical_tab_ids.clear();
    int selected_index = -1;
    for (const auto& tab : tabs) {
      const std::wstring label = BrowserCtrl::Tabs::BuildVerticalTabLabel(
          tab.title, tab.is_loading, tab.is_private);
      const LRESULT index = SendMessageW(g_vertical_tabs_list, LB_ADDSTRING, 0,
          reinterpret_cast<LPARAM>(label.c_str()));
      if (index == LB_ERR || index == LB_ERRSPACE) continue;
      g_vertical_tab_ids.push_back(tab.identifier);
      if (tab.identifier == active_id) selected_index = static_cast<int>(index);
    }
    if (selected_index >= 0)
      SendMessageW(g_vertical_tabs_list, LB_SETCURSEL, selected_index, 0);
    if (previous_top > 0 && !g_vertical_tab_ids.empty()) {
      const size_t top = std::min(static_cast<size_t>(previous_top),
                                  g_vertical_tab_ids.size() - 1);
      SendMessageW(g_vertical_tabs_list, LB_SETTOPINDEX,
                   static_cast<WPARAM>(top), 0);
    }
  }

  RECT client{};
  GetClientRect(window, &client);
  if (g_vertical_tabs_enabled) {
    const int sidebar_width = BrowserCtrl::Tabs::GetVerticalTabsSidebarWidth(
        client.right - client.left, g_vertical_tabs_width);
    if (g_vertical_tabs_heading)
      MoveWindow(g_vertical_tabs_heading, 10, 10, 92, 24, TRUE);
    if (g_close_tab_button)
      MoveWindow(g_close_tab_button, sidebar_width - 82, 5, 32, 30, TRUE);
    if (g_new_tab_button)
      MoveWindow(g_new_tab_button, sidebar_width - 44, 5, 36, 30, TRUE);
  } else {
    if (g_tab_control)
      MoveWindow(g_tab_control, 8, 4, std::max(120, client.right - 98), 32, TRUE);
    if (g_close_tab_button)
      MoveWindow(g_close_tab_button, client.right - 82, 5, 32, 30, TRUE);
    if (g_new_tab_button)
      MoveWindow(g_new_tab_button, client.right - 44, 5, 36, 30, TRUE);
  }
}

void PopulateEntryMenu(HMENU menu, bool bookmarks) {
  if (!menu || !g_store) return;
  while (GetMenuItemCount(menu) > 0) DeleteMenu(menu, 0, MF_BYPOSITION);
  g_menu_entries = bookmarks ? g_store->GetBookmarks() : g_store->GetHistory(30);
  if (!bookmarks) std::reverse(g_menu_entries.begin(), g_menu_entries.end());
  const int base = bookmarks ? kBookmarkMenuBase : kHistoryMenuBase;
  if (g_menu_entries.empty()) {
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0,
                bookmarks ? L"No bookmarks yet" : L"No history yet");
    return;
  }
  for (size_t i = 0; i < g_menu_entries.size(); ++i) {
    std::wstring label = g_menu_entries[i].title.empty()
        ? g_menu_entries[i].url : g_menu_entries[i].title;
    if (label.size() > 72) label = label.substr(0, 69) + L"...";
    AppendMenuW(menu, MF_STRING, base + static_cast<UINT>(i), label.c_str());
  }
}


void RefreshAdBlockWindow() {
  if (!g_adblock_window || !IsWindow(g_adblock_window) ||
      !g_adblock_list || !g_handler) return;
  SendMessageW(g_adblock_list, LB_RESETCONTENT, 0, 0);
  for (const auto& domain : g_handler->GetCustomBlockedDomains()) {
    const std::wstring item = L"Block: " + domain;
    SendMessageW(g_adblock_list, LB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(item.c_str()));
  }
  for (const auto& domain : g_handler->GetAllowedDomains()) {
    const std::wstring item = L"Allow: " + domain;
    SendMessageW(g_adblock_list, LB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(item.c_str()));
  }
  const bool enabled = g_handler->IsAdBlockEnabled();
  const std::wstring status = std::wstring(enabled ? L"Enabled" : L"Disabled") +
      L"  |  Blocked requests this session: " +
      std::to_wstring(g_handler->GetBlockedRequestCount());
  SetWindowTextW(g_adblock_status, status.c_str());
  SetWindowTextW(g_adblock_toggle_button,
                 enabled ? L"Disable ad blocking" : L"Enable ad blocking");
}

std::wstring ReadAdBlockDomain() {
  wchar_t buffer[256]{};
  GetWindowTextW(g_adblock_domain_edit, buffer,
                 static_cast<int>((sizeof(buffer) / sizeof(buffer[0]))));
  std::wstring value(buffer);
  const size_t first = value.find_first_not_of(L" \t\r\n");
  if (first == std::wstring::npos) return {};
  const size_t last = value.find_last_not_of(L" \t\r\n");
  return value.substr(first, last - first + 1);
}

LRESULT CALLBACK AdBlockWindowProc(HWND window, UINT message,
                                   WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE:
      g_adblock_domain_edit = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
          12, 12, 420, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdBlockDomainEditId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Block domain", WS_CHILD | WS_VISIBLE |
          BS_PUSHBUTTON, 442, 12, 110, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdBlockAddBlockId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Allow domain", WS_CHILD | WS_VISIBLE |
          BS_PUSHBUTTON, 558, 12, 110, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdBlockAddAllowId)),
          GetModuleHandleW(nullptr), nullptr);
      g_adblock_list = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP |
          WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
          12, 52, 656, 260, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdBlockListId)),
          GetModuleHandleW(nullptr), nullptr);
      g_adblock_toggle_button = CreateWindowExW(
          0, L"BUTTON", L"Disable ad blocking", WS_CHILD | WS_VISIBLE |
          BS_PUSHBUTTON, 12, 324, 160, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdBlockToggleId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Remove selected", WS_CHILD | WS_VISIBLE |
          BS_PUSHBUTTON, 182, 324, 140, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdBlockRemoveId)),
          GetModuleHandleW(nullptr), nullptr);
      g_adblock_status = CreateWindowExW(
          0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
          12, 366, 656, 24, window, nullptr, GetModuleHandleW(nullptr), nullptr);
      if (!g_adblock_domain_edit || !g_adblock_list ||
          !g_adblock_toggle_button || !g_adblock_status) return -1;
      ApplyTheme(window);
      RefreshAdBlockWindow();
      return 0;
    case WM_COMMAND: {
      if (!g_handler) return 0;
      const int command = LOWORD(wparam);
      if (command == kAdBlockToggleId) {
        g_handler->SetAdBlockEnabled(!g_handler->IsAdBlockEnabled());
        RefreshAdBlockWindow();
      } else if (command == kAdBlockAddBlockId ||
                 command == kAdBlockAddAllowId) {
        const std::wstring domain = ReadAdBlockDomain();
        const bool added = command == kAdBlockAddBlockId
            ? g_handler->AddBlockedDomain(domain)
            : g_handler->AddAllowedDomain(domain);
        if (added) {
          SetWindowTextW(g_adblock_domain_edit, L"");
          RefreshAdBlockWindow();
        } else {
          MessageBoxW(window, L"Enter a valid domain name, such as example.com.",
                      L"Northstar ad blocking", MB_OK | MB_ICONINFORMATION);
        }
      } else if (command == kAdBlockRemoveId) {
        const LRESULT selected = SendMessageW(g_adblock_list, LB_GETCURSEL, 0, 0);
        if (selected != LB_ERR) {
          wchar_t buffer[300]{};
          SendMessageW(g_adblock_list, LB_GETTEXT, selected,
                       reinterpret_cast<LPARAM>(buffer));
          const std::wstring item(buffer);
          if (item.rfind(L"Block: ", 0) == 0)
            g_handler->RemoveBlockedDomain(item.substr(7));
          else if (item.rfind(L"Allow: ", 0) == 0)
            g_handler->RemoveAllowedDomain(item.substr(7));
          RefreshAdBlockWindow();
        }
      }
      return 0;
    }
    case WM_CLOSE:
      DestroyWindow(window);
      return 0;
    case WM_DESTROY:
      g_adblock_window = nullptr;
      g_adblock_domain_edit = nullptr;
      g_adblock_list = nullptr;
      g_adblock_status = nullptr;
      g_adblock_toggle_button = nullptr;
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

void ShowAdBlockWindow(HWND owner) {
  if (g_adblock_window && IsWindow(g_adblock_window)) {
    ShowWindow(g_adblock_window, SW_SHOW);
    SetForegroundWindow(g_adblock_window);
    RefreshAdBlockWindow();
    return;
  }
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = AdBlockWindowProc;
  window_class.hInstance = GetModuleHandleW(nullptr);
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = L"NorthstarAdBlockSettingsWindow";
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
  g_adblock_window = CreateWindowExW(
      WS_EX_TOOLWINDOW, window_class.lpszClassName, L"Northstar — Ad blocking",
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
      CW_USEDEFAULT, CW_USEDEFAULT, 700, 440, owner, nullptr,
      window_class.hInstance, nullptr);
  if (g_adblock_window) {
    ShowWindow(g_adblock_window, SW_SHOW);
    UpdateWindow(g_adblock_window);
    RefreshAdBlockWindow();
  }
}


void RefreshVpnToolbar() {
  if (!g_vpn_toolbar_button || !IsWindow(g_vpn_toolbar_button)) return;
  const auto active = BrowserCtrl::Vpn::GetActiveConnections();
  SetWindowTextW(g_vpn_toolbar_button,
                 active.empty() ? L"○ VPN" : L"● VPN");
}

bool ContainsVpnEntry(
    const std::vector<BrowserCtrl::Vpn::VpnConnection>& connections,
    const BrowserCtrl::Vpn::VpnProfile& profile) {
  return std::any_of(
      connections.begin(), connections.end(),
      [&profile](const BrowserCtrl::Vpn::VpnConnection& connection) {
        return lstrcmpiW(connection.name.c_str(), profile.name.c_str()) == 0 &&
               lstrcmpiW(connection.phonebook_path.c_str(),
                         profile.phonebook_path.c_str()) == 0;
      });
}

void UpdateVpnButtons() {
  if (!g_vpn_list) return;
  const LRESULT selected = SendMessageW(g_vpn_list, LB_GETCURSEL, 0, 0);
  const bool valid = selected >= 0 &&
      static_cast<size_t>(selected) < g_vpn_entries.size();
  bool active = false;
  if (valid) {
    const auto connections = BrowserCtrl::Vpn::GetActiveConnections();
    active = ContainsVpnEntry(
        connections, g_vpn_entries[static_cast<size_t>(selected)]);
  }
  if (g_vpn_connect_button)
    EnableWindow(g_vpn_connect_button, valid && !active);
  if (g_vpn_disconnect_button)
    EnableWindow(g_vpn_disconnect_button, valid && active);
}

void RefreshVpnWindow() {
  if (!g_vpn_window || !IsWindow(g_vpn_window) || !g_vpn_list) return;
  BrowserCtrl::Vpn::VpnProfile previous_selection;
  bool has_previous_selection = false;
  const LRESULT previous_index =
      SendMessageW(g_vpn_list, LB_GETCURSEL, 0, 0);
  if (previous_index >= 0 &&
      static_cast<size_t>(previous_index) < g_vpn_entries.size()) {
    previous_selection = g_vpn_entries[static_cast<size_t>(previous_index)];
    has_previous_selection = true;
  }

  g_vpn_entries = BrowserCtrl::Vpn::GetConfiguredVpnEntries();
  const auto active = BrowserCtrl::Vpn::GetActiveConnections();
  RefreshVpnToolbar();
  SendMessageW(g_vpn_list, LB_RESETCONTENT, 0, 0);

  if (g_vpn_entries.empty()) {
    SendMessageW(g_vpn_list, LB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(L"No saved Windows VPN profiles found."));
    SetWindowTextW(g_vpn_status,
                   L"No saved VPN profiles found. Add one in Windows VPN settings.");
    UpdateVpnButtons();
    return;
  }

  int selection = 0;
  int max_label_width = 0;
  HDC list_dc = GetDC(g_vpn_list);
  for (size_t i = 0; i < g_vpn_entries.size(); ++i) {
    const auto& profile = g_vpn_entries[i];
    const bool connected = ContainsVpnEntry(active, profile);
    const std::wstring phonebook = profile.phonebook_path.empty()
        ? L"Default phonebook" : profile.phonebook_path;
    const std::wstring label = profile.name + L"  [" + phonebook + L"]" +
        (connected ? L"  — Connected" : L"  — Disconnected");
    SendMessageW(g_vpn_list, LB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(label.c_str()));
    if (list_dc) {
      SIZE label_size{};
      if (GetTextExtentPoint32W(list_dc, label.c_str(),
                                static_cast<int>(label.size()), &label_size)) {
        max_label_width = std::max(max_label_width, label_size.cx + 24);
      }
    }
    if (has_previous_selection &&
        lstrcmpiW(profile.name.c_str(), previous_selection.name.c_str()) == 0 &&
        lstrcmpiW(profile.phonebook_path.c_str(),
                  previous_selection.phonebook_path.c_str()) == 0) {
      selection = static_cast<int>(i);
    }
  }
  if (list_dc) ReleaseDC(g_vpn_list, list_dc);
  SendMessageW(g_vpn_list, LB_SETHORIZONTALEXTENT, max_label_width, 0);
  SendMessageW(g_vpn_list, LB_SETCURSEL, selection, 0);

  if (active.empty()) {
    SetWindowTextW(g_vpn_status,
                   L"Windows reports no active VPN connection. Select a profile to connect.");
  } else {
    const std::wstring status =
        L"Windows reports " + std::to_wstring(active.size()) +
        (active.size() == 1 ? L" active VPN connection." :
                              L" active VPN connections.");
    SetWindowTextW(g_vpn_status, status.c_str());
  }
  UpdateVpnButtons();
}

LRESULT CALLBACK VpnWindowProc(HWND window, UINT message,
                               WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE:
      g_vpn_status = CreateWindowExW(
          0, L"STATIC", L"Checking Windows VPN status...",
          WS_CHILD | WS_VISIBLE | SS_LEFT,
          14, 14, 520, 24, window, nullptr, GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(
          0, L"STATIC", L"Saved Windows VPN profiles:",
          WS_CHILD | WS_VISIBLE | SS_LEFT,
          14, 42, 520, 20, window, nullptr, GetModuleHandleW(nullptr), nullptr);
      g_vpn_list = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"LISTBOX", L"",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL |
              LBS_NOINTEGRALHEIGHT | LBS_NOTIFY,
          14, 64, 520, 142, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVpnListId)),
          GetModuleHandleW(nullptr), nullptr);
      g_vpn_connect_button = CreateWindowExW(
          0, L"BUTTON", L"Connect",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          14, 218, 110, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVpnConnectId)),
          GetModuleHandleW(nullptr), nullptr);
      g_vpn_disconnect_button = CreateWindowExW(
          0, L"BUTTON", L"Disconnect",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          132, 218, 126, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVpnDisconnectId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(
          0, L"BUTTON", L"Refresh",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          266, 218, 96, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVpnRefreshId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(
          0, L"BUTTON", L"Windows settings",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          370, 218, 164, 32, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVpnSettingsId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(
          0, L"STATIC",
          L"Northstar uses Windows RAS and the saved VPN profile. Windows handles authentication in its own connection dialog; Northstar does not collect or store VPN passwords. A connected status does not prove that every app or destination uses the tunnel.",
          WS_CHILD | WS_VISIBLE | SS_LEFT,
          14, 264, 520, 76, window, nullptr, GetModuleHandleW(nullptr), nullptr);
      if (!g_vpn_status || !g_vpn_list || !g_vpn_connect_button ||
          !g_vpn_disconnect_button) return -1;
      ApplyTheme(window);
      EnableWindow(g_vpn_connect_button, FALSE);
      EnableWindow(g_vpn_disconnect_button, FALSE);
      RefreshVpnWindow();
      return 0;
    case WM_COMMAND:
      if (LOWORD(wparam) == kVpnListId &&
          HIWORD(wparam) == LBN_SELCHANGE) {
        UpdateVpnButtons();
        return 0;
      }
      if (LOWORD(wparam) == kVpnRefreshId) {
        RefreshVpnWindow();
        return 0;
      }
      if (LOWORD(wparam) == kVpnConnectId) {
        const LRESULT selected =
            SendMessageW(g_vpn_list, LB_GETCURSEL, 0, 0);
        if (selected < 0 ||
            static_cast<size_t>(selected) >= g_vpn_entries.size()) return 0;
        DWORD error_code = ERROR_SUCCESS;
        if (!BrowserCtrl::Vpn::ConnectEntry(
                g_vpn_entries[static_cast<size_t>(selected)], window,
                &error_code)) {
          if (error_code == ERROR_SUCCESS || error_code == ERROR_CANCELLED) {
            RefreshVpnWindow();
            SetWindowTextW(g_vpn_status,
                L"The Windows VPN connection dialog was canceled.");
          } else {
            const std::wstring message = BrowserCtrl::Vpn::GetErrorText(error_code);
            RefreshVpnWindow();
            const std::wstring status = L"Connection failed: " + message;
            SetWindowTextW(g_vpn_status, status.c_str());
            MessageBoxW(window, message.c_str(), L"Northstar VPN",
                        MB_OK | MB_ICONWARNING);
          }
        } else {
          RefreshVpnWindow();
        }
        return 0;
      }
      if (LOWORD(wparam) == kVpnDisconnectId) {
        const LRESULT selected =
            SendMessageW(g_vpn_list, LB_GETCURSEL, 0, 0);
        if (selected < 0 ||
            static_cast<size_t>(selected) >= g_vpn_entries.size()) return 0;
        DWORD error_code = ERROR_SUCCESS;
        if (!BrowserCtrl::Vpn::DisconnectEntry(
                g_vpn_entries[static_cast<size_t>(selected)], &error_code)) {
          const std::wstring message = BrowserCtrl::Vpn::GetErrorText(error_code);
          const std::wstring status = L"Disconnect failed: " + message;
          SetWindowTextW(g_vpn_status, status.c_str());
          MessageBoxW(window, message.c_str(), L"Northstar VPN",
                      MB_OK | MB_ICONWARNING);
        } else {
          RefreshVpnWindow();
          SetWindowTextW(g_vpn_status,
              L"Windows accepted the disconnect request. Status may take a moment to update.");
        }
        return 0;
      }
      if (LOWORD(wparam) == kVpnSettingsId) {
        if (!BrowserCtrl::Vpn::OpenWindowsVpnSettings()) {
          MessageBoxW(window, L"Windows VPN settings could not be opened.",
                      L"Northstar VPN", MB_OK | MB_ICONWARNING);
        }
        return 0;
      }
      return 0;
    case WM_CLOSE:
      DestroyWindow(window);
      return 0;
    case WM_DESTROY:
      g_vpn_window = nullptr;
      g_vpn_list = nullptr;
      g_vpn_status = nullptr;
      g_vpn_connect_button = nullptr;
      g_vpn_disconnect_button = nullptr;
      g_vpn_entries.clear();
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

void ShowVpnWindow(HWND owner) {
  if (g_vpn_window && IsWindow(g_vpn_window)) {
    ShowWindow(g_vpn_window, SW_SHOW);
    SetForegroundWindow(g_vpn_window);
    RefreshVpnWindow();
    return;
  }
  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = VpnWindowProc;
  window_class.hInstance = GetModuleHandleW(nullptr);
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = L"NorthstarVpnStatusWindow";
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
  g_vpn_window = CreateWindowExW(
      WS_EX_TOOLWINDOW, window_class.lpszClassName, L"Northstar — VPN",
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
      CW_USEDEFAULT, CW_USEDEFAULT, 570, 390, owner, nullptr,
      window_class.hInstance, nullptr);
  if (g_vpn_window) {
    ShowWindow(g_vpn_window, SW_SHOW);
    UpdateWindow(g_vpn_window);
    RefreshVpnWindow();
  }
}

HMENU CreateMainMenu() {
  HMENU root = CreateMenu();
  HMENU file = CreatePopupMenu();
  HMENU edit = CreatePopupMenu();
  HMENU view = CreatePopupMenu();
  HMENU history = CreatePopupMenu();
  HMENU bookmarks = CreatePopupMenu();
  HMENU tools = CreatePopupMenu();
  HMENU help = CreatePopupMenu();
  if (!root || !file || !edit || !view || !history || !bookmarks || !tools || !help)
    return root;
  AppendMenuW(file, MF_STRING, kNewTabButtonId, L"New tab\tCtrl+T");
  AppendMenuW(file, MF_STRING, kPrivateTabButtonId, L"New private tab\tCtrl+Shift+N");
  AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(file, MF_STRING, kCloseTabButtonId, L"Close tab\tCtrl+W");
  AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(file, MF_STRING, kExitMenuId, L"Exit");
  AppendMenuW(edit, MF_STRING, kFindMenuId, L"Find in page\tCtrl+F");
  AppendMenuW(view, MF_STRING, kBackButtonId, L"Back\tAlt+Left");
  AppendMenuW(view, MF_STRING, kForwardButtonId, L"Forward\tAlt+Right");
  AppendMenuW(view, MF_STRING, kReloadButtonId, L"Reload\tF5");
  AppendMenuW(view, MF_STRING, kToggleVerticalTabsId, L"Vertical tabs\tCtrl+Shift+V");
  AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(view, MF_STRING, kZoomOutId, L"Zoom out");
  AppendMenuW(view, MF_STRING, kZoomResetId, L"Actual size");
  AppendMenuW(view, MF_STRING, kZoomInId, L"Zoom in");
  g_history_menu = history;
  g_bookmarks_menu = bookmarks;
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"File");
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(edit), L"Edit");
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(view), L"View");
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(history), L"History");
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(bookmarks), L"Bookmarks");
  AppendMenuW(tools, MF_STRING, kDownloadsButtonId, L"Downloads\tCtrl+J");
  AppendMenuW(tools, MF_STRING, kExtensionsButtonId, L"Extensions");
  AppendMenuW(tools, MF_STRING, kAdBlockMenuId, L"Ad blocking...");
  AppendMenuW(tools, MF_STRING, kVpnMenuId, L"VPN status...");
  AppendMenuW(tools, MF_SEPARATOR, 0, nullptr);
  AppendMenuW(tools, MF_STRING, kPasswordManagerMenuId, L"Password manager...");
  AppendMenuW(tools, MF_STRING, kSettingsMenuId, L"Settings...");
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(tools), L"Tools");
  AppendMenuW(help, MF_STRING, kAboutMenuId, L"About Northstar");
  AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Help");
  return root;
}

void ShowEntryMenu(HWND window, bool bookmarks) {
  if (!g_store) return;
  g_menu_entries = bookmarks ? g_store->GetBookmarks() : g_store->GetHistory(30);
  if (!bookmarks) std::reverse(g_menu_entries.begin(), g_menu_entries.end());
  const int command_base = bookmarks ? kBookmarkMenuBase : kHistoryMenuBase;
  HMENU menu = CreatePopupMenu();
  if (!menu) return;
  if (g_menu_entries.empty()) {
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0,
                bookmarks ? L"No bookmarks yet" : L"No history yet");
  } else {
    for (size_t i = 0; i < g_menu_entries.size(); ++i) {
      std::wstring label = g_menu_entries[i].title.empty()
          ? g_menu_entries[i].url : g_menu_entries[i].title;
      if (label.size() > 64) label = label.substr(0, 61) + L"...";
      AppendMenuW(menu, MF_STRING, command_base + i, label.c_str());
    }
  }
  RECT rect{};
  GetWindowRect(bookmarks ? g_bookmark_button : g_history_button, &rect);
  TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
                 rect.left, rect.bottom, 0, window, nullptr);
  DestroyMenu(menu);
}

void SaveCurrentSession() {
  if (!g_store || !g_handler) return;
  const auto tabs = g_handler->GetTabs();
  // Do not let a private-only session overwrite the last normal session.
  if (tabs.empty()) return;

  std::vector<BrowserEntry> entries;
  for (const auto& tab : tabs) {
    if (!tab.is_private) entries.push_back({tab.title, tab.url});
  }
  if (entries.empty()) return;
  g_store->SaveSession(entries);
}

void CloseActiveTab() {
  if (!g_handler) return;
  auto active = g_handler->GetActiveBrowser();
  if (!active) return;
  const auto tabs = g_handler->GetTabs();
  if (g_store && !g_handler->IsPrivateTab(active->GetIdentifier())) {
    std::vector<BrowserEntry> remaining_tabs;
    for (const auto& tab : tabs) {
      if (!tab.is_private && tab.identifier != active->GetIdentifier()) {
        remaining_tabs.push_back({tab.title, tab.url});
      }
    }
    g_store->SaveSession(remaining_tabs);
  }
  if (tabs.size() == 1) g_session_saved = true;
  g_handler->CloseTab(active->GetIdentifier());
}

void ResizeControls(HWND window) {
  RECT client{};
  GetClientRect(window, &client);
  const int width = client.right - client.left;
  const int height = client.bottom - client.top;
  const int sidebar_width = g_vertical_tabs_enabled
      ? BrowserCtrl::Tabs::GetVerticalTabsSidebarWidth(width, g_vertical_tabs_width)
      : 0;
  const int toolbar_width = std::max(0, width - sidebar_width);
  const int toolbar_y = kTabBarHeight + 6;
  const bool compact_toolbar = toolbar_width < 940;
  const bool minimal_toolbar = toolbar_width < 590;
  const bool compact_find = toolbar_width < 420;

  auto show_control = [](HWND control, bool visible) {
    if (control) ShowWindow(control, visible ? SW_SHOW : SW_HIDE);
  };

  show_control(g_tab_control, !g_vertical_tabs_enabled);
  show_control(g_vertical_tabs_list, g_vertical_tabs_enabled);
  show_control(g_vertical_tabs_heading, g_vertical_tabs_enabled);
  show_control(g_close_tab_button, TRUE);
  show_control(g_new_tab_button, TRUE);
  if (g_vertical_tabs_enabled && g_vertical_tabs_list) {
    MoveWindow(g_vertical_tabs_list, 8, 42, std::max(120, sidebar_width - 16),
               std::max(80, height - 50), TRUE);
  }

  show_control(g_back_button, !minimal_toolbar);
  show_control(g_forward_button, !minimal_toolbar);
  show_control(g_reload_button, !minimal_toolbar);
  show_control(g_extensions_button, !compact_toolbar);
  show_control(g_private_tab_button, !compact_toolbar);
  show_control(g_bookmark_button, !compact_toolbar);
  show_control(g_history_button, !compact_toolbar);
  show_control(g_downloads_button, !compact_toolbar);
  show_control(g_vpn_toolbar_button, !compact_toolbar);

  const int address_left = sidebar_width + (minimal_toolbar ? 52 : 170);
  const int action_reserve = compact_toolbar ? 52 : 334;
  const int address_width = std::max(100, width - address_left - action_reserve);
  if (g_menu_button) MoveWindow(g_menu_button, sidebar_width + 8, toolbar_y, 34, 34, TRUE);
  if (g_back_button) MoveWindow(g_back_button, sidebar_width + 48, toolbar_y, 34, 34, TRUE);
  if (g_forward_button) MoveWindow(g_forward_button, sidebar_width + 86, toolbar_y, 34, 34, TRUE);
  if (g_reload_button) MoveWindow(g_reload_button, sidebar_width + 124, toolbar_y, 34, 34, TRUE);
  if (g_address_bar)
    MoveWindow(g_address_bar, address_left, toolbar_y, address_width, 34, TRUE);

  if (!compact_toolbar) {
    if (g_extensions_button) MoveWindow(g_extensions_button, width - 286, toolbar_y, 36, 34, TRUE);
    if (g_private_tab_button) MoveWindow(g_private_tab_button, width - 246, toolbar_y, 36, 34, TRUE);
    if (g_bookmark_button) MoveWindow(g_bookmark_button, width - 206, toolbar_y, 36, 34, TRUE);
    if (g_history_button) MoveWindow(g_history_button, width - 166, toolbar_y, 36, 34, TRUE);
    if (g_downloads_button) MoveWindow(g_downloads_button, width - 126, toolbar_y, 36, 34, TRUE);
    if (g_vpn_toolbar_button) MoveWindow(g_vpn_toolbar_button, width - 86, toolbar_y, 76, 34, TRUE);
  }
  if (g_status_bar)
    MoveWindow(g_status_bar, 8, client.bottom - kStatusBarHeight,
               std::max(100, width - 16), 20, TRUE);
  if (g_go_button) {
    if (!compact_toolbar) MoveWindow(g_go_button, width - 326, toolbar_y, 34, 34, TRUE);
    else MoveWindow(g_go_button, width - 42, toolbar_y, 34, 34, TRUE);
  }
  if (!g_vertical_tabs_enabled) {
    if (g_close_tab_button) MoveWindow(g_close_tab_button, width - 82, 5, 32, 30, TRUE);
    if (g_new_tab_button) MoveWindow(g_new_tab_button, width - 44, 5, 36, 30, TRUE);
    if (g_tab_control) MoveWindow(g_tab_control, 8, 4, std::max(120, width - 98), 32, TRUE);
  } else {
    if (g_close_tab_button) MoveWindow(g_close_tab_button, sidebar_width - 82, 5, 32, 30, TRUE);
    if (g_new_tab_button) MoveWindow(g_new_tab_button, sidebar_width - 44, 5, 36, 30, TRUE);
  }

  const int find_y = kTabBarHeight + kToolbarHeight + 2;
  show_control(g_find_bar, g_find_bar_visible);
  show_control(g_find_previous, g_find_bar_visible && !compact_find);
  show_control(g_find_next, g_find_bar_visible && !compact_find);
  show_control(g_zoom_out, g_find_bar_visible && !compact_find);
  show_control(g_zoom_reset, g_find_bar_visible && !compact_find);
  show_control(g_zoom_in, g_find_bar_visible && !compact_find);
  if (g_find_bar) {
    const int find_width = compact_find ? std::max(80, toolbar_width - 16)
                                        : std::max(120, toolbar_width - 260);
    MoveWindow(g_find_bar, sidebar_width + 8, find_y, find_width, 26, TRUE);
  }
  if (!compact_find) {
    if (g_find_previous) MoveWindow(g_find_previous, width - 244, find_y, 56, 26, TRUE);
    if (g_find_next) MoveWindow(g_find_next, width - 184, find_y, 56, 26, TRUE);
    if (g_zoom_out) MoveWindow(g_zoom_out, width - 120, find_y, 34, 26, TRUE);
    if (g_zoom_reset) MoveWindow(g_zoom_reset, width - 82, find_y, 44, 26, TRUE);
    if (g_zoom_in) MoveWindow(g_zoom_in, width - 34, find_y, 30, 26, TRUE);
  }

  if (g_handler) {
    g_handler->SetVerticalTabsLayout(g_vertical_tabs_enabled, g_vertical_tabs_width);
    g_handler->ResizeBrowsers();
  }
  RefreshTabButtons(window);
}

void ShowFindBar(HWND window) {
  g_find_bar_visible = true;
  ResizeControls(window);
  if (g_find_bar) {
    SetFocus(g_find_bar);
    SendMessageW(g_find_bar, EM_SETSEL, 0, -1);
  }
}

void HideFindBar(HWND window) {
  g_find_bar_visible = false;
  if (g_find_bar) SetWindowTextW(g_find_bar, L"");
  auto browser = g_handler ? g_handler->GetActiveBrowser() : nullptr;
  if (browser) {
    browser->StopFinding(true);
    browser->GetHost()->SetFocus(true);
  }
  ResizeControls(window);
}

void CycleKeyboardFocus() {
  const HWND focus = GetFocus();
  if (focus == g_tab_control || focus == g_vertical_tabs_list) {
    auto browser = g_handler ? g_handler->GetActiveBrowser() : nullptr;
    if (browser) browser->GetHost()->SetFocus(true);
    return;
  }
  if (focus == g_address_bar || focus == g_find_bar) {
    HWND tabs = g_vertical_tabs_enabled ? g_vertical_tabs_list : g_tab_control;
    if (tabs && IsWindowVisible(tabs)) {
      SetFocus(tabs);
      return;
    }
  }
  if (g_address_bar) {
    SetFocus(g_address_bar);
    SendMessageW(g_address_bar, EM_SETSEL, 0, -1);
  }
}

LRESULT CALLBACK AddressBarSubclassProc(HWND window, UINT message,
                                        WPARAM wparam, LPARAM lparam,
                                        UINT_PTR subclass_id,
                                        DWORD_PTR reference_data) {
  const int control_id = GetDlgCtrlID(window);
  if (message == WM_KEYDOWN && wparam == VK_RETURN) {
    if (control_id == kAddressBarId) NavigateToAddress();
    else if (control_id == kFindEditId) FindInPage(true, true);
    else return DefSubclassProc(window, message, wparam, lparam);
    return 0;
  }
  if (message == WM_KEYDOWN && wparam == VK_ESCAPE &&
      control_id == kFindEditId) {
    PostMessageW(GetParent(window), kBrowserShortcutMessage, 27, 0);
    return 0;
  }

  if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) {
    const bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    const bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
    int action = 0;
    if (control && shift && wparam == 'N') action = 24;
    else if (control && shift && wparam == 'V') action = 25;
    else if (wparam == VK_F6) action = 26;
    else if (control && wparam == 'L') action = 1;
    else if (alt && wparam == 'D') action = 1;
    else if (control && wparam == 'T') action = 2;
    else if (control && wparam == 'W') action = 3;
    else if (control && wparam == 'R') action = 4;
    else if (control && wparam == 'F') action = 19;
    else if (control && wparam == VK_OEM_PLUS) action = 20;
    else if (control && wparam == VK_OEM_MINUS) action = 21;
    else if (control && wparam == '0') action = 22;
    else if (control && wparam == 'J') action = 23;
    else if (control && (wparam == VK_TAB || wparam == VK_NEXT))
      action = shift ? 6 : 5;
    else if (control && wparam == VK_PRIOR) action = 6;
    else if (alt && wparam == VK_LEFT) action = 7;
    else if (alt && wparam == VK_RIGHT) action = 8;
    else if (wparam == VK_F5) action = 9;
    else if (control && wparam >= '1' && wparam <= '9')
      action = 10 + static_cast<int>(wparam - '1');

    if (action && PostMessageW(GetParent(window), kBrowserShortcutMessage,
                               action, 0)) {
      return 0;
    }
  }
  return DefSubclassProc(window, message, wparam, lparam);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message,
                            WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE: {
      g_tab_control = CreateWindowExW(
          0, WC_TABCONTROLW, nullptr,
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | TCS_SINGLELINE | TCS_FOCUSONBUTTONDOWN |
              TCS_OWNERDRAWFIXED,
          8, 3, 1170, 30, window, nullptr, GetModuleHandleW(nullptr), nullptr);
      if (g_tab_control) TabCtrl_SetItemSize(g_tab_control, 188, 30);
      g_vertical_tabs_heading = CreateWindowExW(
          0, L"STATIC", L"TABS", WS_CHILD | SS_LEFT,
          10, 10, 92, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVerticalTabsHeadingId)),
          GetModuleHandleW(nullptr), nullptr);
      g_vertical_tabs_list = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
          WS_CHILD | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_TABSTOP,
          8, 42, 224, 600, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVerticalTabsListId)),
          GetModuleHandleW(nullptr), nullptr);
      if (g_vertical_tabs_list)
        SendMessageW(g_vertical_tabs_list, LB_SETITEMHEIGHT, 0, 40);
      g_new_tab_button = CreateWindowExW(
          0, L"BUTTON", L"+", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
          0, 3, 36, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNewTabButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_menu_button = CreateWindowExW(
          0, L"BUTTON", L"☰", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          8, 42, 34, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMenuButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_back_button = CreateWindowExW(
          0, L"BUTTON", L"‹", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          48, 42, 34, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBackButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_forward_button = CreateWindowExW(
          0, L"BUTTON", L"›", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          86, 42, 34, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kForwardButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_reload_button = CreateWindowExW(
          0, L"BUTTON", L"↻", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          124, 42, 34, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kReloadButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_address_bar = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"EDIT", L"https://example.com",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL,
          170, 42, 500, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddressBarId)),
          GetModuleHandleW(nullptr), nullptr);
      g_go_button = CreateWindowExW(
          0, L"BUTTON", L"→", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          740, 42, 34, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGoButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_bookmark_button = CreateWindowExW(
          0, L"BUTTON", L"☆", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 42, 36, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBookmarkButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_status_bar = CreateWindowExW(
          0, L"STATIC", L"Ready", WS_CHILD | WS_VISIBLE | SS_LEFT,
          8, 0, 500, 20, window, nullptr, GetModuleHandleW(nullptr), nullptr);
      g_history_button = CreateWindowExW(
          0, L"BUTTON", L"◷", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 42, 36, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHistoryButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_downloads_button = CreateWindowExW(
          0, L"BUTTON", L"↓", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 42, 36, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDownloadsButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_extensions_button = CreateWindowExW(
          0, L"BUTTON", L"▦", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 42, 36, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExtensionsButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_vpn_toolbar_button = CreateWindowExW(
          0, L"BUTTON", L"VPN: Off", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 42, 84, 26, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVpnToolbarButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_private_tab_button = CreateWindowExW(
          0, L"BUTTON", L"◉", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 42, 36, 34, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPrivateTabButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      g_find_bar = CreateWindowExW(
          WS_EX_CLIENTEDGE, L"EDIT", L"",
          WS_CHILD | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL,
          8, 80, 500, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFindEditId)),
          GetModuleHandleW(nullptr), nullptr);
      g_find_previous = CreateWindowExW(
          0, L"BUTTON", L"Previous", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
          0, 80, 56, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFindPreviousId)),
          GetModuleHandleW(nullptr), nullptr);
      g_find_next = CreateWindowExW(
          0, L"BUTTON", L"Next", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
          0, 80, 56, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFindNextId)),
          GetModuleHandleW(nullptr), nullptr);
      g_zoom_out = CreateWindowExW(
          0, L"BUTTON", L"-", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
          0, 80, 34, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kZoomOutId)),
          GetModuleHandleW(nullptr), nullptr);
      g_zoom_reset = CreateWindowExW(
          0, L"BUTTON", L"100%", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
          0, 80, 44, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kZoomResetId)),
          GetModuleHandleW(nullptr), nullptr);
      g_zoom_in = CreateWindowExW(
          0, L"BUTTON", L"+", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
          0, 80, 30, 24, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kZoomInId)),
          GetModuleHandleW(nullptr), nullptr);
      g_close_tab_button = CreateWindowExW(
          0, L"BUTTON", L"×", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          792, 5, 32, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCloseTabButtonId)),
          GetModuleHandleW(nullptr), nullptr);
      if (!g_tab_control || !g_vertical_tabs_heading || !g_vertical_tabs_list ||
          !g_new_tab_button || !g_back_button || !g_forward_button ||
          !g_menu_button || !g_reload_button || !g_address_bar || !g_go_button ||
          !g_close_tab_button || !g_bookmark_button || !g_history_button ||
          !g_downloads_button || !g_private_tab_button || !g_extensions_button ||
          !g_vpn_toolbar_button ||
          !g_find_bar || !g_find_previous || !g_find_next || !g_zoom_out ||
          !g_zoom_reset || !g_zoom_in || !g_status_bar) return -1;
      ApplyTheme(window);
      g_toolbar_tooltip = CreateWindowExW(
          WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
          WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
          CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
          window, nullptr, GetModuleHandleW(nullptr), nullptr);
      if (g_toolbar_tooltip) {
        SetWindowPos(g_toolbar_tooltip, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        const auto add_tip = [window](HWND control, const wchar_t* text) {
          if (!control || !g_toolbar_tooltip) return;
          TOOLINFOW tip{};
          tip.cbSize = sizeof(tip);
          tip.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
          tip.hwnd = window;
          tip.uId = reinterpret_cast<UINT_PTR>(control);
          tip.lpszText = const_cast<LPWSTR>(text);
          SendMessageW(g_toolbar_tooltip, TTM_ADDTOOLW, 0,
                       reinterpret_cast<LPARAM>(&tip));
        };
        add_tip(g_menu_button, L"Menu");
        add_tip(g_back_button, L"Go back");
        add_tip(g_forward_button, L"Go forward");
        add_tip(g_reload_button, L"Reload or stop");
        add_tip(g_address_bar, L"Search or enter a web address");
        add_tip(g_go_button, L"Go to address");
        add_tip(g_bookmark_button, L"Bookmark this page");
        add_tip(g_history_button, L"Browsing history");
        add_tip(g_downloads_button, L"Downloads");
        add_tip(g_extensions_button, L"Extensions");
        add_tip(g_private_tab_button, L"Open a private tab");
        add_tip(g_vpn_toolbar_button, L"Windows VPN status");
        add_tip(g_close_tab_button, L"Close current tab");
        add_tip(g_new_tab_button, L"Open a new tab");
      }
      SetWindowSubclass(g_address_bar, AddressBarSubclassProc, 1, 0);
      SetWindowSubclass(g_find_bar, AddressBarSubclassProc, 2, 0);
      SetWindowSubclass(g_tab_control, AddressBarSubclassProc, 3, 0);
      SetWindowSubclass(g_vertical_tabs_list, AddressBarSubclassProc, 4, 0);
      // Menus are opened from the icon-led toolbar menu button.
      RefreshVpnToolbar();
      SetTimer(window, kVpnStatusTimerId, kVpnStatusIntervalMs, nullptr);
      return 0;
    }
    case WM_SIZE:
      ResizeControls(window);
      return 0;
    case WM_TIMER:
      if (wparam == kVpnStatusTimerId) {
        RefreshVpnToolbar();
        return 0;
      }
      break;
    case WM_INITMENUPOPUP: {
      HMENU menu = reinterpret_cast<HMENU>(wparam);
      if (menu == g_history_menu) PopulateEntryMenu(menu, false);
      else if (menu == g_bookmarks_menu) PopulateEntryMenu(menu, true);
      return 0;
    }
    case WM_DRAWITEM:
      if (DrawThemedTabItem(reinterpret_cast<const DRAWITEMSTRUCT*>(lparam)))
        return TRUE;
      break;
    case WM_NOTIFY: {
      const auto* header = reinterpret_cast<const NMHDR*>(lparam);
      if (header && header->hwndFrom == g_tab_control &&
          header->code == TCN_SELCHANGE && g_handler) {
        const int selected = TabCtrl_GetCurSel(g_tab_control);
        const auto tabs = g_handler->GetTabs();
        if (selected >= 0 && static_cast<size_t>(selected) < tabs.size())
          g_handler->ActivateTab(tabs[static_cast<size_t>(selected)].identifier);
        return 0;
      }
      return DefWindowProcW(window, message, wparam, lparam);
    }
    case WM_COMMAND: {
      const int command = LOWORD(wparam);
      if (command == kToggleVerticalTabsId) {
        g_vertical_tabs_enabled = !g_vertical_tabs_enabled;
        if (g_handler)
          g_handler->SetVerticalTabsLayout(g_vertical_tabs_enabled, g_vertical_tabs_width);
        ResizeControls(window);
        HWND tabs = g_vertical_tabs_enabled ? g_vertical_tabs_list : g_tab_control;
        if (tabs && IsWindowVisible(tabs)) SetFocus(tabs);
        return 0;
      }
      if (command == kVerticalTabsListId &&
          HIWORD(wparam) == LBN_SELCHANGE && g_handler) {
        const LRESULT selected = SendMessageW(g_vertical_tabs_list, LB_GETCURSEL, 0, 0);
        if (selected >= 0 && static_cast<size_t>(selected) < g_vertical_tab_ids.size())
          g_handler->ActivateTab(g_vertical_tab_ids[static_cast<size_t>(selected)]);
        return 0;
      }
      if (command == kMenuButtonId) {
        HMENU menu = CreateMainMenu();
        if (menu) {
          RECT bounds{};
          GetWindowRect(g_menu_button, &bounds);
          TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
                         bounds.left, bounds.bottom, 0, window, nullptr);
          DestroyMenu(menu);
          g_history_menu = nullptr;
          g_bookmarks_menu = nullptr;
        }
        return 0;
      }
      if (command == kExtensionsButtonId) {
        ShowExtensionsWindow(window);
        return 0;
      }
      if (command == kAdBlockMenuId) {
        ShowAdBlockWindow(window);
        return 0;
      }
      if (command == kVpnMenuId || command == kVpnToolbarButtonId) {
        ShowVpnWindow(window);
        return 0;
      }
      if (command == kPasswordManagerMenuId) {
        ShowPasswordManagerWindow(window, g_password_vault);
        return 0;
      }
      if (command == kSettingsMenuId) {
        ShowSettingsWindow(window, g_settings_store);
        return 0;
      }
      if (command == kExitMenuId) {
        SendMessageW(window, WM_CLOSE, 0, 0);
        return 0;
      }
      if (command == kFindMenuId) {
        ShowFindBar(window);
        return 0;
      }
      if (command == kAboutMenuId) {
        MessageBoxW(window,
            L"BrowserCtrl\nA native C++ browser powered by Chromium Embedded Framework.",
            L"About Northstar", MB_OK | MB_ICONINFORMATION);
        return 0;
      }
      if (!g_handler) return 0;

      if (command == kNewTabButtonId) {
        const std::wstring home_page = g_settings_store
            ? g_settings_store->Load().home_page : L"https://example.com";
        g_handler->CreateTab(home_page);
        return 0;
      }
      if (command == kPrivateTabButtonId) {
        g_handler->CreateTab(L"about:blank", true);
        return 0;
      }
      if (command == kCloseTabButtonId) {
        CloseActiveTab();
        return 0;
      }
      if (command >= kBookmarkMenuBase &&
          command < kBookmarkMenuBase + static_cast<int>(g_menu_entries.size())) {
        const size_t index = static_cast<size_t>(command - kBookmarkMenuBase);
        if (index < g_menu_entries.size()) {
          auto active = g_handler->GetActiveBrowser();
          if (active) active->GetMainFrame()->LoadURL(ToUtf8(g_menu_entries[index].url));
        }
        return 0;
      }
      if (command >= kHistoryMenuBase &&
          command < kHistoryMenuBase + static_cast<int>(g_menu_entries.size())) {
        const size_t index = static_cast<size_t>(command - kHistoryMenuBase);
        if (index < g_menu_entries.size()) {
          auto active = g_handler->GetActiveBrowser();
          if (active) active->GetMainFrame()->LoadURL(ToUtf8(g_menu_entries[index].url));
        }
        return 0;
      }
      if (command == kBookmarkButtonId) {
        auto active = g_handler->GetActiveBrowser();
        if (active && g_store) {
          std::wstring title;
          for (const auto& tab : g_handler->GetTabs())
            if (tab.identifier == active->GetIdentifier()) title = tab.title;
          g_store->AddBookmark(active->GetMainFrame()->GetURL().ToWString(), title);
          ShowEntryMenu(window, true);
        }
        return 0;
      }
      if (command == kHistoryButtonId) {
        ShowEntryMenu(window, false);
        return 0;
      }
      if (command == kDownloadsButtonId) {
        ShowDownloadsWindow(window);
        return 0;
      }
      if (command == kFindEditId && HIWORD(wparam) == EN_CHANGE) {
        FindInPage(true, false);
        return 0;
      }
      if (command == kFindPreviousId) {
        FindInPage(false, true);
        return 0;
      }
      if (command == kFindNextId) {
        FindInPage(true, true);
        return 0;
      }
      if (command == kZoomOutId) { ChangeZoom(-0.5); return 0; }
      if (command == kZoomResetId) { ResetZoom(); return 0; }
      if (command == kZoomInId) { ChangeZoom(0.5); return 0; }
      if (command == kGoButtonId) {
        NavigateToAddress();
        return 0;
      }
      auto browser = g_handler->GetActiveBrowser();
      if (!browser) return 0;
      if (command == kBackButtonId && browser->CanGoBack()) browser->GoBack();
      else if (command == kForwardButtonId && browser->CanGoForward()) browser->GoForward();
      else if (command == kReloadButtonId) {
        if (browser->IsLoading()) browser->GetHost()->StopLoad();
        else browser->Reload();
      }
      return 0;
    }
    case kAddressChangedMessage: {
      std::unique_ptr<std::wstring> address(reinterpret_cast<std::wstring*>(lparam));
      if (address && g_handler) {
        const int source_id = static_cast<int>(wparam);
        auto active = g_handler->GetActiveBrowser();
        if (active && active->GetIdentifier() == source_id && g_address_bar)
          SetWindowTextW(g_address_bar, address->c_str());
        if (g_store && !g_handler->IsPrivateTab(source_id)) {
          std::wstring title;
          for (const auto& tab : g_handler->GetTabs())
            if (tab.identifier == source_id) title = tab.title;
          g_store->AddHistory(*address, title);
        }
      }
      return 0;
    }
    case kTitleChangedMessage: {
      std::unique_ptr<std::wstring> title(reinterpret_cast<std::wstring*>(lparam));
      if (title && g_handler) {
        const int source_id = static_cast<int>(wparam);
        auto active = g_handler->GetActiveBrowser();
        std::wstring tab_url;
        for (const auto& tab : g_handler->GetTabs()) {
          if (tab.identifier == source_id) {
            tab_url = tab.url;
            break;
          }
        }
        if (g_store && !g_handler->IsPrivateTab(source_id) && !tab_url.empty())
          g_store->AddHistory(tab_url, *title);
        if (active && active->GetIdentifier() == source_id) {
          const std::wstring caption =
              title->empty() ? L"Northstar" : *title + L" - Northstar";
          SetWindowTextW(window, caption.c_str());
        }
      }
      return 0;
    }
    case kBrowserCreatedMessage:
    case kTabsChangedMessage:
      if (!g_session_saved && g_handler && !g_handler->IsClosing()) SaveCurrentSession();
      ResizeControls(window);
      return 0;
    case kActiveTabChangedMessage: {
      if (g_handler) {
        auto browser = g_handler->GetActiveBrowser();
        if (browser) {
          const std::wstring url = browser->GetMainFrame()->GetURL().ToWString();
          SetWindowTextW(g_address_bar, url.c_str());
          EnableWindow(g_back_button, browser->CanGoBack());
          EnableWindow(g_forward_button, browser->CanGoForward());
          SetWindowTextW(g_reload_button, browser->IsLoading() ? L"Stop" : L"Reload");
          const auto tabs = g_handler->GetTabs();
          for (const auto& tab : tabs) {
            if (tab.identifier == browser->GetIdentifier()) {
              const std::wstring caption =
                  tab.title.empty() ? L"Northstar" : tab.title + L" - Northstar";
              SetWindowTextW(window, caption.c_str());
              break;
            }
          }
        }
        EnableWindow(g_back_button, browser && browser->CanGoBack());
        EnableWindow(g_forward_button, browser && browser->CanGoForward());
        SetWindowTextW(g_reload_button,
            browser && browser->IsLoading() ? L"Stop" : L"Reload");
      } else {
        EnableWindow(g_back_button, FALSE);
        EnableWindow(g_forward_button, FALSE);
        SetWindowTextW(g_reload_button, L"Reload");
      }
      RefreshTabButtons(window);
      return 0;
    }
    case kNavigationStateMessage: {
      if (!g_handler) return 0;
      const auto active = g_handler->GetActiveBrowser();
      if (!active || active->GetIdentifier() != static_cast<int>(lparam))
        return 0;
      const WPARAM state = wparam;
      EnableWindow(g_back_button, (state & 2u) != 0);
      EnableWindow(g_forward_button, (state & 4u) != 0);
      SetWindowTextW(g_reload_button, (state & 1u) ? L"Stop" : L"Reload");
      RefreshTabButtons(window);
      return 0;
    }
    case kBrowserShortcutMessage: {
      if (!g_handler) return 0;
      const int action = static_cast<int>(wparam);
      if (action == 1) {
        SetFocus(g_address_bar);
        SendMessageW(g_address_bar, EM_SETSEL, 0, -1);
      } else if (action == 19) {
        ShowFindBar(window);
      } else if (action == 25) {
        g_vertical_tabs_enabled = !g_vertical_tabs_enabled;
        if (g_handler)
          g_handler->SetVerticalTabsLayout(g_vertical_tabs_enabled, g_vertical_tabs_width);
        ResizeControls(window);
        HWND tabs = g_vertical_tabs_enabled ? g_vertical_tabs_list : g_tab_control;
        if (tabs && IsWindowVisible(tabs)) SetFocus(tabs);
      } else if (action == 26) {
        CycleKeyboardFocus();
      } else if (action == 27) {
        HideFindBar(window);
      } else if (action == 20) {
        ChangeZoom(0.5);
      } else if (action == 21) {
        ChangeZoom(-0.5);
      } else if (action == 22) {
        ResetZoom();
      } else if (action == 23) {
        ShowDownloadsWindow(window);
      } else if (action == 24) {
        g_handler->CreateTab(L"about:blank", true);
      } else if (action == 2) {
        g_handler->CreateTab(L"about:blank");
      } else if (action == 3) {
        CloseActiveTab();
      } else if (action == 4 || action == 9) {
        auto active = g_handler->GetActiveBrowser();
        if (active) active->Reload();
      } else if (action == 7 || action == 8) {
        auto active = g_handler->GetActiveBrowser();
        if (active) {
          if (action == 7 && active->CanGoBack()) active->GoBack();
          if (action == 8 && active->CanGoForward()) active->GoForward();
        }
      } else if (action == 5 || action == 6 || (action >= 10 && action <= 18)) {
        const auto tabs = g_handler->GetTabs();
        if (!tabs.empty()) {
          auto active = g_handler->GetActiveBrowser();
          size_t index = 0;
          if (active) {
            for (size_t i = 0; i < tabs.size(); ++i)
              if (tabs[i].identifier == active->GetIdentifier()) index = i;
          }
          if (action == 5) index = (index + 1) % tabs.size();
          else if (action == 6) index = (index + tabs.size() - 1) % tabs.size();
          else index = std::min(static_cast<size_t>(action - 10), tabs.size() - 1);
          g_handler->ActivateTab(tabs[index].identifier);
        }
      }
      return 0;
    }
    case kOpenPopupInTabMessage: {
      std::unique_ptr<BrowserPopupRequest> request(
          reinterpret_cast<BrowserPopupRequest*>(lparam));
      if (request && g_handler) {
        g_handler->CreateTab(request->url, request->request_context,
                             request->is_private);
      }
      return 0;
    }
    case kDownloadsChangedMessage:
      if (g_handler && g_store) {
        for (const auto& item : g_handler->GetDownloads()) {
          if (!item.is_private && item.is_complete && !item.full_path.empty()) {
            g_store->AddDownload({item.file_name, item.full_path, item.url});
          }
        }
      }
      RefreshDownloadsWindow();
      return 0;
    case kAllTabsClosedMessage:
      DestroyWindow(window);
      return 0;
    case WM_CLOSE:
      if (g_handler) {
        if (g_handler->HasOpenTabs()) {
          if (!g_handler->IsClosing()) {
            SaveCurrentSession();
            g_session_saved = true;
            g_handler->CloseAllTabs();
          }
          return 0;
        }
      }
      break;
    case WM_DESTROY:
      KillTimer(window, kVpnStatusTimerId);
      if (g_toolbar_tooltip) DestroyWindow(g_toolbar_tooltip);
      g_toolbar_tooltip = nullptr;
      g_menu_button = nullptr;
      g_vertical_tabs_list = nullptr;
      g_vertical_tabs_heading = nullptr;
      g_tab_control = nullptr;
      g_vpn_toolbar_button = nullptr;
      g_history_menu = nullptr;
      g_bookmarks_menu = nullptr;
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}
}  // namespace

HWND CreateMainWindow(HINSTANCE instance) {
  INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES | ICC_TAB_CLASSES | ICC_BAR_CLASSES};
  InitCommonControlsEx(&controls);

  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = WindowProc;
  window_class.hInstance = instance;
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = kWindowClass;
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return nullptr;

  return CreateWindowExW(
      0, kWindowClass, L"Northstar", WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, CW_USEDEFAULT, 1280, 840,
      nullptr, nullptr, instance, nullptr);
}

void SetBrowserHandler(BrowserCtrlHandler* handler) {
  g_handler = handler;
}

void SetBrowserStore(BrowserStore* store) {
  g_store = store;
}

void SetPasswordVault(BrowserCtrl::Passwords::PasswordVault* vault) {
  g_password_vault = vault;
}

void SetSettingsStore(BrowserCtrl::Settings::BrowserSettingsStore* store) {
  g_settings_store = store;
}

void SetExtensionManager(BrowserCtrl::Extensions::ExtensionManager* manager) {
  g_extension_manager = manager;
}
}  // namespace BrowserCtrl::GUI
