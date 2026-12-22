"""Test discovery, assignment and failure handling for the regression matrix."""

import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest

from regression_shards import partition


class RegressionShardTest(unittest.TestCase):
    def test_exact_coverage(self):
        suites = list(Path(".github/ci/regression").glob("*.sh"))
        self.assertTrue(suites)
        suites.append(Path("a_new_library.sh"))
        for count in range(1, len(suites) + 1):
            groups = partition(suites, count)
            self.assertEqual(len(groups), count)
            self.assertTrue(all(groups))
            self.assertCountEqual([suite for group in groups for suite in group], suites)
            self.assertEqual(groups, partition(suites[::-1], count))

    def test_heavy_suites_go_first_on_different_runners(self):
        suites = [Path(f"{name}.sh") for name in ("grid", "lis", "matrix", "rolling_hash")]
        groups = partition(suites, 3)
        self.assertEqual([group[0].stem for group in groups], ["lis", "rolling_hash", "matrix"])

    def test_empty_shards_rejected(self):
        for count in (0, 2):
            with self.assertRaises(ValueError):
                partition([Path("single.sh")], count)
        with self.assertRaises(ValueError):
            partition([], 1)

    @unittest.skipIf(os.name == "nt", "requires POSIX Bash")
    def test_strict_shells_private_temp_and_failure_propagation(self):
        runner = Path(__file__).with_name("regression_shards.py").resolve()
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            folder = root / ".github/ci/regression"
            folder.mkdir(parents=True)
            for name in ("a", "b"):
                (folder / f"{name}.sh").write_text(
                    f'echo "$RUNNER_TEMP" > {name}.txt\ntest "$TMPDIR" = "$RUNNER_TEMP"\n'
                )

            def run(index):
                return subprocess.run([sys.executable, runner, str(index), "1"],
                                      cwd=root, capture_output=True, text=True)

            self.assertNotEqual(run(-1).returncode, 0)
            self.assertNotEqual(run(1).returncode, 0)
            result = run(0)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertNotEqual((root / "a.txt").read_text(), (root / "b.txt").read_text())
            (folder / "broken.sh").write_text("false | true\necho unreachable\n")
            result = run(0)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("broken.sh::Regression failed", result.stdout)
            self.assertNotIn("unreachable", result.stdout)
            self.assertEqual(result.stdout.count("::endgroup::"), 3)


if __name__ == "__main__":
    unittest.main()
