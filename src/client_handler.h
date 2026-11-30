#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "include/cef_client.h"
#include "include/cef_request_context.h"
#include "include/cef_display_handler.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_keyboard_handler.h"
#include "include/cef_download_handler.h"
#include "include/cef_request_handler.h"
#include "adblock/adblocker.h"

struct BrowserDownloadInfo {
  int identifier = -1;
  std::wstring file_name;
  std::wstring full_path;
  std::wstring url;
  std::int64_t received_bytes = 0;
  std::int64_t total_bytes = 0;
  int percent_complete = -1;
  bool is_paused = false;
  bool is_complete = false;
  bool is_canceled = false;
  bool is_private = false;
};

struct BrowserTabInfo {
  int identifier = -1;
  std::wstring title;
  std::wstring url;
  bool is_loading = false;
  bool is_private = false;
};

struct BrowserPopupRequest {
  std::wstring url;
  CefRefPtr<CefRequestContext> request_context;
  bool is_private = false;
};

class BrowserCtrlHandler final : public CefClient,
                                 public CefLifeSpanHandler,
                                 public CefDisplayHandler,
                                 public CefLoadHandler,
                                 public CefKeyboardHandler,
                                 public CefDownloadHandler,
                                 public CefRequestHandler,
                                 public CefResourceRequestHandler {
 public:
  BrowserCtrlHandler() = default;

  void SetMainWindow(HWND window);
  bool CreateTab(const std::wstring& url, bool private_mode = false);
  bool CreateTab(const std::wstring& url,
                 CefRefPtr<CefRequestContext> request_context,
                 bool private_mode);
  void ActivateTab(int identifier);
  void CloseTab(int identifier);
  void CloseAllTabs();
  void SetVerticalTabsLayout(bool enabled, int width);
  void ResizeBrowsers();
  CefRefPtr<CefBrowser> GetActiveBrowser() const;
  std::vector<BrowserTabInfo> GetTabs() const;
  bool IsClosing() const;
  bool HasOpenTabs() const;
  bool IsPrivateTab(int identifier) const;
  std::vector<BrowserDownloadInfo> GetDownloads() const;
  void PauseDownload(int identifier);
  void ResumeDownload(int identifier);
  void CancelDownload(int identifier);
  void ClearFinishedDownloads();
  bool ConfigureAdBlockRules(const std::wstring& path);
  void SetAdBlockEnabled(bool enabled);
  bool IsAdBlockEnabled() const;
  bool AddBlockedDomain(const std::wstring& domain);
  bool RemoveBlockedDomain(const std::wstring& domain);
  bool AddAllowedDomain(const std::wstring& domain);
  bool RemoveAllowedDomain(const std::wstring& domain);
  std::vector<std::wstring> GetCustomBlockedDomains() const;
  std::vector<std::wstring> GetAllowedDomains() const;
  std::uint64_t GetBlockedRequestCount() const;

  CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override;
  CefRefPtr<CefDisplayHandler> GetDisplayHandler() override;
  CefRefPtr<CefLoadHandler> GetLoadHandler() override;
  CefRefPtr<CefKeyboardHandler> GetKeyboardHandler() override;
  CefRefPtr<CefDownloadHandler> GetDownloadHandler() override;
  CefRefPtr<CefRequestHandler> GetRequestHandler() override;
  CefRefPtr<CefResourceRequestHandler> GetResourceRequestHandler(
      CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame,
      CefRefPtr<CefRequest> request, bool is_navigation, bool is_download,
      const CefString& request_initiator,
      bool& disable_default_handling) override;
  CefResourceRequestHandler::ReturnValue OnBeforeResourceLoad(
      CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame,
      CefRefPtr<CefRequest> request, CefRefPtr<CefCallback> callback) override;
  bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
                     CefRefPtr<CefFrame> frame,
                     int popup_id,
                     const CefString& target_url,
                     const CefString& target_frame_name,
                     WindowOpenDisposition target_disposition,
                     bool user_gesture,
                     const CefPopupFeatures& popup_features,
                     CefWindowInfo& window_info,
                     CefRefPtr<CefClient>& client,
                     CefBrowserSettings& settings,
                     CefRefPtr<CefDictionaryValue>& extra_info,
                     bool* no_javascript_access) override;
  bool CanDownload(CefRefPtr<CefBrowser> browser,
                   const CefString& url,
                   const CefString& request_method) override;
  bool OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                        CefRefPtr<CefDownloadItem> download_item,
                        const CefString& suggested_name,
                        CefRefPtr<CefBeforeDownloadCallback> callback) override;
  void OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                         CefRefPtr<CefDownloadItem> download_item,
                         CefRefPtr<CefDownloadItemCallback> callback) override;
  bool OnPreKeyEvent(CefRefPtr<CefBrowser> browser,
                     const CefKeyEvent& event,
                     CefEventHandle os_event,
                     bool* is_keyboard_shortcut) override;

  void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
  bool DoClose(CefRefPtr<CefBrowser> browser) override;
  void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;
  void OnAddressChange(CefRefPtr<CefBrowser> browser,
                       CefRefPtr<CefFrame> frame,
                       const CefString& url) override;
  void OnTitleChange(CefRefPtr<CefBrowser> browser,
                     const CefString& title) override;
  void OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
                            bool is_loading,
                            bool can_go_back,
                            bool can_go_forward) override;

 private:
  struct DownloadRecord {
    BrowserDownloadInfo info;
    CefRefPtr<CefDownloadItemCallback> callback;
  };

  struct Tab {
    CefRefPtr<CefBrowser> browser;
    std::wstring title;
    std::wstring url;
    bool is_loading = false;
    bool is_private = false;
    CefRefPtr<CefRequestContext> request_context;
  };

  Tab* FindTab(int identifier);
  const Tab* FindTab(int identifier) const;
  void ShowActiveBrowser();
  void NotifyTabsChanged();
  void NotifyActiveTabChanged();
  void NotifyDownloadsChanged();
  void MaybeNotifyAllTabsClosed();
  DownloadRecord* FindDownload(int identifier);

  HWND main_window_ = nullptr;
  bool vertical_tabs_enabled_ = false;
  int vertical_tabs_width_ = 240;
  std::vector<Tab> tabs_;
  std::vector<DownloadRecord> downloads_;
  int active_identifier_ = -1;
  bool closing_all_ = false;
  bool close_notification_posted_ = false;
  size_t pending_creations_ = 0;
  size_t pending_private_creations_ = 0;
  CefRefPtr<CefRequestContext> private_context_;
  BrowserCtrl::AdBlock::AdBlocker ad_blocker_;

  IMPLEMENT_REFCOUNTING(BrowserCtrlHandler);
};
