#include "list_view_utils.h"

#include <commctrl.h>

namespace BrowserCtrl::GUI {

void AddListViewColumn(HWND list, int index, const wchar_t* title, int width) {
  LVCOLUMNW column{};
  column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
  column.pszText = const_cast<wchar_t*>(title);
  column.cx = width;
  column.iSubItem = index;
  ListView_InsertColumn(list, index, &column);
}

void SetListViewCell(HWND list, int row, int column,
                     const std::wstring& value) {
  LVITEMW item{};
  item.iItem = row;
  item.iSubItem = column;
  item.pszText = const_cast<wchar_t*>(value.c_str());
  item.mask = LVIF_TEXT;
  if (column == 0) {
    ListView_InsertItem(list, &item);
  } else {
    ListView_SetItem(list, &item);
  }
}

}  // namespace BrowserCtrl::GUI
