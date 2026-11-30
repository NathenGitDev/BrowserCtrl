#pragma once

#include <windows.h>

#include <string>

namespace BrowserCtrl::GUI {

// Adds a report-view column to a Win32 list-view control.
void AddListViewColumn(HWND list, int index, const wchar_t* title, int width);

// Inserts or updates a cell in a report-view row.
void SetListViewCell(HWND list, int row, int column,
                     const std::wstring& value);

}  // namespace BrowserCtrl::GUI
