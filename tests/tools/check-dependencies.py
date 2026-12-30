#!/usr/bin/env python3
"""Exercise the SDK and BSP lock contract offline with in-memory Git archives."""
import io
import os
from pathlib import Path
import sys
import tarfile
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import dependencies as deps

SDK = "a" * 40
BSP = "b" * 40


class Locks(unittest.TestCase):
    def setUp(self):
        scratch = TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.work = Path(scratch.name)
        self.root = self.work / "demos"
        self.root.mkdir()
        (self.root / "sdk.rev").write_text(SDK + "\n")
        (self.root / "bsp.rev").write_text(BSP + "\n")
        self.checkouts = {SDK: self.work / "esp-hal", BSP: self.work / "esp-bsp"}
        self.bsp_sdk = SDK
        for context in (patch.object(deps, "ROOT", self.root),
                        patch.dict(os.environ, {}, clear=True),
                        patch.object(sys, "path", sys.path.copy()),
                        patch.object(deps.subprocess, "check_output", self.git)):
            context.start()
            self.addCleanup(context.stop)

    def git(self, args, *, env):
        pin = args[-1]
        self.assertEqual(args[:4], ["git", "--no-replace-objects", "-C", self.checkouts[pin]])
        self.assertEqual(env["GIT_NO_LAZY_FETCH"], "1")
        self.assertEqual(env["GIT_ALLOW_PROTOCOL"], "")
        if args[4:-1] == ["cat-file", "-t"]:
            return b"commit\n"
        self.assertEqual(args[4:-1], ["archive", "--format=tar"])
        output = io.BytesIO()
        with tarfile.open(fileobj=output, mode="w") as archive:
            if pin == BSP:
                item = tarfile.TarInfo("sdk.rev")
                item.size = len(self.bsp_sdk)
                archive.addfile(item, io.BytesIO(self.bsp_sdk.encode()))
        return output.getvalue()

    def test_native(self):
        self.assertEqual(deps.export_native(self.work), self.work / "sdk")
        self.assertEqual(sys.path[:2], [str(self.work / name / "tools") for name in ("sdk", "bsp")])

    def test_overrides(self):
        for pin, var in ((SDK, "ESP_BLOOD_ROOT"), (BSP, "ESP_BLOOD_BSP_ROOT")):
            self.checkouts[pin] = self.work / pin
            os.environ[var] = str(self.checkouts[pin])
        deps.export_native(self.work)

    def test_sdk_only(self):
        (self.root / "bsp.rev").unlink()
        self.assertEqual(deps.export_sdk(self.work / "sdk"), SDK)

    def test_bsp_mismatch(self):
        original = sys.path.copy()
        self.bsp_sdk = "c" * 40
        with self.assertRaisesRegex(ValueError, "same SDK"):
            deps.export_native(self.work)
        self.assertEqual(sys.path, original)

    def test_bad_pins(self):
        for bad in ("main", SDK[:7], SDK.upper(), SDK + "\n\n"):
            (self.root / "bsp.rev").write_text(bad)
            with self.assertRaisesRegex(ValueError, "full lowercase"):
                deps.export_bsp(self.work / "bsp")

    def test_non_commit(self):
        with patch.object(deps.subprocess, "check_output", return_value=b"tree\n"):
            with self.assertRaisesRegex(ValueError, "expected a commit"):
                deps.export_sdk(self.work / "sdk")


if __name__ == "__main__":
    unittest.main()
