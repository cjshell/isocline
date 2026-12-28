#!/usr/bin/env python3
"""Validate GitHub Actions workflows and security invariants."""

from __future__ import annotations

from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
WORKFLOWS = ROOT / ".github/workflows"
USES_RE = re.compile(r"^\s*-?\s*uses:\s*([^\s#]+)", re.M)
PINNED_SHA_RE = re.compile(r"^[^@]+@[0-9a-f]{40}$")


class WorkflowTests(unittest.TestCase):
    def test_all_external_actions_are_sha_pinned(self):
        workflows = sorted(WORKFLOWS.glob("*.yml"))
        self.assertGreaterEqual(len(workflows), 3)
        for workflow in workflows:
            text = workflow.read_text(encoding="utf-8")
            for match in USES_RE.finditer(text):
                ref = match.group(1)
                if ref.startswith("./"):
                    continue
                self.assertRegex(
                    ref,
                    PINNED_SHA_RE,
                    f"{workflow.name} must pin {ref} to a full 40-char commit SHA",
                )

    def test_ci_verifies_mirror_and_matrix(self):
        ci = (WORKFLOWS / "ci.yml").read_text(encoding="utf-8")
        self.assertIn("git rev-parse HEAD:cjsh-isocline", ci)
        self.assertIn("git rev-parse FETCH_HEAD:cjsh-isocline", ci)
        self.assertIn("tools/lint.py", ci)
        self.assertIn("ci-linux-clang-debug", ci)
        self.assertIn("ci-linux-gcc-release", ci)
        self.assertIn("alpine:3.22", ci)
        self.assertIn("mkdocs build --strict", ci)

    def test_publish_workflow_contract(self):
        publish = (WORKFLOWS / "publish.yml").read_text(encoding="utf-8")
        self.assertIn("branches: ['publish/v*']", publish)
        self.assertIn("tools/prepare-release.sh", publish)
        self.assertIn("tools/test.sh", publish)
        self.assertIn("tools/publish.sh", publish)
        self.assertIn("pull-requests: write", publish)
        self.assertIn("concurrency:", publish)

        publish_script = (ROOT / "tools/publish.sh").read_text(encoding="utf-8")
        self.assertNotIn("HEAD:refs/heads/main", publish_script)
        self.assertIn("HEAD:refs/heads/$sync_branch", publish_script)
        self.assertIn("gh pr create", publish_script)

    def test_deploy_docs_workflow(self):
        docs = (WORKFLOWS / "deploy-docs.yml").read_text(encoding="utf-8")
        self.assertIn("mkdocs build --strict --config-file docs/mkdocs.yml", docs)
        self.assertIn("tests/docs/check.py", docs)
        self.assertIn("mkdocs gh-deploy", docs)


if __name__ == "__main__":
    unittest.main()
