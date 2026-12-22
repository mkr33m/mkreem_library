"""Exercise incremental verification without contacting a judge."""

from contextlib import chdir
import datetime
import importlib.util
from pathlib import Path
import shutil
import sys
import tempfile
import time
import unittest
from unittest.mock import Mock, patch

import verify_inputs as inputs


class VerifyInputsTest(unittest.TestCase):
    def setUp(self):
        self.enterContext(chdir(self.enterContext(tempfile.TemporaryDirectory())))
        self.now = int(time.time())
        self.sha = "a" * 40
        self.proof = {"sha": self.sha, "input": "key", "checked": self.now,
                      "stamp": "2026-12-16 14:43:39 +0900"}

    def test_main_provenance(self):
        other = {**self.proof, "sha": "b" * 40}
        data = dict(sha=self.sha, environment="tools", results={"a": self.proof, "b": other})
        key = "verify-main-v1-" + self.sha
        with patch.object(inputs.subprocess, "run") as run:
            self.assertFalse(inputs.baseline(data, "old", self.sha, key))
            self.assertFalse(inputs.baseline(data, "tools", self.sha, "wrong"))
            run.assert_not_called()
            run.return_value.returncode = 1
            self.assertFalse(inputs.baseline(data, "tools", self.sha, key))
            run.side_effect = [Mock(returncode=0), Mock(returncode=1)]
            self.assertEqual(inputs.baseline(data, "tools", self.sha, key), {"a": self.proof})

    def test_malformed_expired_or_changed(self):
        self.assertTrue(inputs.fresh(self.proof, "key", self.now))
        for field, value in [("sha", "abc"), ("input", "other"), ("checked", self.now + 1),
                             ("checked", self.now - inputs.MAX_AGE), ("stamp", "invalid")]:
            self.assertFalse(inputs.fresh({**self.proof, field: value}, "key", self.now))
        for bad in [None, [], {}, ""]:
            self.assertFalse(inputs.fresh(bad, "key", self.now))

    def test_select_changed_new_and_deleted(self):
        marker = Mock()
        stamp = datetime.datetime.strptime(self.proof["stamp"], inputs.STAMP)
        marker.get_last_commit_time_to_verify.return_value = stamp
        files = [Path(x) for x in "abc"]
        with patch.dict(sys.modules, {"onlinejudge_verify.marker": marker}), \
                patch.object(inputs, "fingerprint", lambda p: "other" if p.name == "b" else "key"):
            previous = dict.fromkeys("abd", self.proof)
            keys, hits = inputs.select(files, previous)
            self.assertEqual(set(keys), set("abc"))
            self.assertEqual(hits, {"a": self.proof})
            marker.get_last_commit_time_to_verify.return_value = stamp + datetime.timedelta(seconds=1)
            self.assertEqual(inputs.select(files, previous)[1], {})

    def test_disjoint_balanced_groups(self):
        paths = [Path(f"{i}.test.cpp") for i in range(60)]
        for i, path in enumerate(paths):
            path.write_text(f"// verification-helper: PROBLEM https://judge.yosupo.jp/problem/{i // 2}\n")
        groups = inputs.partition(paths)
        self.assertEqual(len(groups), 12)
        self.assertEqual(groups, inputs.partition(reversed(paths)))
        self.assertCountEqual([p for g in groups for p in g], paths)
        for i in range(0, len(paths), 2):
            self.assertTrue(any(paths[i] in g and paths[i + 1] in g for g in groups))
        self.assertEqual(inputs.partition(paths[:2]), [paths[:2]])
        self.assertEqual(inputs.partition([]), [[]])

    @unittest.skipUnless(importlib.util.find_spec("onlinejudge_verify") and shutil.which("clang++"),
                         "uses both compilers and verification-helper in CI")
    def test_both_compilers_shadowing_and_problem_metadata(self):
        path = Path("example.test.cpp")
        path.write_text('// verification-helper: PROBLEM https://example.org/a\n'
                        '#ifdef __clang__\n#include "outer.hpp"\n#endif\n')
        Path("outer.hpp").write_text('#if __has_include("nested.hpp")\n#include "nested.hpp"\n#endif\n')
        first = inputs.fingerprint(path)
        self.assertTrue(first)
        self.assertEqual(first, inputs.fingerprint(path))
        Path("nested.hpp").write_text("#define VALUE 1\n")
        second = inputs.fingerprint(path)
        self.assertNotEqual(first, second)
        Path("nested.hpp").write_text("#define VALUE 2\n")
        third = inputs.fingerprint(path)
        self.assertNotEqual(second, third)
        path.write_text(path.read_text().replace("org/a", "org/b"))
        self.assertNotEqual(third, inputs.fingerprint(path))


if __name__ == "__main__":
    unittest.main()
