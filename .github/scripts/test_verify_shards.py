"""Test CI partitioning and artifact checks without network access or oj-verify."""

import json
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
        self.marker = self.output / "timestamps.remote.json"
        self.marker.write_text("{}", encoding="utf-8")
        self.enterContext(patch.object(verify, "MARKER", self.marker))
        self.enterContext(patch.dict(os.environ, GITHUB_SHA="abc", GITHUB_TOKEN="test"))
        files = [Path(c + ".test.cpp") for c in "cab"]
        utils = Mock(iterate_verification_files=lambda: iter(files))
        self.enterContext(patch.dict(sys.modules, {"onlinejudge_verify.utils": utils}))
        self.shards = verify.discover(2)
        self.download = self.enterContext(patch.object(verify.download_atcoder_samples, "download"))
        self.process = self.enterContext(patch.object(subprocess, "run"))

    def test_round_trip(self):
        self.assertEqual(self.shards, [[Path("a.test.cpp"), Path("c.test.cpp")], [Path("b.test.cpp")]])
        expected = {str(p): STAMP for paths in self.shards for p in paths}
        self.marker.write_text(json.dumps(dict(expected, unassigned=STAMP)), encoding="utf-8")
        for index, paths in enumerate(self.shards):
            verify.run(index, self.shards, self.output)
            self.download.assert_called_with(paths)
            args, kwargs = self.process.call_args
            self.assertEqual(args[0], ["oj-verify", "run", "--timeout", "2100", "-j", "2", *paths])
            self.assertTrue(kwargs["check"])
            self.assertNotIn("GITHUB_TOKEN", kwargs["env"])
        verify.collect(self.shards, self.output)
        self.assertEqual(verify.read_json(self.marker), expected)

    def test_empty_or_invalid_shards(self):
        for count in (0, 4):
            with self.assertRaises(ValueError):
                verify.discover(count)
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
                verify.collect(self.shards, self.output)
            self.assertEqual(verify.read_json(self.marker), {})

        first = {"a.test.cpp": STAMP, "c.test.cpp": STAMP}
        (self.output / "shard-0.json").write_text(json.dumps({"sha": "abc", "timestamps": first}))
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
