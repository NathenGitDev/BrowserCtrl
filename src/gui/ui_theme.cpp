#include "ui_theme.h"

#include <commctrl.h>
#include <dwmapi.h>
#include <iterator>
#include <uxtheme.h>

namespace BrowserCtrl::GUI {
namespace {

constexpr COLORREF kWindow = RGB(17, 19, 24);
constexpr COLORREF kSurface = RGB(25, 29, 37);
constexpr COLORREF kSurfaceRaised = RGB(34, 39, 49);
constexpr COLORREF kSurfaceHover = RGB(43, 50, 63);
constexpr COLORREF kBorder = RGB(49, 57, 71);
constexpr COLORREF kText = RGB(232, 236, 244);
constexpr COLORREF kMuted = RGB(153, 164, 181);
constexpr COLORREF kAccent = RGB(105, 139, 255);
constexpr COLORREF kAccentHover = RGB(125, 155, 255);

constexpr UINT_PTR kParentThemeSubclass = 0x4E5301;
constexpr UINT_PTR kButtonThemeSubclass = 0x4E5302;

HBRUSH g_window_brush = CreateSolidBrush(kWindow);
HBRUSH g_surface_brush = CreateSolidBrush(kSurface);
HFONT g_ui_font = nullptr;

HFONT GetUiFont() {
  if (!g_ui_font) {
    g_ui_font = CreateFontW(
        -17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
  }
  return g_ui_font ? g_ui_font : reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
}

void SetDarkWindowAttributes(HWND window) {
  constexpr DWORD kImmersiveDarkModeAttribute = 20;
  constexpr DWORD kWindowCornerPreferenceAttribute = 33;
  constexpr int kRoundCorners = 2;
  const BOOL dark = TRUE;
  const int corners = kRoundCorners;
  DwmSetWindowAttribute(window, kImmersiveDarkModeAttribute,
                        &dark, sizeof(dark));
  DwmSetWindowAttribute(window, kWindowCornerPreferenceAttribute,
                        &corners, sizeof(corners));
}

LRESULT CALLBACK ButtonThemeProc(HWND window, UINT message,
                                 WPARAM wparam, LPARAM lparam,
                                 UINT_PTR subclass_id, DWORD_PTR) {
  switch (message) {
    case WM_MOUSEMOVE: {
      TRACKMOUSEEVENT tracking{sizeof(tracking), TME_LEAVE, window, 0};
      TrackMouseEvent(&tracking);
      InvalidateRect(window, nullptr, FALSE);
      break;
    }
    case WM_MOUSELEAVE:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
    case BM_SETSTATE:
      InvalidateRect(window, nullptr, FALSE);
      break;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT: {
      PAINTSTRUCT paint{};
      HDC dc = BeginPaint(window, &paint);
      RECT bounds{};
      GetClientRect(window, &bounds);

      const bool enabled = IsWindowEnabled(window) != FALSE;
      POINT cursor{};
      GetCursorPos(&cursor);
      const bool hovered = WindowFromPoint(cursor) == window;
      const bool pressed = (SendMessageW(window, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0;
      const bool is_default =
          (GetWindowLongPtrW(window, GWL_STYLE) & BS_DEFPUSHBUTTON) == BS_DEFPUSHBUTTON;

      COLORREF fill = is_default ? kAccent : kSurfaceRaised;
      if (!enabled) fill = kSurface;
      else if (pressed) fill = is_default ? RGB(82, 115, 224) : kSurface;
      else if (hovered) fill = is_default ? kAccentHover : kSurfaceHover;

      HBRUSH brush = CreateSolidBrush(fill);
      HPEN pen = CreatePen(PS_SOLID, 1, is_default ? fill : kBorder);
      HGDIOBJ old_brush = SelectObject(dc, brush);
      HGDIOBJ old_pen = SelectObject(dc, pen);
      RoundRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom, 10, 10);
      SelectObject(dc, old_brush);
      SelectObject(dc, old_pen);
      DeleteObject(brush);
      DeleteObject(pen);

      wchar_t label[256]{};
      GetWindowTextW(window, label, static_cast<int>(std::size(label)));
      SetBkMode(dc, TRANSPARENT);
      SetTextColor(dc, enabled ? kText : kMuted);
      HFONT font = GetUiFont();
      HGDIOBJ old_font = SelectObject(dc, font);
      RECT text_bounds = bounds;
      InflateRect(&text_bounds, -8, 0);
      DrawTextW(dc, label, -1, &text_bounds,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
      SelectObject(dc, old_font);

      if (GetFocus() == window) {
        RECT focus = bounds;
        InflateRect(&focus, -5, -5);
        DrawFocusRect(dc, &focus);
      }
      EndPaint(window, &paint);
      return 0;
    }
    case WM_NCDESTROY:
      RemoveWindowSubclass(window, ButtonThemeProc, subclass_id);
      break;
  }
  return DefSubclassProc(window, message, wparam, lparam);
}

LRESULT CALLBACK ParentThemeProc(HWND window, UINT message,
                                 WPARAM wparam, LPARAM lparam,
                                 UINT_PTR subclass_id, DWORD_PTR) {
  switch (message) {
    case WM_ERASEBKGND: {
      RECT bounds{};
      GetClientRect(window, &bounds);
      FillRect(reinterpret_cast<HDC>(wparam), &bounds, g_window_brush);
      return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN: {
      HDC dc = reinterpret_cast<HDC>(wparam);
      SetTextColor(dc, kText);
      SetBkColor(dc, kWindow);
      SetBkMode(dc, TRANSPARENT);
      return reinterpret_cast<LRESULT>(g_window_brush);
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
      HDC dc = reinterpret_cast<HDC>(wparam);
      SetTextColor(dc, kText);
      SetBkColor(dc, kSurface);
      return reinterpret_cast<LRESULT>(g_surface_brush);
    }
    case WM_NCDESTROY:
      RemoveWindowSubclass(window, ParentThemeProc, subclass_id);
      break;
  }
  return DefSubclassProc(window, message, wparam, lparam);
}

BOOL CALLBACK ThemeChild(HWND child, LPARAM) {
  SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(GetUiFont()), TRUE);

  wchar_t class_name[64]{};
  GetClassNameW(child, class_name, static_cast<int>(std::size(class_name)));
  if (lstrcmpiW(class_name, WC_LISTVIEWW) == 0) {
    SetWindowTheme(child, L"DarkMode_Explorer", nullptr);
    ListView_SetBkColor(child, kSurface);
    ListView_SetTextBkColor(child, kSurface);
    ListView_SetTextColor(child, kText);
    ListView_SetExtendedListViewStyle(child,
        ListView_GetExtendedListViewStyle(child) | LVS_EX_DOUBLEBUFFER);
  } else if (lstrcmpiW(class_name, WC_TABCONTROLW) == 0) {
    SetWindowTheme(child, L"DarkMode_Explorer", nullptr);
  } else if (lstrcmpiW(class_name, L"Edit") == 0 ||
             lstrcmpiW(class_name, L"ListBox") == 0) {
    SetWindowTheme(child, L"DarkMode_Explorer", nullptr);
  } else if (lstrcmpiW(class_name, L"Button") == 0) {
    const LONG_PTR style = GetWindowLongPtrW(child, GWL_STYLE);
    const LONG_PTR type = style & BS_TYPEMASK;
    if (type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON) {
      SetWindowSubclass(child, ButtonThemeProc, kButtonThemeSubclass, 0);
    } else {
      SetWindowTheme(child, L"DarkMode_Explorer", nullptr);
    }
  }
  return TRUE;
}

}  // namespace


bool DrawThemedTabItem(const DRAWITEMSTRUCT* item) {
  if (!item || item->CtlType != ODT_TAB || !item->hwndItem) return false;

  const int selected = TabCtrl_GetCurSel(item->hwndItem);
  const bool active = static_cast<int>(item->itemID) == selected;
  const COLORREF fill = active ? kSurfaceRaised : kWindow;
  HBRUSH background = CreateSolidBrush(fill);
  FillRect(item->hDC, &item->rcItem, background);
  DeleteObject(background);

  RECT bounds = item->rcItem;
  if (active) {
    RECT marker = bounds;
    marker.top = marker.bottom - 3;
    HBRUSH accent = CreateSolidBrush(kAccent);
    FillRect(item->hDC, &marker, accent);
    DeleteObject(accent);
  }

  wchar_t label[256]{};
  TCITEMW tab{};
  tab.mask = TCIF_TEXT;
  tab.pszText = label;
  tab.cchTextMax = static_cast<int>(std::size(label));
  if (TabCtrl_GetItem(item->hwndItem, static_cast<int>(item->itemID), &tab)) {
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, active ? kText : kMuted);
    HGDIOBJ old_font = SelectObject(item->hDC, GetUiFont());
    RECT text = bounds;
    text.left += 14;
    text.right -= 10;
    text.bottom -= active ? 2 : 0;
    DrawTextW(item->hDC, label, -1, &text,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(item->hDC, old_font);
  }
  return true;
}


bool DrawThemedPanel(const DRAWITEMSTRUCT* item) {
  if (!item || item->CtlType != ODT_STATIC) return false;

  HBRUSH background = CreateSolidBrush(kSurface);
  HPEN border = CreatePen(PS_SOLID, 1, kBorder);
  HGDIOBJ old_brush = SelectObject(item->hDC, background);
  HGDIOBJ old_pen = SelectObject(item->hDC, border);
  RoundRect(item->hDC, item->rcItem.left, item->rcItem.top,
            item->rcItem.right, item->rcItem.bottom, 14, 14);
  SelectObject(item->hDC, old_brush);
  SelectObject(item->hDC, old_pen);
  DeleteObject(background);
  DeleteObject(border);
  return true;
}

void ApplyTheme(HWND window) {
  if (!window || !IsWindow(window)) return;
  SetDarkWindowAttributes(window);
  SetWindowSubclass(window, ParentThemeProc, kParentThemeSubclass, 0);
  EnumChildWindows(window, ThemeChild, 0);
  InvalidateRect(window, nullptr, TRUE);
}

}  // namespace BrowserCtrl::GUI
