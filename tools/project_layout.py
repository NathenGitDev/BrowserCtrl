"""Project module layout rules shared by repository checks and tests."""

from pathlib import Path

MODULES = {
    "src/adblock": ("adblocker.h", "adblocker.cpp",
                    "adblock_rules.h", "adblock_rules.cpp",
                    "adblock_store.h", "adblock_store.cpp"),
    "src/engine": ("browser_layout.h", "browser_layout.cpp",
                   "browser_window_config.h", "browser_window_config.cpp"),
    "src/extensions": ("extension_manager.h", "extension_manager.cpp",
                       "extension_validation.h", "extension_validation.cpp"),
    "src/gui": ("browser_window.h", "browser_window.cpp",
                "address_utils.h", "address_utils.cpp",
                "list_view_utils.h", "list_view_utils.cpp",
                "password_manager_window.h", "password_manager_window.cpp",
                "settings_window.h", "settings_window.cpp",
                "ui_theme.h", "ui_theme.cpp"),
    "src/privacy": ("privacy_context.h", "privacy_context.cpp",
                    "privacy_policy.h", "privacy_policy.cpp"),
    "src/profile": ("browser_store.h", "browser_store.cpp",
                    "profile_paths.h", "profile_paths.cpp"),
    "src/passwords": ("password_vault.h", "password_vault.cpp",
                      "password_generator.h", "password_generator.cpp"),
    "src/tabs": ("vertical_tabs.h", "vertical_tabs.cpp",
                  "vertical_tabs_model.h", "vertical_tabs_model.cpp"),
    "src/settings": ("browser_settings.h", "browser_settings.cpp",
                     "settings_validation.h", "settings_validation.cpp"),
    "src/vpn": ("system_vpn.h", "system_vpn.cpp",
                "windows_vpn_provider.h", "windows_vpn_provider.cpp"),
}


def check_project_layout(root=None):
    """Ensure every feature folder contains its declared, real source modules."""
    root = Path(root) if root is not None else Path(__file__).resolve().parents[1]
    errors = []
    for directory, filenames in MODULES.items():
        for filename in filenames:
            path = root / directory / filename
            if not path.is_file():
                errors.append(f"missing module file: {directory}/{filename}")
    return errors
