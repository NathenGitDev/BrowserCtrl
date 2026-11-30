#!/usr/bin/env python3
"""Run repository-level checks that do not require the Windows CEF SDK."""

from pathlib import Path

from project_layout import check_project_layout
import ast
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
REQUIRED_FILES = (
    "CMakeLists.txt",
    "src/main.cpp",
    "src/client_handler.h",
    "src/client_handler.cpp",
    "src/gui/browser_window.cpp",
    "src/profile/browser_store.cpp",
    "src/privacy/privacy_context.cpp",
    "src/extensions/extension_manager.cpp",
    "src/engine/browser_layout.cpp",
    "tools/check_source_hygiene.py",
)
TEXT_SUFFIXES = {".cpp", ".h", ".cmake", ".py", ".yml", ".yaml", ".json", ".md", ".txt"}
IGNORED_DIRS = {".git", ".vs", "build", "out"}
CONFLICT_MARKERS = ("<<<<<<< ", "=======", ">>>>>>> ")


def check_required_files(root=ROOT):
    return [f"missing required file: {name}" for name in REQUIRED_FILES
            if not (root / name).is_file()]


def check_cmake_configuration(root=ROOT):
    path = root / "CMakeLists.txt"
    content = path.read_text(encoding="utf-8")
    errors = []
    if "if(NOT WIN32)" not in content:
        errors.append("CMake must reject non-Windows builds")
    if 'set_target_properties(BrowserCtrl PROPERTIES OUTPUT_NAME "Northstar")' not in content:
        errors.append("browser executable must be branded Northstar")
    if "target_compile_features(BrowserCtrl PRIVATE cxx_std_17)" not in content:
        errors.append("BrowserCtrl must explicitly require C++17")
    match = re.search(r"add_executable\(BrowserCtrl WIN32(.*?)\)", content, re.S)
    if not match:
        errors.append("BrowserCtrl executable source list was not found")
    else:
        for source in re.findall(r"src/[A-Za-z0-9_./-]+\.cpp", match.group(1)):
            if not (root / source).is_file():
                errors.append(f"CMake references missing source: {source}")
    return errors


def check_python_syntax(root=ROOT):
    errors = []
    for path in sorted(root.rglob("*.py")):
        if any(part in IGNORED_DIRS for part in path.relative_to(root).parts):
            continue
        try:
            ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
        except (UnicodeDecodeError, SyntaxError) as error:
            errors.append(f"{path.relative_to(root)}: Python syntax error: {error}")
    return errors


def check_conflict_markers(root=ROOT):
    errors = []
    for path in sorted(root.rglob("*")):
        if (not path.is_file() or path.suffix.lower() not in TEXT_SUFFIXES
                or any(part in IGNORED_DIRS for part in path.relative_to(root).parts)):
            continue
        try:
            lines = path.read_text(encoding="utf-8").splitlines()
        except UnicodeDecodeError:
            continue
        for number, line in enumerate(lines, 1):
            if line.startswith(CONFLICT_MARKERS):
                errors.append(f"{path.relative_to(root)}:{number}: merge-conflict marker")
    return errors


def check_browser_lifecycle_guards(root=ROOT):
    header = (root / "src/client_handler.h").read_text(encoding="utf-8")
    source = (root / "src/client_handler.cpp").read_text(encoding="utf-8")
    errors = []
    if "pending_creations_" not in header:
        errors.append("browser handler must track pending browser creations")
    if "pending_creations_ > 0" not in source:
        errors.append("shutdown must wait for pending browser creations")
    if "if (closing_all_)" not in source:
        errors.append("late-created browsers must close during shutdown")
    if "kMaximumDownloadRecords" not in source:
        errors.append("download history must have a bounded in-memory record policy")
    if "IsPrivateTab" not in source:
        errors.append("browser handler must expose private-tab state")
    if "pending_private_creations_" not in header or "private_context_" not in header:
        errors.append("private context lifetime must be tracked across tab creation and closure")
    if "MaybeNotifyAllTabsClosed" not in header or "close_notification_posted_" not in header:
        errors.append("shutdown completion must be one-shot and account for pending creations")
    if "MaybeNotifyAllTabsClosed();" not in source:
        errors.append("browser close and failed creation paths must complete shutdown")
    if "static_cast<LPARAM>(browser->GetIdentifier())" not in source:
        errors.append("navigation state messages must identify their source tab")
    if "tabs_.size() == 1 && pending_creations_ == 0" not in source:
        errors.append("closing the last live tab must not discard pending tab creations")
    return errors



def check_download_privacy_guards(root=ROOT):
    source = (root / "src/client_handler.cpp").read_text(encoding="utf-8")
    errors = []
    if "record->info.is_private = record->info.is_private ||" not in source:
        errors.append("download privacy classification must remain sticky across callbacks")
    policy = (root / "src/privacy/privacy_policy.cpp").read_text(encoding="utf-8")
    if "GetRequestContext()" not in source or "IsPrivateRequestContext" not in source:
        errors.append("download privacy must be verified from the originating browser context")
    if "GetCachePath().empty()" not in policy or "!request_context->IsGlobal()" not in policy:
        errors.append("private request-context classification must be centralized in privacy policy")
    return errors


def check_feature_modules(root=ROOT):
    privacy = (root / "src/privacy/privacy_context.cpp").read_text(encoding="utf-8")
    extensions = (root / "src/extensions/extension_manager.cpp").read_text(encoding="utf-8")
    layout = (root / "src/engine/browser_layout.cpp").read_text(encoding="utf-8")
    handler = (root / "src/client_handler.cpp").read_text(encoding="utf-8")
    gui = (root / "src/gui/browser_window.cpp").read_text(encoding="utf-8")
    main = (root / "src/main.cpp").read_text(encoding="utf-8")
    errors = []
    if "CreateContext(settings" not in privacy or "cache_path" not in privacy:
        errors.append("private browsing must create an in-memory CEF request context")
    validation = (root / "src/extensions/extension_validation.cpp").read_text(encoding="utf-8")
    if "HasManifest" not in extensions or "manifest.json" not in validation or "GetLoadExtensionArgument" not in extensions:
        errors.append("extension manager must use manifest validation and discover unpacked extensions")
    for required in ("InstallFromDirectory", "SetEnabled", "Remove",
                     ".browserctrl-disabled", "RemovedExtensions"):
        if required not in extensions:
            errors.append(f"extension manager is missing management behavior: {required}")
    if ("ShowExtensionsWindow" not in gui or "kExtensionsButtonId" not in gui
            or "SetExtensionManager" not in gui or "SetExtensionManager" not in main):
        errors.append("browser UI must expose and receive the extension manager")
    app = (root / "src/client_app.cpp").read_text(encoding="utf-8")
    handler_source = (root / "src/client_handler.cpp").read_text(encoding="utf-8")
    if "AppendSwitchWithValue" not in app or "load-extension" not in app:
        errors.append("CEF startup must pass discovered extensions to Chromium")
    window_config = (root / "src/engine/browser_window_config.cpp").read_text(encoding="utf-8")
    if "CEF_RUNTIME_STYLE_CHROME" not in window_config or "ConfigureBrowserWindow" not in handler_source or "chrome_runtime" in main:
        errors.append("extensions require shared Chrome-style browser-window configuration without obsolete runtime settings")
    if "GetBrowserContentBounds" not in layout or "GetBrowserContentBounds" not in handler:
        errors.append("browser creation and resizing must share engine layout bounds")
    if "is_private" not in gui or "IsPrivateTab" not in gui:
        errors.append("private browsing data must be excluded from persisted browser data")
    return errors


def check_native_ui(root=ROOT):
    gui = (root / "src/gui/browser_window.cpp").read_text(encoding="utf-8")
    errors = []
    for required in ("CreateMainMenu", "WM_INITMENUPOPUP", "kHistoryMenuBase",
                     "kBookmarkMenuBase", "WC_TABCONTROLW", "TCN_SELCHANGE",
                     "WC_LISTVIEWW", "LVS_REPORT", "ListView_GetNextItem",
                     "NM_DBLCLK"):
        if required not in gui:
            errors.append(f"native menus, tabs, or report lists are missing: {required}")
    downloads_window = gui[gui.find("LRESULT CALLBACK DownloadsWindowProc"):
                           gui.find("void ShowDownloadsWindow")]
    if "case WM_NOTIFY" not in downloads_window or "NM_DBLCLK" not in downloads_window:
        errors.append("download list activation must be handled as a notification by its owning window")
    if "g_tab_buttons" in gui or "kTabButtonBaseId" in gui:
        errors.append("browser tabs must use the native tab control rather than generated buttons")
    if "active->GetIdentifier() != static_cast<int>(lparam)" not in gui:
        errors.append("stale navigation events must not update the active tab controls")
    if "SetWindowSubclass(g_find_bar, AddressBarSubclassProc" not in gui:
        errors.append("keyboard shortcuts must remain available while find-in-page has focus")
    if "PostMessageW(GetParent(window), kBrowserShortcutMessage" not in gui:
        errors.append("native edit controls must route browser shortcuts to the main window")
    if "message == WM_KEYDOWN || message == WM_SYSKEYDOWN" not in gui:
        errors.append("Alt-based navigation shortcuts must handle system-key messages")
    if r'L"New tab\tCtrl+T"' not in gui:
        errors.append("native menu shortcut labels must use a real tab separator")
    if r'L"New tab\\tCtrl+T"' in gui:
        errors.append("native menu labels must not display literal backslash-t text")
    for breakpoint in ("width < 940", "width < 600", "width < 420"):
        if breakpoint not in gui:
            errors.append(f"native browser controls are missing responsive breakpoint: {breakpoint}")
    return errors



def check_gui_module_boundaries(root=ROOT):
    gui = (root / "src/gui/browser_window.cpp").read_text(encoding="utf-8")
    address_header = (root / "src/gui/address_utils.h").read_text(encoding="utf-8")
    address_source = (root / "src/gui/address_utils.cpp").read_text(encoding="utf-8")
    list_header = (root / "src/gui/list_view_utils.h").read_text(encoding="utf-8")
    list_source = (root / "src/gui/list_view_utils.cpp").read_text(encoding="utf-8")
    cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    errors = []
    for name in ("HasUriScheme", "ShouldSearch", "ToUtf8"):
        if name not in address_header or name not in address_source:
            errors.append(f"address utility is missing declaration or implementation: {name}")
        signature = {"HasUriScheme": "bool HasUriScheme(", "ShouldSearch": "bool ShouldSearch(", "ToUtf8": "std::string ToUtf8("}[name]
        if signature in gui:
            errors.append(f"address utility implementation still lives in browser_window.cpp: {name}")
    for name in ("AddListViewColumn", "SetListViewCell"):
        if name not in list_header or name not in list_source:
            errors.append(f"list-view utility is missing declaration or implementation: {name}")
        signature = {"AddListViewColumn": "void AddListViewColumn(", "SetListViewCell": "void SetListViewCell("}[name]
        if signature in gui:
            errors.append(f"list-view helper implementation still lives in browser_window.cpp: {name}")
    for source in ("src/gui/address_utils.cpp", "src/gui/list_view_utils.cpp"):
        if source not in cmake:
            errors.append(f"CMake does not compile extracted GUI module: {source}")
    if '#include "address_utils.h"' not in gui or '#include "list_view_utils.h"' not in gui:
        errors.append("browser window does not include the extracted GUI utility interfaces")
    return errors



def check_component_module_boundaries(root=ROOT):
    cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    handler = (root / "src/client_handler.cpp").read_text(encoding="utf-8")
    profile_store = (root / "src/profile/browser_store.cpp").read_text(encoding="utf-8")
    extension_manager = (root / "src/extensions/extension_manager.cpp").read_text(encoding="utf-8")
    checks = (
        ("src/engine/browser_window_config.cpp", "ConfigureBrowserWindow", handler),
        ("src/privacy/privacy_policy.cpp", "IsPrivateRequestContext", handler),
        ("src/profile/profile_paths.cpp", "CreateProfilePaths", profile_store),
        ("src/extensions/extension_validation.cpp", "ContainsReparsePoint", extension_manager),
    )
    errors = []
    for source, symbol, consumer in checks:
        implementation = (root / source).read_text(encoding="utf-8")
        if source not in cmake:
            errors.append(f"CMake does not compile extracted component module: {source}")
        if symbol not in implementation or symbol not in consumer:
            errors.append(f"component module is not connected to its consumer: {symbol}")
    if "CreateDirectoryW" in profile_store:
        errors.append("profile directory creation should live in profile_paths.cpp")
    if "bool ContainsReparsePoint(" in extension_manager:
        errors.append("extension filesystem validation should live in extension_validation.cpp")
    return errors



def check_adblock_module_boundaries(root=ROOT):
    cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    handler_header = (root / "src/client_handler.h").read_text(encoding="utf-8")
    handler_source = (root / "src/client_handler.cpp").read_text(encoding="utf-8")
    blocker_header = (root / "src/adblock/adblocker.h").read_text(encoding="utf-8")
    blocker_source = (root / "src/adblock/adblocker.cpp").read_text(encoding="utf-8")
    rules_header = (root / "src/adblock/adblock_rules.h").read_text(encoding="utf-8")
    rules_source = (root / "src/adblock/adblock_rules.cpp").read_text(encoding="utf-8")
    store_header = (root / "src/adblock/adblock_store.h").read_text(encoding="utf-8")
    store_source = (root / "src/adblock/adblock_store.cpp").read_text(encoding="utf-8")
    errors = []
    for source in ("src/adblock/adblocker.cpp", "src/adblock/adblock_rules.cpp",
                   "src/adblock/adblock_store.cpp"):
        if source not in cmake:
            errors.append(f"CMake does not compile ad-blocking module: {source}")
    for symbol, source in (("ShouldBlockUrl", blocker_source),
                           ("SetEnabled", blocker_source),
                           ("GetBlockedRequestCount", blocker_source),
                           ("ExtractHost", rules_source),
                           ("IsBlockedHost", rules_source)):
        if symbol not in blocker_header + rules_header or symbol not in source:
            errors.append(f"ad-blocking module is missing connected API: {symbol}")
    if ("GetRequestHandler" not in handler_header or
            "GetResourceRequestHandler" not in handler_source):
        errors.append("CEF request handler is not connected to the ad blocker")
    for api in ("SetAdBlockEnabled", "IsAdBlockEnabled", "GetBlockedRequestCount"):
        if api not in handler_header or api not in handler_source:
            errors.append(f"browser handler is missing ad-blocking control API: {api}")
    if "OnBeforeResourceLoad" not in handler_source or "RV_CANCEL" not in handler_source:
        errors.append("CEF resource requests are not canceled when a rule matches")
    if "ad_blocker_.ShouldBlockUrl" not in handler_source:
        errors.append("browser request callback does not delegate to the ad-blocking module")
    for api in ("AddBlockedDomain", "RemoveBlockedDomain", "AddAllowedDomain",
                "RemoveAllowedDomain", "GetCustomBlockedDomains", "GetAllowedDomains"):
        if api not in blocker_header or api not in blocker_source:
            errors.append(f"ad blocker is missing custom rule API: {api}")
    if "Rules::HostMatchesDomain" not in blocker_source:
        errors.append("custom rules must use boundary-safe host matching")
    if "std::lock_guard<std::mutex>" not in blocker_source:
        errors.append("custom rule collections must be synchronized")
    if "is_navigation || is_download" not in handler_source:
        errors.append("CEF must skip all navigations and downloads before filtering")
    if ("ConfigureRulesFile" not in blocker_header + blocker_source or
            "SaveRules" not in blocker_source):
        errors.append("ad blocker must load and persist custom rules")
    if ("RuleStore" not in store_header or "MoveFileExW" not in store_source or
            "kMaximumFileBytes" not in store_source):
        errors.append("ad-block rule storage must be bounded and atomically replaced")
    if "GetAdBlockRulesPath" not in (root / "src/profile/browser_store.h").read_text(encoding="utf-8"):
        errors.append("profile store must provide the persistent ad-block rules path")
    if "ConfigureAdBlockRules" not in handler_header + handler_source:
        errors.append("browser handler must configure persistent ad-block rules")
    gui = (root / "src/gui/browser_window.cpp").read_text(encoding="utf-8")
    if ("ShowAdBlockWindow" not in gui or "kAdBlockMenuId" not in gui or
            "AddAllowedDomain" not in gui or "RemoveBlockedDomain" not in gui):
        errors.append("native ad-block settings must expose block, allow, remove, and toggle controls")
    if "enabled 1" not in store_source or "enabled 0" not in store_source:
        errors.append("ad-block rule storage must persist the enabled preference")
    if "enabled_.store(enabled" not in blocker_source or "SaveRules();" not in blocker_source:
        errors.append("ad-block enable/disable changes must persist")
    if "src/adblock" not in (root / "tools/project_layout.py").read_text(encoding="utf-8"):
        errors.append("ad-blocking files are missing from the declared project layout")
    return errors



def check_vpn_module_boundaries(root=ROOT):
    cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    header = (root / "src/vpn/system_vpn.h").read_text(encoding="utf-8")
    source = (root / "src/vpn/system_vpn.cpp").read_text(encoding="utf-8")
    provider_header = (root / "src/vpn/windows_vpn_provider.h").read_text(encoding="utf-8")
    provider_source = (root / "src/vpn/windows_vpn_provider.cpp").read_text(encoding="utf-8")
    gui = (root / "src/gui/browser_window.cpp").read_text(encoding="utf-8")
    layout = (root / "tools/project_layout.py").read_text(encoding="utf-8")
    errors = []
    if ("src/vpn/system_vpn.cpp" not in cmake or
            "src/vpn/windows_vpn_provider.cpp" not in cmake or
            "rasapi32" not in cmake or "rasdlg" not in cmake):
        errors.append("Windows VPN modules must be compiled and linked to RAS and its connection dialog")
    for api in ("RasEnumEntriesW", "RasGetEntryPropertiesW",
                "RasEnumConnectionsW", "RasDialDlgW", "RasHangUpW",
                "RasGetErrorStringW"):
        if api not in provider_source:
            errors.append(f"Windows VPN provider is missing RAS operation: {api}")
    for api in ("GetConfiguredVpnEntries", "GetActiveConnections",
                "ConnectEntry", "DisconnectEntry", "GetErrorText"):
        if api not in provider_header + provider_source or api not in header + source:
            errors.append(f"VPN facade is missing connected provider operation: {api}")
    if ("szPhonebookPath" not in provider_source or
            "profile.phonebook_path" not in provider_source):
        errors.append("VPN profile discovery must preserve the source phonebook path for connection")
    if ("struct VpnConnection" not in provider_header or
            "connection.szPhonebook" not in provider_source or
            "connection.phonebook_path" not in source):
        errors.append("active VPN records must retain their originating phonebook path")
    if ("DisconnectEntry(const VpnProfile& profile" not in provider_header or
            "same_phonebook" not in provider_source or
            "profile.phonebook_path.c_str()" not in provider_source):
        errors.append("VPN disconnect must match both the profile name and phonebook path")
    if ("profile.phonebook_path.c_str()" not in gui or
            "previous_selection.phonebook_path.c_str()" not in gui or
            "Default phonebook" not in gui):
        errors.append("VPN profile UI must distinguish duplicate names by phonebook identity")
    if ("WS_HSCROLL" not in gui or "LB_SETHORIZONTALEXTENT" not in gui or
            "GetTextExtentPoint32W" not in gui):
        errors.append("VPN profile list must allow users to inspect full phonebook paths")
    if ("FormatMessageW" not in provider_source or
            "ERROR_CANCELLED" not in provider_source or
            "Connection failed:" not in gui or
            "Disconnect failed:" not in gui):
        errors.append("VPN operation errors must include Windows fallback text and clear UI state")
    if "ms-settings:network-vpn" not in provider_source:
        errors.append("VPN settings action must open Windows VPN settings")
    if ("ShowVpnWindow" not in gui or "kVpnMenuId" not in gui or
            "VPN status..." not in gui or "kVpnConnectId" not in gui or
            "kVpnDisconnectId" not in gui):
        errors.append("native Tools menu must expose VPN profile connect and disconnect controls")
    if ("does not collect or store VPN passwords" not in gui or
            "does not prove that every app" not in gui):
        errors.append("VPN UI must explain credential handling and routing limitations")
    if ("kVpnToolbarButtonId" not in gui or "RefreshVpnToolbar" not in gui or
            "kVpnStatusIntervalMs" not in gui or
            "SetTimer(window, kVpnStatusTimerId" not in gui or
            "case WM_TIMER" not in gui or
            "KillTimer(window, kVpnStatusTimerId" not in gui):
        errors.append("VPN toolbar must show polled Windows connection status and clean up its timer")
    if '"src/vpn": ("system_vpn.h", "system_vpn.cpp",' not in layout:
        errors.append("VPN source files are missing from the declared project layout")
    return errors


def main():
    checks = (
        ("required project files", check_required_files),
        ("declared project layout", check_project_layout),
        ("CMake configuration and source list", check_cmake_configuration),
        ("Python syntax", check_python_syntax),
        ("merge-conflict markers", check_conflict_markers),
        ("browser lifecycle and download guards", check_browser_lifecycle_guards),
        ("private download classification", check_download_privacy_guards),
        ("privacy, extensions, and engine modules", check_feature_modules),
        ("native menus, tabs, and report lists", check_native_ui),
        ("modular GUI helper boundaries", check_gui_module_boundaries),
        ("component module boundaries", check_component_module_boundaries),
        ("ad-blocking request interception", check_adblock_module_boundaries),
        ("Windows VPN integration", check_vpn_module_boundaries),
    )
    failures = []
    for label, check in checks:
        errors = check()
        if errors:
            failures.extend(f"{label}: {error}" for error in errors)
            print(f"FAIL  {label}")
        else:
            print(f"PASS  {label}")
    if failures:
        print("\n".join(failures))
        return 1
    print(f"All {len(checks)} repository checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
