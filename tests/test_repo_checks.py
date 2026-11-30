"""Unit tests for the repository audit checks."""

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import check_repo


class RepositoryCheckTests(unittest.TestCase):
    def test_python_syntax_check_rejects_invalid_file(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "broken.py").write_text("def broken(:\n", encoding="utf-8")
            self.assertEqual(len(check_repo.check_python_syntax(root)), 1)

    def test_conflict_marker_check_detects_markers(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "conflict.cpp").write_text(
                "<<<<<<< branch-a\nint value;\n", encoding="utf-8")
            self.assertEqual(len(check_repo.check_conflict_markers(root)), 1)

    def test_conflict_marker_check_accepts_clean_file(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "clean.cpp").write_text("int value = 1;\n", encoding="utf-8")
            self.assertEqual(check_repo.check_conflict_markers(root), [])

    def test_cmake_source_list_is_present(self):
        self.assertEqual(check_repo.check_cmake_configuration(), [])

    def test_browser_lifecycle_guards_are_present(self):
        self.assertEqual(check_repo.check_browser_lifecycle_guards(), [])

    def test_required_project_files_are_present(self):
        self.assertEqual(check_repo.check_required_files(), [])

    def test_privacy_extension_and_engine_modules_are_wired(self):
        self.assertEqual(check_repo.check_feature_modules(), [])

    def test_private_download_classification_survives_tab_close(self):
        self.assertEqual(check_repo.check_download_privacy_guards(), [])

    def test_extension_manager_and_lifecycle_guards(self):
        self.assertEqual(check_repo.check_browser_lifecycle_guards(), [])
        self.assertEqual(check_repo.check_feature_modules(), [])

    def test_native_menus_tabs_and_report_lists(self):
        self.assertEqual(check_repo.check_native_ui(), [])

    def test_vertical_tabs_and_keyboard_navigation_are_wired(self):
        self.assertEqual(check_repo.check_vertical_tabs_and_keyboard(), [])

    def test_gui_helpers_are_separate_compilable_modules(self):
        self.assertEqual(check_repo.check_gui_module_boundaries(), [])

    def test_component_modules_are_separate_and_connected(self):
        self.assertEqual(check_repo.check_component_module_boundaries(), [])

    def test_adblock_module_is_connected_to_cef_requests(self):
        self.assertEqual(check_repo.check_adblock_module_boundaries(), [])

    def test_windows_vpn_integration_is_wired(self):
        self.assertEqual(check_repo.check_vpn_module_boundaries(), [])

    def test_password_manager_and_general_settings_are_wired(self):
        self.assertEqual(check_repo.check_password_manager_and_settings(), [])



if __name__ == "__main__":
    unittest.main()
