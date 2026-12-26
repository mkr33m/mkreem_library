import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import neon_review as neon


A = "DataStructure/FenwickTree.hpp"
B = "String/MP.hpp"
TEST = "tests/verify/array_tools/point_add_range_sum.test.cpp"


class NeonReviewTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        base = Path(temp.name).resolve()
        self.root = base / "repo"
        self.out = base / "reports"
        self.project = base / "project"
        self.project.mkdir()
        self.flags = ["--run", "--project", str(self.project), "--reports", str(self.out),
                      "--until", "2099-12-31T22:00:00+09:00"]
        self.response = {"status": "completed", "threadId": "id", "reply": "改善案", "error": None}
        for name, contents in {
            "all_includes.hpp": f'#include "{A}"\n#include "{B}"\n#include "Math/Matrix.hpp"\n',
            A: "// データ構造", B: "// 文字列", TEST: f'#include "../../../{A}"\n// Verify',
        }.items():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(contents, encoding="utf-8")
        self.stdout = io.StringIO()
        self.addCleanup(patch.stopall)
        patch.object(neon, "ROOT", self.root).start()
        patch.object(sys, "stdout", self.stdout).start()
        patch.object(sys, "stderr", io.StringIO()).start()
        patch.object(neon.shutil, "which", return_value="t3").start()
        self.launch = patch.object(neon.subprocess, "run").start()
        self.launch.return_value = subprocess.CompletedProcess([], 0, json.dumps(self.response).encode())

    def test_preview(self):
        neon.main([A, B, "--test", TEST])
        self.assertEqual(self.stdout.getvalue().count("// Verify"), 1)
        self.assertIn("// 文字列", self.stdout.getvalue())
        self.launch.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_validate_every_input_before_sending(self):
        for bad in (["../Graph/Tree.hpp"], ["Math/Matrix.hpp"], ["Graph/Unknown.hpp"],
                    ["--test", "../test.cpp"], ["--until", "2099-01-01"], ["--limit", "0"]):
            with self.subTest(bad=bad), self.assertRaises(SystemExit):
                neon.main([*self.flags, A, *bad])
        with self.assertRaises(SystemExit):
            neon.main([B, "--test", TEST, *self.flags])
        with self.assertRaises(SystemExit):
            neon.main([A, "--run"])
        self.launch.assert_not_called()

    def test_duplicate_and_resume(self):
        args = [A, A, B, "--test", TEST, *self.flags]
        neon.main(args)
        self.launch.assert_called_once()
        call = self.launch.call_args
        self.assertIn("gemini-4-neon", call.args[0])
        self.assertEqual(call.args[0][-2:], [".", "-"])
        self.assertEqual(call.kwargs["cwd"], self.project)
        self.assertIn("// データ構造", call.kwargs["input"].decode())
        self.assertNotIn("// 文字列", call.kwargs["input"].decode())
        report = json.loads(next(self.out.glob("*.json")).read_text(encoding="utf-8"))
        self.assertEqual(report["response"], self.response)
        neon.main(args)
        neon.main(args)
        self.assertEqual(self.launch.call_count, 2)
        self.assertEqual(len(list(self.out.glob("*.json"))), 2)
        self.assertFalse(list(self.out.glob("*.pending")))

    def test_expired(self):
        neon.main([A, *self.flags, "--until", "2000-01-01T00:00:00+00:00"])
        self.launch.assert_not_called()

    def test_isolation(self):
        for flag in ("--project", "--reports"):
            with self.subTest(flag=flag), self.assertRaises(SystemExit):
                neon.main([A, *self.flags, flag, str(self.root)])
        self.launch.assert_not_called()

    def test_link_outside_repository(self):
        header = self.root / A
        target = header.rename(self.project / "private.hpp")
        try:
            header.symlink_to(target)
        except OSError:
            self.skipTest("シンボリックリンク非対応")
        with self.assertRaises(SystemExit):
            neon.main([A, *self.flags])
        self.launch.assert_not_called()

    def test_failure_stops_batch_and_blocks_retry(self):
        self.launch.return_value = subprocess.CompletedProcess([], 2, b"")
        for _ in range(2):
            with self.assertRaises(SystemExit):
                neon.main([A, B, *self.flags, "--limit", "2"])
        self.launch.assert_called_once()
        self.assertEqual(len(list(self.out.glob("*.pending"))), 1)
        self.assertFalse(list(self.out.glob("*.json")))

    def test_malformed_result(self):
        for raw in (b"not json", b"[]", b'{"status":"completed","reply":"","threadId":"id"}'):
            self.launch.return_value = subprocess.CompletedProcess([], 0, raw)
            with self.assertRaises((ValueError, RuntimeError)):
                neon.review("t3", self.project, "prompt")


if __name__ == "__main__":
    unittest.main()
