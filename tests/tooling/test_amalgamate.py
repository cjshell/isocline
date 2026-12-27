#!/usr/bin/env python3
"""Unit tests for tools/amalgamate.py."""

from __future__ import annotations

import importlib.util
from pathlib import Path
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]


def load_amalgamate():
    spec = importlib.util.spec_from_file_location("amalgamate", ROOT / "tools/amalgamate.py")
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class AmalgamateTests(unittest.TestCase):
    def test_single_header_matches_sources(self):
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools/amalgamate.py"), "--check"],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(result.returncode, 0, result.stderr or result.stdout)

    def test_generated_header_structure(self):
        amalgamate = load_amalgamate()
        generated = amalgamate.generate()
        self.assertIn("#if defined(ISOCLINE_IMPLEMENTATION)", generated)
        self.assertIn("#define ISOCLINE_IMPLEMENTATION_ONCE", generated)
        self.assertIn("/* Begin isocline.h */", generated)
        self.assertIn("/* End isocline.h */", generated)
        self.assertIn("/* Begin keybinding/keybindings.h */", generated)
        self.assertIn("/* Begin keybinding/keycodes.h */", generated)
        self.assertIn("/* Begin core/isocline.c */", generated)
        # Ensure public declarations appear before the implementation guard.
        pub_idx = generated.index("ic_readline_with_status")
        impl_idx = generated.index("#define ISOCLINE_IMPLEMENTATION_ONCE")
        self.assertLess(pub_idx, impl_idx)


if __name__ == "__main__":
    unittest.main()
