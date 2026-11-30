"""Tests for the declared feature-folder layout."""

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from project_layout import MODULES, check_project_layout


class ProjectLayoutTests(unittest.TestCase):
    def test_declared_feature_modules_exist(self):
        self.assertEqual(check_project_layout(ROOT), [])

    def test_feature_directories_have_multiple_real_modules(self):
        for directory, filenames in MODULES.items():
            with self.subTest(directory=directory):
                self.assertGreaterEqual(len(filenames), 4)
                self.assertTrue(all((ROOT / directory / name).is_file()
                                    for name in filenames))


if __name__ == "__main__":
    unittest.main()
