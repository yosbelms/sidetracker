import importlib.util
from pathlib import Path
import unittest
from unittest import mock
from tempfile import TemporaryDirectory
from zipfile import ZipFile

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


class FactorySynthArchiveTest(unittest.TestCase):
    def setUp(self):
        directory = TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        factory = self.root / "synth/prebuilt/PHZ.psyn"
        factory.parent.mkdir(parents=True)
        factory.write_bytes(b"PSYN current PHZ fixture")
        marker = self.root / "sd-card/System/version.txt"
        marker.parent.mkdir(parents=True)
        marker.write_bytes(b"20261215\n")
        self.members = {"SD/System/version.txt": marker.read_bytes(),
                        "SD/System/Synths/PHZ.psyn": factory.read_bytes()}
        for model in release.MODELS:
            name = f"{model}_ST_0.0.16.ptf"
            self.members[name] = self.members[f"SD/Firmware/{name}"] = b":00000001FF\n"
        for engine in ("CHIP", "OXIDE", "MINI", "OBER", "J106"):
            self.members[f"SD/System/Synths/{engine}.psyn"] = b"PSYN fixture"

    def verify(self):
        archive = self.root / "bundle.zip"
        with ZipFile(archive, "w") as bundle:
            for name, data in self.members.items():
                bundle.writestr(name, data)
        with mock.patch.object(release, "ROOT", self.root):
            release.verify_archive(archive, "0.0.16")

    def test_factory_synth_from_current_source_is_included(self):
        self.verify()

    def test_missing_new_factory_synth_is_rejected(self):
        del self.members["SD/System/Synths/PHZ.psyn"]
        with self.assertRaisesRegex(KeyError, "PHZ"):
            self.verify()

    def test_stale_factory_synth_is_rejected(self):
        self.members["SD/System/Synths/PHZ.psyn"] = b"PSYN old PHZ fixture"
        with self.assertRaisesRegex(ValueError, "PHZ"):
            self.verify()


if __name__ == "__main__":
    unittest.main()
