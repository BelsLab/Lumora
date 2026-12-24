"""Run with: python Tools/test_release_catalog.py"""

from pathlib import Path
import tempfile
import unittest

from check_release_catalog import check_files, check_output, expected_ids


class CatalogChecks(unittest.TestCase):
    def test_exact_catalog(self):
        check_output({"A1", "B"}, "B 12\r\nA1 6\r\n")

    def test_reject_bad_catalog(self):
        invalid = {
            "missing": "A1 8\n",
            "same count but wrong ID": "A1 8\nC 6\n",
            "duplicate": "A1 8\nB 6\nB 6\n",
            "grade out of range": "A1 5\nB 6\n",
            "malformed": "A1 8\nB 6 detail\n",
            "empty row": "A1 8\n\nB 6\n",
        }
        for reason, output in invalid.items():
            with self.subTest(reason=reason), self.assertRaises(ValueError):
                check_output({"A1", "B"}, output)

    def test_source_to_packaged_files(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "Simulations"
            source.mkdir()
            with self.assertRaises(ValueError):
                expected_ids(source)
            (source / "Good.cpp").touch()
            expected = expected_ids(source)
            self.assertEqual(expected, {"Good"})
            modules = Path(temp) / "Modules"
            modules.mkdir()
            with self.assertRaises(ValueError):
                check_files(expected, modules, ".so")
            (modules / "Good.so").touch()
            check_files(expected, modules, ".so")
            with self.assertRaises(ValueError):
                check_files(expected, modules, ".dll")
            (modules / "extra.so").touch()
            with self.assertRaises(ValueError):
                check_files(expected, modules, ".so")
            (source / "General.cpp").touch()
            with self.assertRaises(ValueError):
                expected_ids(source)


if __name__ == "__main__":
    unittest.main()
