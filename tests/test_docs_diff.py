#!/usr/bin/env python3
"""Exercise the documentation publication guard against real staged Git changes."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

GUARD = Path(__file__).resolve().parents[1] / ".github/scripts/check_docs_diff.py"


class GuardTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.git("init", "-q")
        self.git("config", "user.name", "Test")
        self.git("config", "user.email", "test@example.invalid")
        self.write("docs/old.md", "old\n")
        self.write("source.hpp", "source\n")
        self.git("add", "-A")
        self.git("commit", "-qm", "initial")

    def git(self, *args):
        return subprocess.run(["git", *args], cwd=self.root, check=True,
                              capture_output=True)

    def write(self, path, content):
        target = self.root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(content, encoding="utf-8")

    def verify(self, accepted):
        self.git("add", "-A")
        result = subprocess.run(["python3", str(GUARD)], cwd=self.root,
                                capture_output=True)
        self.assertEqual(result.returncode == 0, accepted, result.stderr)

    def test_no_change(self):
        self.verify(True)

    def test_modify_add_delete(self):
        self.write("docs/old.md", "new\n")
        self.write("docs/sub/日本語.md", "added\n")
        self.verify(True)
        (self.root / "docs/old.md").unlink()
        self.verify(True)

    def test_source_change(self):
        self.write("docs/old.md", "new\n")
        self.write("source.hpp", "changed\n")
        self.verify(False)

    def test_other_extension(self):
        self.write("docs/script.py", "print(1)\n")
        self.verify(False)

    def test_symlink(self):
        (self.root / "docs/link.md").symlink_to("../source.hpp")
        self.verify(False)

    def test_executable(self):
        os.chmod(self.root / "docs/old.md", 0o755)
        self.verify(False)

    def test_hidden_file(self):
        self.write("docs/.hidden.md", "hidden\n")
        self.verify(False)

    def test_move_out(self):
        (self.root / "docs/old.md").rename(self.root / "old.md")
        self.verify(False)


if __name__ == "__main__":
    unittest.main()
