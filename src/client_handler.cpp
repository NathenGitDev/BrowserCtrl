#include "client_handler.h"

#include "include/cef_browser.h"
#include "include/cef_download_handler.h"
#include "include/cef_request.h"
#include "include/internal/cef_types_runtime.h"
#include "privacy/privacy_context.h"
#include "engine/browser_layout.h"
#include "engine/browser_window_config.h"
#include "privacy/privacy_policy.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace {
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
constexpr size_t kMaximumDownloadRecords = 100;
}

void BrowserCtrlHandler::SetMainWindow(HWND window) {
  main_window_ = window;
}

bool BrowserCtrlHandler::CreateTab(const std::wstring& url, bool private_mode) {
  CefRefPtr<CefRequestContext> context;
  if (private_mode) {
    if (!private_context_) {
      private_context_ = BrowserCtrl::Privacy::CreatePrivateRequestContext();
    }
    context = private_context_;
    if (!context) return false;
  }
  return CreateTab(url, context, private_mode);
}

bool BrowserCtrlHandler::CreateTab(
    const std::wstring& url,
    CefRefPtr<CefRequestContext> request_context,
    bool private_mode) {
  if (!main_window_ || closing_all_) return false;
  if (private_mode && !request_context) return false;
  if (private_mode) private_context_ = request_context;

  RECT client{};
  GetClientRect(main_window_, &client);
  CefWindowInfo window_info;
  BrowserCtrl::Engine::ConfigureBrowserWindow(
      window_info, main_window_, client, vertical_tabs_enabled_, vertical_tabs_width_);

  CefBrowserSettings settings;
  ++pending_creations_;
  if (private_mode) ++pending_private_creations_;
  if (!CefBrowserHost::CreateBrowser(
          window_info, this, CefString(url), settings, nullptr,
          request_context)) {
    --pending_creations_;
    if (private_mode && pending_private_creations_ > 0)
      --pending_private_creations_;
    if (private_mode && pending_private_creations_ == 0 &&
        std::none_of(tabs_.begin(), tabs_.end(),
                     [](const Tab& tab) { return tab.is_private; })) {
      private_context_ = nullptr;
    }
    MaybeNotifyAllTabsClosed();
    return false;
  }
  return true;
}

void BrowserCtrlHandler::ActivateTab(int identifier) {
  if (!FindTab(identifier)) return;
  active_identifier_ = identifier;
  ShowActiveBrowser();
  NotifyActiveTabChanged();
}

void BrowserCtrlHandler::CloseTab(int identifier) {
  Tab* tab = FindTab(identifier);
  if (!tab || !tab->browser) return;
  // Closing the last currently-created tab must not cancel another tab
  // whose asynchronous CEF creation is still pending.
  if (tabs_.size() == 1 && pending_creations_ == 0) {
    closing_all_ = true;
  }
  tab->browser->GetHost()->CloseBrowser(false);
}

void BrowserCtrlHandler::SetVerticalTabsLayout(bool enabled, int width) {
  vertical_tabs_enabled_ = enabled;
  vertical_tabs_width_ = width;
}

void BrowserCtrlHandler::ResizeBrowsers() {
  if (!main_window_) return;
  RECT client{};
  GetClientRect(main_window_, &client);
  const RECT bounds = BrowserCtrl::Engine::GetBrowserContentBounds(
      client, vertical_tabs_enabled_, vertical_tabs_width_);
  const int width = bounds.right - bounds.left;
  const int height = bounds.bottom - bounds.top;
  for (auto& tab : tabs_) {
    if (!tab.browser) continue;
    HWND child = tab.browser->GetHost()->GetWindowHandle();
    if (child) MoveWindow(child, bounds.left, bounds.top, width, height, TRUE);
  }
  ShowActiveBrowser();
}

void BrowserCtrlHandler::CloseAllTabs() {
  closing_all_ = true;
  for (auto& tab : tabs_) {
    if (tab.browser) tab.browser->GetHost()->CloseBrowser(false);
  }
  MaybeNotifyAllTabsClosed();
}

CefRefPtr<CefBrowser> BrowserCtrlHandler::GetActiveBrowser() const {
  const Tab* tab = FindTab(active_identifier_);
  return tab ? tab->browser : nullptr;
}

std::vector<BrowserTabInfo> BrowserCtrlHandler::GetTabs() const {
  std::vector<BrowserTabInfo> result;
  result.reserve(tabs_.size());
  for (const auto& tab : tabs_) {
    if (!tab.browser) continue;
    result.push_back({tab.browser->GetIdentifier(), tab.title, tab.url,
                      tab.is_loading, tab.is_private});
  }
  return result;
}

bool BrowserCtrlHandler::IsClosing() const {
  return closing_all_;
}

bool BrowserCtrlHandler::HasOpenTabs() const {
  return !tabs_.empty() || pending_creations_ > 0;
}

bool BrowserCtrlHandler::IsPrivateTab(int identifier) const {
  const Tab* tab = FindTab(identifier);
  return tab && tab->is_private;
}

std::vector<BrowserDownloadInfo> BrowserCtrlHandler::GetDownloads() const {
  std::vector<BrowserDownloadInfo> result;
  result.reserve(downloads_.size());
  for (const auto& download : downloads_) result.push_back(download.info);
  return result;
}

BrowserCtrlHandler::DownloadRecord* BrowserCtrlHandler::FindDownload(
    int identifier) {
  auto it = std::find_if(downloads_.begin(), downloads_.end(),
      [identifier](const DownloadRecord& item) {
        return item.info.identifier == identifier;
      });
  return it == downloads_.end() ? nullptr : &*it;
}

void BrowserCtrlHandler::PauseDownload(int identifier) {
  DownloadRecord* item = FindDownload(identifier);
  if (item && item->callback && !item->info.is_paused &&
      !item->info.is_complete && !item->info.is_canceled) {
    item->callback->Pause();
  }
}

void BrowserCtrlHandler::ResumeDownload(int identifier) {
  DownloadRecord* item = FindDownload(identifier);
  if (item && item->callback && item->info.is_paused &&
      !item->info.is_complete && !item->info.is_canceled) {
    item->callback->Resume();
  }
}

void BrowserCtrlHandler::CancelDownload(int identifier) {
  DownloadRecord* item = FindDownload(identifier);
  if (item && item->callback && !item->info.is_complete &&
      !item->info.is_canceled) {
    item->callback->Cancel();
  }
}

void BrowserCtrlHandler::ClearFinishedDownloads() {
  downloads_.erase(std::remove_if(downloads_.begin(), downloads_.end(),
      [](const DownloadRecord& item) {
        return item.info.is_complete || item.info.is_canceled;
      }), downloads_.end());
  NotifyDownloadsChanged();
}

bool BrowserCtrlHandler::ConfigureAdBlockRules(const std::wstring& path) {
  return ad_blocker_.ConfigureRulesFile(path);
}

void BrowserCtrlHandler::SetAdBlockEnabled(bool enabled) {
  ad_blocker_.SetEnabled(enabled);
}

bool BrowserCtrlHandler::IsAdBlockEnabled() const {
  return ad_blocker_.IsEnabled();
}

bool BrowserCtrlHandler::AddBlockedDomain(const std::wstring& domain) {
  return ad_blocker_.AddBlockedDomain(domain);
}

bool BrowserCtrlHandler::RemoveBlockedDomain(const std::wstring& domain) {
  return ad_blocker_.RemoveBlockedDomain(domain);
}

bool BrowserCtrlHandler::AddAllowedDomain(const std::wstring& domain) {
  return ad_blocker_.AddAllowedDomain(domain);
}

bool BrowserCtrlHandler::RemoveAllowedDomain(const std::wstring& domain) {
  return ad_blocker_.RemoveAllowedDomain(domain);
}

std::vector<std::wstring> BrowserCtrlHandler::GetCustomBlockedDomains() const {
  return ad_blocker_.GetCustomBlockedDomains();
}

std::vector<std::wstring> BrowserCtrlHandler::GetAllowedDomains() const {
  return ad_blocker_.GetAllowedDomains();
}

std::uint64_t BrowserCtrlHandler::GetBlockedRequestCount() const {
  return ad_blocker_.GetBlockedRequestCount();
}

void BrowserCtrlHandler::NotifyDownloadsChanged() {
  if (main_window_) PostMessageW(main_window_, kDownloadsChangedMessage, 0, 0);
}

void BrowserCtrlHandler::MaybeNotifyAllTabsClosed() {
  if (!closing_all_ || !tabs_.empty() || pending_creations_ != 0 ||
      close_notification_posted_ || !main_window_) {
    return;
  }
  close_notification_posted_ = true;
  PostMessageW(main_window_, kAllTabsClosedMessage, 0, 0);
}

BrowserCtrlHandler::Tab* BrowserCtrlHandler::FindTab(int identifier) {
  auto it = std::find_if(tabs_.begin(), tabs_.end(),
      [identifier](const Tab& tab) {
        return tab.browser && tab.browser->GetIdentifier() == identifier;
      });
  return it == tabs_.end() ? nullptr : &*it;
}

const BrowserCtrlHandler::Tab* BrowserCtrlHandler::FindTab(int identifier) const {
  auto it = std::find_if(tabs_.begin(), tabs_.end(),
      [identifier](const Tab& tab) {
        return tab.browser && tab.browser->GetIdentifier() == identifier;
      });
  return it == tabs_.end() ? nullptr : &*it;
}

void BrowserCtrlHandler::ShowActiveBrowser() {
  for (auto& tab : tabs_) {
    if (!tab.browser) continue;
    HWND child = tab.browser->GetHost()->GetWindowHandle();
    if (!child) continue;
    ShowWindow(child,
        tab.browser->GetIdentifier() == active_identifier_ ? SW_SHOW : SW_HIDE);
  }
}

void BrowserCtrlHandler::NotifyTabsChanged() {
  if (main_window_) PostMessageW(main_window_, kTabsChangedMessage, 0, 0);
}

void BrowserCtrlHandler::NotifyActiveTabChanged() {
  if (main_window_) PostMessageW(main_window_, kActiveTabChangedMessage, 0, 0);
}

CefRefPtr<CefLifeSpanHandler> BrowserCtrlHandler::GetLifeSpanHandler() {
  return this;
}

CefRefPtr<CefDisplayHandler> BrowserCtrlHandler::GetDisplayHandler() {
  return this;
}

CefRefPtr<CefLoadHandler> BrowserCtrlHandler::GetLoadHandler() {
  return this;
}

CefRefPtr<CefKeyboardHandler> BrowserCtrlHandler::GetKeyboardHandler() {
  return this;
}

CefRefPtr<CefDownloadHandler> BrowserCtrlHandler::GetDownloadHandler() {
  return this;
}

CefRefPtr<CefRequestHandler> BrowserCtrlHandler::GetRequestHandler() {
  return this;
}

CefRefPtr<CefResourceRequestHandler>
BrowserCtrlHandler::GetResourceRequestHandler(
    CefRefPtr<CefBrowser>, CefRefPtr<CefFrame>, CefRefPtr<CefRequest>,
    bool is_navigation, bool is_download, const CefString&,
    bool& disable_default_handling) {
  disable_default_handling = false;
  if (is_navigation || is_download || !ad_blocker_.IsEnabled()) return nullptr;
  return this;
}

CefResourceRequestHandler::ReturnValue
BrowserCtrlHandler::OnBeforeResourceLoad(
    CefRefPtr<CefBrowser>, CefRefPtr<CefFrame> frame,
    CefRefPtr<CefRequest> request, CefRefPtr<CefCallback>) {
  if (!request) return RV_CONTINUE;

  if (ad_blocker_.ShouldBlockUrl(request->GetURL().ToWString(), false, false)) {
    return RV_CANCEL;
  }
  return RV_CONTINUE;
}

bool BrowserCtrlHandler::OnBeforePopup(
    CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int popup_id,
    const CefString& target_url, const CefString& target_frame_name,
    WindowOpenDisposition target_disposition, bool user_gesture,
    const CefPopupFeatures& popup_features, CefWindowInfo& window_info,
    CefRefPtr<CefClient>& client, CefBrowserSettings& settings,
    CefRefPtr<CefDictionaryValue>& extra_info, bool* no_javascript_access) {
  if (main_window_) {
    const std::wstring url =
        target_url.empty() ? L"about:blank" : target_url.ToWString();
    auto* request = new BrowserPopupRequest();
    request->url = url;
    const Tab* source = FindTab(browser->GetIdentifier());
    if (source) {
      request->request_context = source->request_context;
      request->is_private = source->is_private;
    }
    if (!PostMessageW(main_window_, kOpenPopupInTabMessage, 0,
                      reinterpret_cast<LPARAM>(request))) {
      delete request;
    }
  }
  return true;
}

bool BrowserCtrlHandler::CanDownload(
    CefRefPtr<CefBrowser> browser, const CefString& url,
    const CefString& request_method) {
  return true;
}

bool BrowserCtrlHandler::OnBeforeDownload(
    CefRefPtr<CefBrowser> browser, CefRefPtr<CefDownloadItem> download_item,
    const CefString& suggested_name,
    CefRefPtr<CefBeforeDownloadCallback> callback) {
  if (!callback) return false;
  callback->Continue(L"", true);
  return true;
}

void BrowserCtrlHandler::OnDownloadUpdated(
    CefRefPtr<CefBrowser> browser, CefRefPtr<CefDownloadItem> download_item,
    CefRefPtr<CefDownloadItemCallback> callback) {
  if (!download_item) return;

  const int identifier = download_item->GetId();
  DownloadRecord* record = FindDownload(identifier);
  if (!record) {
    downloads_.push_back({});
    record = &downloads_.back();
    record->info.identifier = identifier;
  }

  // Keep the privacy classification sticky across callbacks. A download can
  // continue after its originating tab has been removed from tabs_. Inspect
  // the browser's request context as well as the live tab list so a late
  // callback cannot reclassify private activity as a normal download.
  CefRefPtr<CefRequestContext> request_context;
  if (browser) request_context = browser->GetHost()->GetRequestContext();
  const bool private_request_context =
      BrowserCtrl::Privacy::IsPrivateRequestContext(request_context);
  record->info.is_private = record->info.is_private ||
      (browser && (IsPrivateTab(browser->GetIdentifier()) ||
                   private_request_context));
  record->info.file_name = download_item->GetSuggestedFileName().ToWString();
  record->info.full_path = download_item->GetFullPath().ToWString();
  record->info.url = download_item->GetURL().ToWString();
  record->info.received_bytes = download_item->GetReceivedBytes();
  record->info.total_bytes = download_item->GetTotalBytes();
  record->info.percent_complete = download_item->GetPercentComplete();
  record->info.is_paused = download_item->IsPaused();
  record->info.is_complete = download_item->IsComplete();
  record->info.is_canceled = download_item->IsCanceled();

  if (record->info.is_complete || record->info.is_canceled) {
    record->callback = nullptr;
  } else if (callback) {
    // CEF supports retaining this callback for asynchronous download controls.
    record->callback = callback;
  }

  // Keep the in-memory download list bounded without evicting active downloads.
  while (downloads_.size() > kMaximumDownloadRecords) {
    auto oldest_finished = std::find_if(
        downloads_.begin(), downloads_.end(),
        [](const DownloadRecord& item) {
          return item.info.is_complete || item.info.is_canceled;
        });
    if (oldest_finished == downloads_.end()) break;
    downloads_.erase(oldest_finished);
  }

  NotifyDownloadsChanged();
}

bool BrowserCtrlHandler::OnPreKeyEvent(CefRefPtr<CefBrowser> browser,
                                       const CefKeyEvent& event,
                                       CefEventHandle os_event,
                                       bool* is_keyboard_shortcut) {
  if (event.type != KEYEVENT_RAWKEYDOWN || !main_window_) return false;
  const bool control = (event.modifiers & EVENTFLAG_CONTROL_DOWN) != 0;
  const bool shift = (event.modifiers & EVENTFLAG_SHIFT_DOWN) != 0;
  const bool alt = (event.modifiers & EVENTFLAG_ALT_DOWN) != 0;
  int action = 0;
  if (control && shift && event.windows_key_code == 'N') action = 24;
  else if (control && shift && event.windows_key_code == 'V') action = 25;
  else if (event.windows_key_code == VK_F6) action = 26;
  else if (control && event.windows_key_code == 'L') action = 1;
  else if (alt && event.windows_key_code == 'D') action = 1;
  else if (control && event.windows_key_code == 'T') action = 2;
  else if (control && event.windows_key_code == 'W') action = 3;
  else if (control && event.windows_key_code == 'R') action = 4;
  else if (control && event.windows_key_code == 'F') action = 19;
  else if (control && event.windows_key_code == VK_OEM_PLUS) action = 20;
  else if (control && event.windows_key_code == VK_OEM_MINUS) action = 21;
  else if (control && event.windows_key_code == '0') action = 22;
  else if (control && event.windows_key_code == 'J') action = 23;
  else if (control && (event.windows_key_code == VK_TAB ||
                       event.windows_key_code == VK_NEXT))
    action = shift ? 6 : 5;
  else if (control && event.windows_key_code == VK_PRIOR) action = 6;
  else if (alt && event.windows_key_code == VK_LEFT) action = 7;
  else if (alt && event.windows_key_code == VK_RIGHT) action = 8;
  else if (event.windows_key_code == VK_F5) action = 9;
  else if (control && event.windows_key_code >= '1' && event.windows_key_code <= '9')
    action = 10 + (event.windows_key_code - '1');
  if (!action) return false;
  PostMessageW(main_window_, kBrowserShortcutMessage, action, 0);
  return true;
}

void BrowserCtrlHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  if (pending_creations_ > 0) --pending_creations_;
  if (!browser) {
    MaybeNotifyAllTabsClosed();
    return;
  }

  Tab tab;
  tab.browser = browser;
  tab.title = L"New Tab";
  tab.url = L"about:blank";
  tab.request_context = browser->GetHost()->GetRequestContext();
  tab.is_private = tab.request_context &&
                   !tab.request_context->IsGlobal() &&
                   tab.request_context->GetCachePath().empty();
  if (tab.is_private && pending_private_creations_ > 0)
    --pending_private_creations_;
  tabs_.push_back(std::move(tab));

  active_identifier_ = browser->GetIdentifier();
  ShowActiveBrowser();
  NotifyTabsChanged();
  NotifyActiveTabChanged();
  if (closing_all_) {
    browser->GetHost()->CloseBrowser(false);
    return;
  }
  if (main_window_) PostMessageW(main_window_, kBrowserCreatedMessage, 0, 0);
}

bool BrowserCtrlHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  return false;
}

void BrowserCtrlHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  const int identifier = browser->GetIdentifier();
  const Tab* closing_tab = FindTab(identifier);
  const bool closing_private = closing_tab && closing_tab->is_private;
  tabs_.erase(std::remove_if(tabs_.begin(), tabs_.end(),
      [identifier](const Tab& tab) {
        return tab.browser && tab.browser->GetIdentifier() == identifier;
      }), tabs_.end());

  if (closing_private && pending_private_creations_ == 0 &&
      std::none_of(tabs_.begin(), tabs_.end(),
                   [](const Tab& tab) { return tab.is_private; })) {
    private_context_ = nullptr;
  }

  if (active_identifier_ == identifier) {
    active_identifier_ = tabs_.empty() ? -1 : tabs_.back().browser->GetIdentifier();
  }

  ShowActiveBrowser();
  NotifyTabsChanged();
  NotifyActiveTabChanged();

  MaybeNotifyAllTabsClosed();
}

void BrowserCtrlHandler::OnAddressChange(CefRefPtr<CefBrowser> browser,
                                         CefRefPtr<CefFrame> frame,
                                         const CefString& url) {
  if (!frame->IsMain()) return;
  Tab* tab = FindTab(browser->GetIdentifier());
  if (!tab) return;
  tab->url = url.ToWString();

  if (main_window_) {
    auto* value = new std::wstring(tab->url);
    if (!PostMessageW(main_window_, kAddressChangedMessage,
                      static_cast<WPARAM>(browser->GetIdentifier()),
                      reinterpret_cast<LPARAM>(value))) delete value;
  }
  NotifyTabsChanged();
}

void BrowserCtrlHandler::OnTitleChange(CefRefPtr<CefBrowser> browser,
                                       const CefString& title) {
  Tab* tab = FindTab(browser->GetIdentifier());
  if (!tab) return;
  tab->title = title.ToWString();
  NotifyTabsChanged();

  if (main_window_) {
    auto* value = new std::wstring(tab->title);
    if (!PostMessageW(main_window_, kTitleChangedMessage,
                      static_cast<WPARAM>(browser->GetIdentifier()),
                      reinterpret_cast<LPARAM>(value))) delete value;
  }
}

void BrowserCtrlHandler::OnLoadingStateChange(CefRefPtr<CefBrowser> browser,
                                               bool is_loading,
                                               bool can_go_back,
                                               bool can_go_forward) {
  Tab* tab = FindTab(browser->GetIdentifier());
  if (!tab) return;
  tab->is_loading = is_loading;

  if (browser->GetIdentifier() == active_identifier_ && main_window_) {
    const WPARAM state = (is_loading ? 1u : 0u) |
                         (can_go_back ? 2u : 0u) |
                         (can_go_forward ? 4u : 0u);
    PostMessageW(main_window_, kNavigationStateMessage, state,
                 static_cast<LPARAM>(browser->GetIdentifier()));
  }
  NotifyTabsChanged();
}
