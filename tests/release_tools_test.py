import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("release", Path(__file__).resolve().parents[1] / "tools/release.py")
release = importlib.util.module_from_spec(spec)
spec.loader.exec_module(release)


class ReleaseNotesTest(unittest.TestCase):
    def test_keeps_supplied_notes_and_sd_instructions(self):
        notes = "Config fixes.\nCopy the complete SD/System/ folder.\n"
        release.verify_release_notes({"body": notes + "\nFull changelog"}, notes)

    def test_generated_changelog_cannot_replace_release_notes(self):
        with self.assertRaises(ValueError):
            release.verify_release_notes({"body": "Full Changelog: compare/v1...v2"}, "Config fixes")

    def test_empty_published_notes_are_rejected(self):
        for body in (None, ""):
            with self.subTest(body=body), self.assertRaises(ValueError):
                release.verify_release_notes({"body": body}, "Update SD/System/")


if __name__ == "__main__":
    unittest.main()
