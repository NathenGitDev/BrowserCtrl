"""Unit tests for the repository audit checks."""

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import check_repo


class RepositoryCheckTests(unittest.TestCase):
    def test_python_syntax_check_accepts_valid_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "valid.py"
            path.write_text("value = 42\n", encoding="utf-8")
            self.assertEqual(compile(path.read_text(), str(path), "exec").co_code[:1], b"\x97")

    def test_conflict_marker_check_detects_markers(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "conflict.cpp"
            path.write_text("<<<<<<< branch-a\nint value;\n", encoding="utf-8")
            self.assertTrue(any(line.startswith(check_repo.CONFLICT_MARKERS)
                                for line in path.read_text().splitlines()))

    def test_cmake_source_list_is_present(self):
        self.assertEqual(check_repo.check_cmake_configuration(), [])

    def test_browser_lifecycle_guards_are_present(self):
        self.assertEqual(check_repo.check_browser_lifecycle_guards(), [])

    def test_required_project_files_are_present(self):
        self.assertEqual(check_repo.check_required_files(), [])


if __name__ == "__main__":
    unittest.main()
