#include "password_manager_window.h"
#include "ui_theme.h"

#include "passwords/password_vault.h"
#include "passwords/password_generator.h"

#include <commctrl.h>
#include <windows.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace BrowserCtrl::GUI {
namespace {

constexpr wchar_t kWindowClass[] = L"NorthstarPasswordManagerWindow";
constexpr int kVaultListId = 7101;
constexpr int kTitleId = 7102;
constexpr int kWebsiteId = 7103;
constexpr int kUsernameId = 7104;
constexpr int kPasswordId = 7105;
constexpr int kNotesId = 7106;
constexpr int kSaveId = 7107;
constexpr int kNewId = 7108;
constexpr int kDeleteId = 7109;
constexpr int kCopyId = 7110;
constexpr int kRevealId = 7111;
constexpr int kGenerateId = 7112;
constexpr int kVaultListPanelId = 7113;
constexpr int kVaultEditorPanelId = 7114;

HWND g_window = nullptr;
HWND g_list = nullptr;
HWND g_title = nullptr;
HWND g_website = nullptr;
HWND g_username = nullptr;
HWND g_password = nullptr;
HWND g_notes = nullptr;
HWND g_status = nullptr;
BrowserCtrl::Passwords::PasswordVault* g_vault = nullptr;
std::vector<std::wstring> g_visible_ids;
std::wstring g_editing_id;
bool g_revealed = false;

std::wstring ReadText(HWND control) {
  const int length = GetWindowTextLengthW(control);
  std::wstring value(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(control, value.data(), length + 1);
  value.resize(static_cast<size_t>(length));
  return value;
}

void WipeEntry(BrowserCtrl::Passwords::PasswordEntry& entry) {
  if (!entry.password.empty())
    SecureZeroMemory(entry.password.data(), entry.password.size() * sizeof(wchar_t));
  if (!entry.notes.empty())
    SecureZeroMemory(entry.notes.data(), entry.notes.size() * sizeof(wchar_t));
  if (!entry.username.empty())
    SecureZeroMemory(entry.username.data(), entry.username.size() * sizeof(wchar_t));
}

void SetStatus(const std::wstring& value) {
  if (g_status) SetWindowTextW(g_status, value.c_str());
}

void MaskPassword() {
  g_revealed = false;
  if (g_password) {
    SendMessageW(g_password, EM_SETPASSWORDCHAR,
                 static_cast<WPARAM>(L'*'), 0);
    InvalidateRect(g_password, nullptr, TRUE);
  }
  if (g_window) {
    HWND reveal = GetDlgItem(g_window, kRevealId);
    if (reveal) SetWindowTextW(reveal, L"Show password");
  }
}

void ClearEditor() {
  MaskPassword();
  g_editing_id.clear();
  SetWindowTextW(g_title, L"");
  SetWindowTextW(g_website, L"");
  SetWindowTextW(g_username, L"");
  SetWindowTextW(g_password, L"");
  SetWindowTextW(g_notes, L"");
  SetStatus(L"New password entry");
}

void RefreshList() {
  if (!g_list || !g_vault || !g_vault->IsLoaded()) return;
  ListView_DeleteAllItems(g_list);
  g_visible_ids.clear();
  int row = 0;
  for (const auto& entry : g_vault->GetEntries()) {
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.pszText = const_cast<wchar_t*>(
        entry.title.empty() ? L"(Untitled)" : entry.title.c_str());
    const int inserted = ListView_InsertItem(g_list, &item);
    if (inserted < 0) continue;
    ListView_SetItemText(g_list, inserted, 1,
        const_cast<wchar_t*>(entry.website.c_str()));
    ListView_SetItemText(g_list, inserted, 2,
        const_cast<wchar_t*>(entry.username.c_str()));
    g_visible_ids.push_back(entry.id);
    ++row;
  }
}

bool GetSelectedEntry(BrowserCtrl::Passwords::PasswordEntry& entry) {
  if (!g_list || !g_vault) return false;
  const int selected = ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
  if (selected < 0 || static_cast<size_t>(selected) >= g_visible_ids.size())
    return false;
  const auto& entries = g_vault->GetEntries();
  const std::wstring& id = g_visible_ids[static_cast<size_t>(selected)];
  const auto match = std::find_if(entries.begin(), entries.end(),
      [&id](const BrowserCtrl::Passwords::PasswordEntry& candidate) {
        return candidate.id == id;
      });
  if (match == entries.end()) return false;
  entry = *match;
  return true;
}

void LoadEntryIntoEditor(const BrowserCtrl::Passwords::PasswordEntry& entry) {
  MaskPassword();
  g_editing_id = entry.id;
  SetWindowTextW(g_title, entry.title.c_str());
  SetWindowTextW(g_website, entry.website.c_str());
  SetWindowTextW(g_username, entry.username.c_str());
  SetWindowTextW(g_password, entry.password.c_str());
  SetWindowTextW(g_notes, entry.notes.c_str());
  SetStatus(L"Editing selected entry");
}

bool CopyPasswordToClipboard(HWND owner,
                             const std::wstring& password) {
  if (password.empty() || !OpenClipboard(owner)) return false;
  const size_t bytes = (password.size() + 1) * sizeof(wchar_t);
  HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
  if (!memory) {
    CloseClipboard();
    return false;
  }
  void* destination = GlobalLock(memory);
  if (!destination) {
    GlobalFree(memory);
    CloseClipboard();
    return false;
  }
  std::memcpy(destination, password.c_str(), bytes);
  GlobalUnlock(memory);
  EmptyClipboard();
  const bool copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
  if (!copied) GlobalFree(memory);
  CloseClipboard();
  return copied;
}

void SaveEditor(HWND owner) {
  if (!g_vault || !g_vault->IsLoaded()) return;
  BrowserCtrl::Passwords::PasswordEntry entry;
  entry.id = g_editing_id;
  entry.title = ReadText(g_title);
  entry.website = ReadText(g_website);
  entry.username = ReadText(g_username);
  entry.password = ReadText(g_password);
  entry.notes = ReadText(g_notes);
  if (entry.title.empty()) {
    WipeEntry(entry);
    MessageBoxW(owner, L"Enter a name for this password entry.",
                L"Northstar Password Manager", MB_OK | MB_ICONINFORMATION);
    SetFocus(g_title);
    return;
  }

  const bool is_new = entry.id.empty();
  const bool changed = is_new ? g_vault->Add(entry) : g_vault->Update(entry);
  if (is_new && changed && !g_vault->GetEntries().empty())
    entry.id = g_vault->GetEntries().back().id;
  if (!changed) {
    WipeEntry(entry);
    MessageBoxW(owner, L"The password entry could not be updated.",
                L"Northstar Password Manager", MB_OK | MB_ICONWARNING);
    return;
  }
  std::wstring error;
  if (!g_vault->Save(&error)) {
    g_vault->Load();
    RefreshList();
    WipeEntry(entry);
    MessageBoxW(owner, error.c_str(), L"Password vault save failed",
                MB_OK | MB_ICONWARNING);
    return;
  }
  g_editing_id = entry.id;
  WipeEntry(entry);
  RefreshList();
  SetStatus(L"Encrypted vault saved");
}

void CreateLabel(HWND parent, const wchar_t* text, int x, int y, int width) {
  CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
      x, y, width, 20, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
}

HWND CreateEdit(HWND parent, int id, DWORD extra_style,
                int x, int y, int width, int height) {
  return CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_LEFT | extra_style,
      x, y, width, height, parent,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
      GetModuleHandleW(nullptr), nullptr);
}

LRESULT CALLBACK PasswordWindowProc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_GETMINMAXINFO: {
      auto* limits = reinterpret_cast<MINMAXINFO*>(lparam);
      if (limits) {
        limits->ptMinTrackSize.x = 760;
        limits->ptMinTrackSize.y = 520;
      }
      return 0;
    }
    case WM_CREATE: {
      CreateWindowExW(0, L"STATIC", L"",
          WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
          8, 8, 438, 430, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVaultListPanelId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"STATIC", L"",
          WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
          452, 8, 420, 484, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVaultEditorPanelId)),
          GetModuleHandleW(nullptr), nullptr);
      g_list = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, nullptr,
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
              LVS_SHOWSELALWAYS,
          12, 12, 430, 430, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kVaultListId)),
          GetModuleHandleW(nullptr), nullptr);
      if (g_list) {
        ListView_SetExtendedListViewStyle(g_list,
            LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = const_cast<wchar_t*>(L"Name");
        column.cx = 140;
        ListView_InsertColumn(g_list, 0, &column);
        column.pszText = const_cast<wchar_t*>(L"Website");
        column.cx = 150;
        ListView_InsertColumn(g_list, 1, &column);
        column.pszText = const_cast<wchar_t*>(L"Username");
        column.cx = 130;
        ListView_InsertColumn(g_list, 2, &column);
      }

      const int x = 462;
      const int field_width = 390;
      CreateLabel(window, L"Entry name", x, 14, field_width);
      g_title = CreateEdit(window, kTitleId, 0, x, 36, field_width, 28);
      CreateLabel(window, L"Website or sign-in URL", x, 76, field_width);
      g_website = CreateEdit(window, kWebsiteId, 0, x, 98, field_width, 28);
      CreateLabel(window, L"Username", x, 138, field_width);
      g_username = CreateEdit(window, kUsernameId, 0, x, 160, field_width, 28);
      CreateLabel(window, L"Password", x, 200, field_width);
      g_password = CreateEdit(window, kPasswordId, ES_PASSWORD, x, 222,
                              field_width, 28);
      CreateLabel(window, L"Notes", x, 262, field_width);
      g_notes = CreateEdit(window, kNotesId, ES_MULTILINE | ES_AUTOVSCROLL |
                           ES_WANTRETURN | WS_VSCROLL, x, 284,
                           field_width, 104);

      CreateWindowExW(0, L"BUTTON", L"Save entry", WS_CHILD | WS_VISIBLE |
          WS_TABSTOP | BS_DEFPUSHBUTTON, x, 404, 96, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaveId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"New", WS_CHILD | WS_VISIBLE |
          WS_TABSTOP | BS_PUSHBUTTON, x + 104, 404, 72, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNewId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE |
          WS_TABSTOP | BS_PUSHBUTTON, x + 184, 404, 72, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDeleteId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Copy password", WS_CHILD | WS_VISIBLE |
          WS_TABSTOP | BS_PUSHBUTTON, x + 264, 404, 126, 30, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCopyId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Show password", WS_CHILD | WS_VISIBLE |
          WS_TABSTOP | BS_PUSHBUTTON, x, 442, 116, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRevealId)),
          GetModuleHandleW(nullptr), nullptr);
      CreateWindowExW(0, L"BUTTON", L"Generate", WS_CHILD | WS_VISIBLE |
          WS_TABSTOP | BS_PUSHBUTTON, x + 124, 442, 96, 28, window,
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGenerateId)),
          GetModuleHandleW(nullptr), nullptr);
      g_status = CreateWindowExW(0, L"STATIC",
          L"Encrypted for this Windows account. No separate master password or sync.",
          WS_CHILD | WS_VISIBLE | SS_LEFT, x + 230, 442, 380, 30, window,
          nullptr, GetModuleHandleW(nullptr), nullptr);

      if (!g_list || !g_title || !g_website || !g_username || !g_password ||
          !g_notes || !g_status) return -1;
      ApplyTheme(window);
      RefreshList();
      return 0;
    }
    case WM_DRAWITEM:
      if (DrawThemedPanel(reinterpret_cast<const DRAWITEMSTRUCT*>(lparam)))
        return TRUE;
      break;
    case WM_SIZE: {
      const int width = LOWORD(lparam);
      const int height = HIWORD(lparam);
      const int left_width = std::max(260, width / 2 - 24);
      HWND list_panel = GetDlgItem(window, kVaultListPanelId);
      if (list_panel) MoveWindow(list_panel, 8, 8, left_width + 8,
                                 std::max(180, height - 16), TRUE);
      HWND editor_panel = GetDlgItem(window, kVaultEditorPanelId);
      if (editor_panel) MoveWindow(editor_panel, left_width + 22, 8,
                                   std::max(220, width - left_width - 30),
                                   std::max(220, height - 16), TRUE);
      if (g_list) MoveWindow(g_list, 12, 12, left_width,
                             std::max(180, height - 24), TRUE);
      const int x = left_width + 30;
      const int field_width = std::max(220, width - x - 16);
      const struct ControlPosition { int id; int y; int height; } fields[] = {
          {kTitleId, 36, 28}, {kWebsiteId, 98, 28},
          {kUsernameId, 160, 28}, {kPasswordId, 222, 28},
          {kNotesId, 284, std::max(72, height - 370)}};
      for (const auto& field : fields) {
        HWND control = GetDlgItem(window, field.id);
        if (control) MoveWindow(control, x, field.y, field_width,
                                field.height, TRUE);
      }
      const struct ButtonPosition { int id; int offset; int width; } buttons[] = {
          {kSaveId, 0, 96}, {kNewId, 104, 72}, {kDeleteId, 184, 72},
          {kCopyId, 264, 126}, {kRevealId, 0, 116}};
      for (const auto& button : buttons) {
        HWND control = GetDlgItem(window, button.id);
        if (control) MoveWindow(control, x + button.offset,
            button.id == kRevealId ? height - 44 : height - 82,
            button.width, 30, TRUE);
      }
      HWND generate = GetDlgItem(window, kGenerateId);
      if (generate) MoveWindow(generate, x + 124, height - 44, 96, 28, TRUE);
      if (g_status) MoveWindow(g_status, x + 230, height - 42,
                               std::max(140, field_width - 230), 28, TRUE);
      return 0;
    }
    case WM_NOTIFY: {
      const auto* header = reinterpret_cast<const NMHDR*>(lparam);
      if (header && header->hwndFrom == g_list &&
          header->code == LVN_ITEMCHANGED) {
        BrowserCtrl::Passwords::PasswordEntry entry;
        if (GetSelectedEntry(entry)) LoadEntryIntoEditor(entry);
        WipeEntry(entry);
        return 0;
      }
      return 0;
    }
    case WM_COMMAND: {
      const int command = LOWORD(wparam);
      if (command == kSaveId) {
        SaveEditor(window);
        return 0;
      }
      if (command == kNewId) {
        ClearEditor();
        return 0;
      }
      if (command == kDeleteId) {
        BrowserCtrl::Passwords::PasswordEntry entry;
        if (GetSelectedEntry(entry)) {
          const int answer = MessageBoxW(window,
              L"Delete this saved password entry?",
              L"Delete password entry", MB_YESNO | MB_ICONQUESTION);
          if (answer == IDYES && g_vault->Remove(entry.id)) {
            std::wstring error;
            if (!g_vault->Save(&error)) {
              g_vault->Load();
              MessageBoxW(window, error.c_str(), L"Password vault save failed",
                          MB_OK | MB_ICONWARNING);
            }
            RefreshList();
            ClearEditor();
          }
        }
        WipeEntry(entry);
        return 0;
      }
      if (command == kCopyId) {
        BrowserCtrl::Passwords::PasswordEntry entry;
        const bool selected = GetSelectedEntry(entry);
        const bool copied = selected && CopyPasswordToClipboard(window, entry.password);
        WipeEntry(entry);
        if (copied) SetStatus(L"Password copied to the clipboard");
        else SetStatus(L"Select an entry with a password first");
        return 0;
      }
      if (command == kGenerateId) {
        std::wstring generated;
        if (BrowserCtrl::Passwords::GeneratePassword(24, generated)) {
          SetWindowTextW(g_password, generated.c_str());
          if (!generated.empty())
            SecureZeroMemory(generated.data(), generated.size() * sizeof(wchar_t));
          g_revealed = false;
          SendMessageW(g_password, EM_SETPASSWORDCHAR, static_cast<WPARAM>(L'*'), 0);
          InvalidateRect(g_password, nullptr, TRUE);
          SetWindowTextW(GetDlgItem(window, kRevealId), L"Show password");
          SetStatus(L"Generated a random 24-character password");
        } else {
          SetStatus(L"Windows could not generate a password");
        }
        return 0;
      }
      if (command == kRevealId) {
        g_revealed = !g_revealed;
        SendMessageW(g_password, EM_SETPASSWORDCHAR,
                     g_revealed ? 0 : L'*', 0);
        InvalidateRect(g_password, nullptr, TRUE);
        SetWindowTextW(GetDlgItem(window, kRevealId),
                       g_revealed ? L"Hide password" : L"Show password");
        return 0;
      }
      return 0;
    }
    case WM_CLOSE:
      if (g_title) SetWindowTextW(g_title, L"");
      if (g_website) SetWindowTextW(g_website, L"");
      if (g_username) SetWindowTextW(g_username, L"");
      if (g_password) SetWindowTextW(g_password, L"");
      if (g_notes) SetWindowTextW(g_notes, L"");
      if (g_vault) g_vault->Lock();
      DestroyWindow(window);
      return 0;
    case WM_DESTROY:
      if (g_vault) g_vault->Lock();
      g_window = nullptr;
      g_list = nullptr;
      g_title = nullptr;
      g_website = nullptr;
      g_username = nullptr;
      g_password = nullptr;
      g_notes = nullptr;
      g_status = nullptr;
      g_vault = nullptr;
      g_visible_ids.clear();
      g_editing_id.clear();
      g_revealed = false;
      return 0;
  }
  return DefWindowProcW(window, message, wparam, lparam);
}

}  // namespace

void ShowPasswordManagerWindow(
    HWND owner, BrowserCtrl::Passwords::PasswordVault* vault) {
  if (!vault) return;
  if (g_window && IsWindow(g_window)) {
    ShowWindow(g_window, SW_SHOW);
    SetForegroundWindow(g_window);
    return;
  }
  std::wstring error;
  if (!vault->Load(&error)) {
    MessageBoxW(owner, error.c_str(), L"Northstar Password Manager",
                MB_OK | MB_ICONWARNING);
    return;
  }
  g_vault = vault;

  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = PasswordWindowProc;
  window_class.hInstance = GetModuleHandleW(nullptr);
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  window_class.lpszClassName = kWindowClass;
  if (!RegisterClassExW(&window_class) &&
      GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    vault->Lock();
    g_vault = nullptr;
    return;
  }
  g_window = CreateWindowExW(WS_EX_TOOLWINDOW, kWindowClass,
      L"Northstar — Password Manager",
      WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 560,
      owner, nullptr, window_class.hInstance, nullptr);
  if (!g_window) {
    vault->Lock();
    g_vault = nullptr;
    return;
  }
  ShowWindow(g_window, SW_SHOW);
  UpdateWindow(g_window);
}

}  // namespace BrowserCtrl::GUI
