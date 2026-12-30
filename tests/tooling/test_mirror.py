"""Exercise editor updates and stable snapshots with local Git repositories."""

from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


class MirrorTests(unittest.TestCase):
    def test_master_and_release_use_different_snapshots(self):
        with tempfile.TemporaryDirectory() as directory:
            repo = Path(directory)
            upstream = repo / "cjsh"
            upstream.mkdir()

            def git(*args, cwd=repo):
                return subprocess.check_output(["git", *args], cwd=cwd, text=True).strip()

            for path in (upstream, repo):
                git("init", "-q", "-b", "master", cwd=path)
                git("config", "user.name", "Test", cwd=path)
                git("config", "user.email", "test@example.org", cwd=path)
                git("config", "commit.gpgsign", "false", cwd=path)
            git("config", f"url.{upstream.as_uri()}.insteadOf", "https://github.com/cjshell/cjsh.git")

            editor = upstream / "cjsh-isocline"
            editor.mkdir()
            header = editor / "isocline.h"
            header.write_text("stable")
            git("add", ".", cwd=upstream)
            git("commit", "-qm", "Release", cwd=upstream)
            git("tag", "v1.2.3", cwd=upstream)
            header.write_text("development")
            git("commit", "-qam", "Editor change", cwd=upstream)
            source = git("rev-parse", "HEAD", cwd=upstream)
            (upstream / "unrelated").touch()
            git("add", "unrelated", cwd=upstream)
            git("commit", "-qm", "Shell change", cwd=upstream)

            (repo / "tools").mkdir()
            (repo / "tools/amalgamate.py").write_text(
                'from shutil import copyfile\ncopyfile("cjsh-isocline/isocline.h", "isocline.h")\n'
            )
            (repo / "gh").write_text(
                '#!/bin/sh\ncase "$2" in\n'
                '  "repos/cjshell/cjsh/commits?sha=master&path=cjsh-isocline&per_page=1") echo "$SOURCE" ;;\n'
                '  repos/cjshell/cjsh/releases/latest|repos/cjshell/cjsh/releases/tags/v1.2.3) echo v1.2.3 ;;\n'
                '  *) exit 1 ;;\nesac\n'
            )
            (repo / "gh").chmod(0o755)
            (repo / "VERSION").write_text("1.2.3\n")
            git("add", "VERSION")
            git("commit", "-qm", "Package")

            def prepare(ref, sha=source):
                return subprocess.run(
                    ["bash", ROOT / "tools/prepare-mirror.sh", ref], cwd=repo, capture_output=True,
                    text=True, env=dict(os.environ, PATH=f"{repo}:{os.environ['PATH']}", SOURCE=sha),
                )

            result = prepare("master")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(git("write-tree", "--prefix=cjsh-isocline/"),
                             git("rev-parse", "HEAD:cjsh-isocline", cwd=upstream))
            self.assertEqual((repo / "CJSH_COMMIT").read_text().strip(), source)
            self.assertEqual((repo / "isocline.h").read_text(), "development")
            self.assertEqual(git("diff", "--cached", "--name-only", "--", "VERSION"), "")
            git("commit", "-qm", "Mirror")
            self.assertEqual(prepare("master").returncode, 0)
            self.assertEqual(git("write-tree"), git("rev-parse", "HEAD^{tree}"))
            self.assertNotEqual(prepare("master", "untrusted-branch").returncode, 0)
            self.assertNotEqual(prepare("v9.9.9").returncode, 0)

            result = prepare("v1.2.3")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual((repo / "isocline.h").read_text(), "stable")
            self.assertEqual((repo / "CJSH_COMMIT").read_text().strip(),
                             git("rev-parse", "v1.2.3", cwd=upstream))
            self.assertEqual(git("show", "HEAD:isocline.h"), "development")
