"""Exercise batch creation with real local Git histories and a fake GitHub API."""

from contextlib import chdir
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import batch_prs as batch
from batch_prs import git


class BatchTest(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.enterContext(chdir(root))
        git("init", "-q", "-b", "main")
        git("config", "user.name", "Batch test")
        git("config", "user.email", "test@example.invalid")
        git("config", "core.autocrlf", "false")
        Path("gen.py").write_bytes(batch.GENERATOR.read_text(encoding="utf-8").encode())
        Path("default_libraries.txt").write_text("")
        Path("default_includes.hpp").write_text("original\n")
        git("add", "gen.py", "default_libraries.txt", "default_includes.hpp")
        self.base = self.commit("all_includes.hpp", "original")
        self.main = self.commit("new-on-main", "main")
        self.first = self.pr("1", "A.hpp", "a")
        self.second = self.pr("2", "B.hpp", "b")
        self.enterContext(patch.object(batch, "URL", ".git/test.bundle"))
        self.enterContext(patch.object(batch, "api", self.api))

    def commit(self, name, value):
        Path(name).write_text(value + "\n")
        git("add", name)
        git("commit", "-qm", name)
        return git("rev-parse", "HEAD")

    def pr(self, number, name, value, extra=None):
        git("switch", "-q", "--detach", self.base)
        for path, content in (extra or {}).items():
            Path(path).parent.mkdir(parents=True, exist_ok=True)
            Path(path).write_text(content + "\n")
            git("add", path)
        sha = self.commit(name, value)
        git("update-ref", f"refs/pull/{number}/head", sha)
        git("switch", "-q", "main")
        git("bundle", "create", ".git/test.bundle", "--all")
        return sha

    def api(self, path):
        if path == "git/ref/heads/main":
            return {"object": {"sha": self.main}}
        number = path.removeprefix("pulls/")
        return {
            "state": "open", "draft": False,
            "base": {"repo": {"full_name": batch.REPO}, "ref": "main"},
            "head": {"repo": {"full_name": batch.REPO}, "sha": git("rev-parse", f"refs/pull/{number}/head")},
        }

    def test_pinned_merge_from_updated_main(self):
        Path("unrelated").write_text("local work\n")
        git("add", "unrelated")
        before = git("status", "--porcelain")
        base, tip = batch.prepare("batch/test", batch.pins([f"1@{self.first}", f"2@{self.second}"]))
        self.assertEqual(base, self.main)
        self.assertEqual(git("rev-parse", "batch/test"), tip)
        self.assertEqual(git("rev-parse", tip + "^1^1"), base)
        self.assertEqual(git("rev-parse", tip + "^1^2"), self.first)
        self.assertEqual(git("rev-parse", tip + "^2"), self.second)
        self.assertEqual(git("diff", "--name-only", base, tip), "A.hpp\nB.hpp")
        self.assertEqual(git("rev-parse", "HEAD"), base)
        self.assertEqual(git("status", "--porcelain"), before)

    def test_recheck_requires_the_original_order_and_base(self):
        selected = {"1": self.first, "2": self.second}
        prepared = batch.prepare("batch/test", selected)
        self.assertEqual(batch.check_batch("batch/test", selected), prepared)
        with self.assertRaisesRegex(ValueError, "batch history"):
            batch.check_batch("batch/test", dict(reversed(selected.items())))
        self.main = self.commit("later", "new base")
        with self.assertRaisesRegex(ValueError, "main changed"):
            batch.check_batch("batch/test", selected)

    def test_generated_conflict(self):
        a = self.pr("1", "all_includes.hpp", "a", {
            "Algo/A.hpp": "a", "tests/skip.hpp": "ignore", "default_libraries.txt": "Algo/A.hpp",
        })
        b = self.pr("2", "all_includes.hpp", "b", {"Algo/B.hpp": "b"})
        Path("local.hpp").write_text("local\n")
        git("add", "local.hpp")
        Path("untracked.hpp").write_text("untracked\n")
        before = git("status", "--porcelain")
        _, tip = batch.prepare("batch/test", {"1": a, "2": b})
        self.assertEqual(git("status", "--porcelain"), before)
        self.assertEqual(git("rev-parse", "HEAD"), self.main)
        self.assertEqual(git("show", f"{tip}:Algo/B.hpp"), "b")
        for name, expected in [("all_includes.hpp", ["A", "B"]), ("default_includes.hpp", ["A"])]:
            header = git("show", f"{tip}:{name}")
            self.assertEqual([s for s in header.splitlines() if s.startswith("#include")],
                             [f'#include "Algo/{s}.hpp"' for s in expected])

    def test_conflict_and_overlap(self):
        a = self.pr("1", "all_includes.hpp", "a", {"shared": "a"})
        b = self.pr("2", "all_includes.hpp", "b", {"shared": "b"})
        with self.assertRaisesRegex(ValueError, "overlapping files"):
            batch.prepare("batch/test", {"1": a, "2": b})
        with self.assertRaisesRegex(ValueError, "merge conflicts"):
            batch.merge(self.main, a, b)
        self.assertEqual(git("branch", "--list", "batch/test"), "")

    def test_modified_generator(self):
        modified = self.pr("1", "gen.py", "raise RuntimeError()")
        with self.assertRaisesRegex(ValueError, "gen.py"):
            batch.prepare("batch/test", {"1": modified, "2": self.second})
        with self.assertRaisesRegex(ValueError, "match main"):
            batch.regenerate(self.main, modified)
        self.assertEqual(git("branch", "--list", "batch/test"), "")

    def test_unreviewed_or_stale(self):
        for values in ([f"1@{self.first}"], [f"1@{self.first}", f"1@{self.second}"],
                       [f"1@{self.first}", "2@abcdef"]):
            with self.assertRaises(ValueError):
                batch.pins(values)
        with self.assertRaises(ValueError):
            batch.prepare("batch/test", {"1": self.second, "2": self.first})
        with patch.object(batch, "snapshot", side_effect=[self.main, "changed"]):
            with self.assertRaises(ValueError):
                batch.prepare("batch/test", {"1": self.first, "2": self.second})
        self.assertEqual(git("branch", "--list", "batch/test"), "")

    def test_reject_unsafe_pr(self):
        for key, value in [("state", "closed"), ("draft", True), ("base", {"ref": "other"}),
                           ("head", {"sha": self.first, "repo": {"full_name": "other/fork"}})]:
            pr = self.api("pulls/1")
            pr[key] = value
            with patch.object(batch, "api", return_value=pr), self.assertRaises(ValueError):
                batch.snapshot({"1": self.first})


if __name__ == "__main__":
    unittest.main()
