import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import compare_verify as compare


class CompareTest(unittest.TestCase):
    def test_leaders(self):
        rows = [dict(id=i, is_latest=i > 0, status="AC", problem_name="staticrmq",
                     lang="cpp", time=0.04, memory=1024) for i in range(9)]
        rows[2]["status"] = "WA"
        with patch.object(compare, "urlopen", return_value=io.BytesIO(json.dumps({"submissions": rows}).encode())) as get:
            top = compare.leaders("staticrmq")
        self.assertIn("order=%2Btime", get.call_args.args[0])
        self.assertEqual([int(e["url"].split("/")[-1]) for e in top], [1, 3, 4, 5, 6])

    def test_each_tree_uses_its_own_include_path(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve()
            for name in ["gen.py", "all_includes.hpp"]:
                (root / name).touch()
            acl = root / "ac-library" / "atcoder"
            acl.mkdir(parents=True)
            (acl / "example").write_text("constexpr int value = 7;\n")
            src = root / "x.cpp"
            src.write_text("#include <atcoder/example>\nint main() {return value != 7;}\n")
            exe = root / "test.exe"
            compare.build(src, exe, "g++")
            subprocess.run([str(exe)], check=True)

    def test_comparison(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            (folder / "a.in").write_bytes(b"5 3\n4 2 3 2 1\n0 4\n4 5\n0 1\n")
            out = folder / "a.out"
            out.write_bytes(b"2\n1\n4\n")
            cmd = [sys.executable, "-B", str(ROOT / "tools/compare_verify.py"),
                   str(ROOT / "tests/verify/array_tools/staticrmq.test.cpp"),
                   str(ROOT / "tests/verify/static_rmq/staticrmq.test.cpp"), tmp, "--repeat", "2"]
            report = json.loads(subprocess.check_output(cmd))
            self.assertEqual(len(report["cases"][0]["candidate_ms"]), 2)
            out.write_bytes(b"wrong\n")
            (folder / "a.in").write_bytes(b"print(1)\n")
            with self.assertRaises(ValueError):
                compare.measure([Path(sys.executable)] * 2, folder / "a.in", 1, 5)


if __name__ == "__main__":
    unittest.main()
