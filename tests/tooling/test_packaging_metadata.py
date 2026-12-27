#!/usr/bin/env python3
"""Validate standalone packaging metadata, version files, and presets."""

from __future__ import annotations

import json
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]


class PackagingMetadataTests(unittest.TestCase):
    def test_version_and_commit_files(self):
        version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
        self.assertRegex(version, r"^[0-9]+\.[0-9]+\.[0-9]+$")
        commit = (ROOT / "CJSH_COMMIT").read_text(encoding="utf-8").strip()
        self.assertRegex(commit, r"^[0-9a-f]{40}$")

    def test_license_and_notices_present(self):
        license_text = (ROOT / "LICENSE").read_text(encoding="utf-8")
        notices_text = (ROOT / "THIRD_PARTY_NOTICES").read_text(encoding="utf-8")
        self.assertIn("MIT License", license_text)
        self.assertIn("Daan Leijen", license_text)
        self.assertIn("Markus Kuhn", notices_text)

    def test_cmake_presets_valid_json(self):
        presets = json.loads((ROOT / "CMakePresets.json").read_text(encoding="utf-8"))
        self.assertGreaterEqual(presets["version"], 6)
        names = {p["name"] for p in presets["configurePresets"]}
        for required in (
            "release",
            "shared",
            "debug",
            "ci-linux-gcc-release",
            "ci-linux-clang-debug",
            "ci-macos-clang-release",
        ):
            self.assertIn(required, names)


if __name__ == "__main__":
    unittest.main()
