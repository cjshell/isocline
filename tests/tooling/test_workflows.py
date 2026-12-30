#!/usr/bin/env python3
"""Validate GitHub Actions workflows and security invariants."""

from __future__ import annotations

import os
from pathlib import Path
import re
import subprocess
import tarfile
import tempfile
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
        self.assertIn("tools/prepare-mirror.sh", publish)
        self.assertIn("tools/test.sh", publish)
        self.assertIn("tools/publish.sh", publish)
        self.assertNotIn("pull-requests: write", publish)
        self.assertIn("concurrency:", publish)

        publish_script = (ROOT / "tools/publish.sh").read_text(encoding="utf-8")
        self.assertNotIn("HEAD:refs/heads/main", publish_script)
        self.assertNotIn("refs/heads/", publish_script)
        self.assertNotIn("gh pr ", publish_script)
        self.assertIn("HEAD:refs/tags/$TAG", publish_script)

    def test_mirror_checks_before_merge(self):
        ci = (WORKFLOWS / "ci.yml").read_text()
        self.assertIn("'sync/cjsh-*'", ci)
        merge = ci.split("\n  merge-mirror:\n")[1]
        for job in ("verify-mirror-and-lint", "docs", "linux-gcc", "linux-clang-sanitizers",
                    "linux-musl", "macos-arm64", "propose-mirror"):
            self.assertIn(job, merge.split("runs-on:")[0])
        self.assertIn("ref: main", merge)
        self.assertIn("bash tools/prepare-mirror.sh master", merge)
        self.assertIn("git write-tree", merge)
        self.assertIn('sha="$GITHUB_SHA"', merge)
        self.assertIn("merge_method=squash", merge)

    def test_publish_archives_the_remote_tag_without_a_local_tag(self):
        with tempfile.TemporaryDirectory() as directory:
            repo = Path(directory)

            def git(*args):
                return subprocess.check_output(["git", *args], cwd=repo, text=True).strip()

            def publish():
                git("add", "isocline.h")
                env = dict(
                    os.environ,
                    PATH=f"{repo}{os.pathsep}{os.environ['PATH']}",
                    TAG="v1.2.3",
                    TESTED_TREE=git("write-tree"),
                )
                return subprocess.run(
                    ["bash", ROOT / "tools/publish.sh"], cwd=repo,
                    env=env, capture_output=True, text=True,
                )

            git("init", "-q")
            git("init", "-q", "--bare", "remote.git")
            git("remote", "add", "origin", "remote.git")
            git("config", "user.name", "Test")
            git("config", "user.email", "test@example.org")
            git("config", "commit.gpgsign", "false")
            for name in ("CJSH_COMMIT", "isocline.h", "LICENSE", "THIRD_PARTY_NOTICES"):
                (repo / name).write_text(name)
                git("add", name)
            git("commit", "-qm", "Initial snapshot")

            # Keep Git and the archive real. Replace the upstream import and GitHub API.
            (repo / "tools").mkdir()
            (repo / "tools/prepare-mirror.sh").touch()
            (repo / "gh").write_text("#!/bin/sh\nexit 0\n")
            (repo / "gh").chmod(0o755)
            (repo / "isocline.h").write_text("tested header")
            archive = repo / "isocline-v1.2.3-source.tar.gz"
            for attempt in ("publish", "retry"):
                with self.subTest(attempt=attempt):
                    self.assertEqual(git("tag"), "")
                    result = publish()
                    self.assertEqual(result.returncode, 0, result.stderr)
                    tag_commit = git("ls-remote", "origin", "refs/tags/v1.2.3").split()[0]
                    with tarfile.open(archive) as source:
                        self.assertEqual(source.pax_headers["comment"], tag_commit)
                        header = source.extractfile("isocline-v1.2.3/isocline.h")
                        self.assertEqual(header.read(), b"tested header")
                    archive.unlink()
                    if attempt == "publish":
                        git("commit", "--allow-empty", "-qm", "Same tree, different commit")

            (repo / "isocline.h").write_text("different header")
            result = publish()
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("The release tag points to a different tree.", result.stderr)
            self.assertFalse(archive.exists())

    def test_deploy_docs_workflow(self):
        docs = (WORKFLOWS / "deploy-docs.yml").read_text(encoding="utf-8")
        self.assertIn("mkdocs build --strict --config-file docs/mkdocs.yml", docs)
        self.assertIn("tests/docs/check.py", docs)
        self.assertIn("mkdocs gh-deploy", docs)
        self.assertIn("releases/latest", docs)
        self.assertIn('git restore --source="refs/tags/$tag"', docs)


if __name__ == "__main__":
    unittest.main()
