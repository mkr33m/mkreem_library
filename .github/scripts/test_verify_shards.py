"""Test CI partitioning and artifact checks without network access or oj-verify."""

from contextlib import chdir
import json
import time
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

import verify_shards as verify


STAMP = "2026-12-16 14:43:39 +0900"


class VerifyShardsTest(unittest.TestCase):
    def setUp(self):
        self.output = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(chdir(self.output))
        self.cache = self.output / "verified.json"
        self.enterContext(patch.object(verify.inputs, "environment", return_value="context"))
        self.marker = self.output / "timestamps.remote.json"
        self.marker.write_text("{}", encoding="utf-8")
        self.enterContext(patch.object(verify, "MARKER", self.marker))
        self.enterContext(patch.dict(os.environ, GITHUB_SHA="abc", GITHUB_TOKEN="test"))
        files = [Path(c + ".test.cpp") for c in "cab"]
        for p in files:
            p.touch()
        utils = Mock(iterate_verification_files=lambda: iter(files))
        self.enterContext(patch.dict(sys.modules, {"onlinejudge_verify.utils": utils}))
        self.shards = [verify.discover()[i::2] for i in range(2)]
        self.data = dict(inputs={str(p): "key" for p in files}, reused={}, sha="abc", environment="context")
        self.download = self.enterContext(patch.object(verify.download_atcoder_samples, "download"))
        self.process = self.enterContext(patch.object(subprocess, "run"))

    def test_round_trip(self):
        self.assertEqual(self.shards, [[Path("a.test.cpp"), Path("c.test.cpp")], [Path("b.test.cpp")]])
        expected = {str(p): STAMP for paths in self.shards for p in paths}
        def simulate(*args, **kwargs):
            self.assertEqual(verify.read_json(self.marker), {})
            self.marker.write_text(json.dumps(dict(expected, unassigned=STAMP)), encoding="utf-8")
        self.process.side_effect = simulate
        for index, paths in enumerate(self.shards):
            verify.run(index, self.shards, self.output)
            self.download.assert_called_with(paths)
            args, kwargs = self.process.call_args
            self.assertEqual(args[0], ["oj-verify", "run", "--timeout", "2100", "-j", "2", *paths])
            self.assertTrue(kwargs["check"])
            self.assertNotIn("GITHUB_TOKEN", kwargs["env"])
        verify.collect(self.data, self.shards, self.output, self.cache)
        self.assertEqual(verify.read_json(self.marker), expected)
        self.assertEqual(verify.read_json(self.cache)["results"].keys(), expected.keys())
        (self.output / "aoj-0.txt").touch()
        verify.collect(self.data, self.shards, self.output, self.cache)
        self.assertEqual(set(verify.read_json(self.cache)["results"]), {"b.test.cpp"})

    def test_all_hits_do_not_start_an_unfiltered_run_or_refresh_proofs(self):
        proof = dict(input="key", sha="f" * 40, stamp=STAMP, checked=int(time.time()) - 3600)
        self.data["reused"] = {name: proof for name in self.data["inputs"]}
        path = self.output / "plan.json"
        path.write_text(json.dumps(self.data))
        data, groups = verify.load_plan(self.output)
        self.assertEqual(groups, [[]])
        verify.run(0, groups, self.output)
        self.process.assert_not_called()
        self.download.assert_not_called()
        verify.collect(data, groups, self.output, self.cache)
        self.assertEqual(verify.read_json(self.cache)["results"], self.data["reused"])
        for key, value in [("sha", "other"), ("inputs", {}), ("reused", {"unknown": proof})]:
            path.write_text(json.dumps({**self.data, key: value}))
            with self.assertRaises(ValueError):
                verify.load_plan(self.output)


    def test_empty_or_invalid_shards(self):
        for files in ([], [Path("a"), Path("a")]):
            with patch.dict(sys.modules, {"onlinejudge_verify.utils": Mock(iterate_verification_files=lambda: files)}):
                with self.assertRaises(ValueError):
                    verify.discover()
        for index in (-1, 2):
            with self.assertRaises(ValueError):
                verify.run(index, self.shards, self.output)
        self.process.assert_not_called()

    def test_no_report_on_timeout_or_error(self):
        self.marker.write_text(json.dumps({"a.test.cpp": STAMP}), encoding="utf-8")
        with self.assertRaises(ValueError):
            verify.run(0, self.shards, self.output)
        self.process.side_effect = subprocess.CalledProcessError(1, "oj-verify")
        with self.assertRaises(subprocess.CalledProcessError):
            verify.run(0, self.shards, self.output)
        self.assertEqual(self.process.call_count, 2)
        self.assertFalse((self.output / "shard-0.json").exists())

    def test_bad_reports_leave_marker_intact(self):
        def reject():
            with self.assertRaises(ValueError):
                verify.collect(self.data, self.shards, self.output, self.cache)
            self.assertEqual(verify.read_json(self.marker), {})

        first = {"a.test.cpp": STAMP, "c.test.cpp": STAMP}
        (self.output / "shard-0.json").write_text(json.dumps({"sha": "abc", "timestamps": first,
                                                           "environment": "context", "checked": 1234}))
        reject()
        second = self.output / "shard-1.json"
        for sha, results in (
            ("def", {"b.test.cpp": STAMP}),
            ("abc", {}),
            ("abc", {"b.test.cpp": STAMP, **first}),
            ("abc", {"b.test.cpp": "1970-01-01 00:00:00 +0000"}),
            ("abc", {"b.test.cpp": "bad"}),
        ):
            second.write_text(json.dumps({"sha": sha, "timestamps": results}))
            reject()
        second.write_text('{"sha": "abc", "sha": "abc", "timestamps": {"b.test.cpp": "' + STAMP + '"}}')
        reject()


if __name__ == "__main__":
    unittest.main()
