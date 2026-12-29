"""Regression tests for gen.py in an isolated library tree."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


class IncludeGeneratorTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.cwd = Path(self.tmp.name)
        self.root = self.cwd / "library"
        self.root.mkdir()
        shutil.copyfile(ROOT / "gen.py", self.root / "gen.py")
        for path in (
            "Algorithm/Doubling.hpp",
            "DataStructure/UnionFind.hpp",
            "String/RollingHash.hpp",
            "String/detail/private.hpp",
            "tests/helper.hpp",
            "benchmarks/helper.hpp",
            ".hidden/helper.hpp",
        ):
            self.write(path, "")
        self.write("default_libraries.txt", "DataStructure/UnionFind.hpp\n")

    def write(self, path, content):
        file = self.root / path
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(content, encoding="utf-8")

    def read(self, path):
        return (self.root / path).read_text(encoding="utf-8")

    def cli(self, *args, success=True):
        result = subprocess.run(
            [sys.executable, str(self.root / "gen.py"), *args],
            cwd=self.cwd, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode == 0, success, result.stderr)
        return result

    def includes(self, name):
        return [
            line.split('"')[1] for line in self.read(name).splitlines()
            if line.startswith("#include ")
        ]

    def snapshot(self):
        return tuple(self.read(name) for name in (
            "default_libraries.txt", "default_includes.hpp", "all_includes.hpp"
        ))

    def test_generate_and_discover(self):
        self.cli()
        self.assertEqual(self.includes("default_includes.hpp"), ["DataStructure/UnionFind.hpp"])
        self.assertEqual(self.includes("all_includes.hpp"), [
            "Algorithm/Doubling.hpp", "DataStructure/UnionFind.hpp", "String/RollingHash.hpp"
        ])
        self.cli()
        self.cli("check")
        self.assertFalse((self.cwd / "all_includes.hpp").exists())
        self.write("Math/Matrix.hpp", "")
        self.cli("check", success=False)
        self.cli()
        self.assertIn("Math/Matrix.hpp", self.includes("all_includes.hpp"))
        self.assertNotIn("Math/Matrix.hpp", self.includes("default_includes.hpp"))

    @unittest.skipUnless(shutil.which("git"), "requires git merge-file")
    def test_parallel_additions(self):
        def generate_as(name):
            self.cli()
            shutil.copyfile(self.root / "all_includes.hpp", self.cwd / name)

        generate_as("base")
        first = "Algorithm/Sort.hpp"
        self.write(first, "")
        generate_as("left")
        (self.root / first).unlink()

        for second, conflict in (("DataStructure/Heap.hpp", False), ("Algorithm/Tree.hpp", True)):
            with self.subTest(second=second):
                self.write(second, "")
                generate_as("right")
                result = subprocess.run(
                    ["git", "merge-file", "-p", "left", "base", "right"],
                    cwd=self.cwd, capture_output=True, text=True,
                )
                self.assertEqual(result.returncode, int(conflict), result.stderr)
                self.write(first, "")
                self.write("all_includes.hpp", result.stdout)
                if conflict:
                    self.cli("check", success=False)
                    self.cli()
                self.cli("check")
                self.assertIn(first, self.includes("all_includes.hpp"))
                self.assertIn(second, self.includes("all_includes.hpp"))
                (self.root / first).unlink()
                (self.root / second).unlink()

    def test_add_remove_list_search(self):
        self.cli("add", "RollingHash", "Algorithm/Doubling.hpp")
        self.assertEqual(self.cli("list").stdout.splitlines(), [
            "Algorithm/Doubling.hpp", "DataStructure/UnionFind.hpp", "String/RollingHash.hpp"
        ])
        self.assertEqual(self.cli("search", "rolling").stdout, "String/RollingHash.hpp\n")
        before = self.snapshot()
        self.cli("add", "RollingHash.hpp", "String/RollingHash")
        self.assertEqual(self.snapshot(), before)
        self.cli("remove", "Doubling", r"String\RollingHash.hpp")
        self.assertEqual(self.includes("default_includes.hpp"), ["DataStructure/UnionFind.hpp"])
        self.assertIn("String/RollingHash.hpp", self.includes("all_includes.hpp"))
        self.cli("remove", "UnionFind")
        self.assertEqual(self.cli("list").stdout, "")
        self.assertEqual(self.includes("default_includes.hpp"), [])
        self.cli("check")

    def test_fast_input_is_opt_in(self):
        path = "Others/FastInput.hpp"
        self.write(path, "")
        self.cli()
        self.assertEqual(self.cli("search", "FastInput").stdout.strip(), path)
        self.assertNotIn(path, self.includes("all_includes.hpp"))
        self.assertNotIn(path, self.includes("default_includes.hpp"))
        self.cli("add", "FastInput")
        self.assertIn(path, self.includes("default_includes.hpp"))
        self.assertNotIn(path, self.includes("all_includes.hpp"))
        self.cli("check")

    def test_ambiguous_unknown_and_excluded(self):
        self.write("Others/RollingHash.hpp", "")
        self.cli()
        before = self.snapshot()
        result = self.cli("add", "RollingHash", success=False)
        self.assertIn("Others/RollingHash.hpp", result.stderr)
        self.assertIn("String/RollingHash.hpp", result.stderr)
        for names in (
            ("Doubling", "Nonexistent"), ("default_includes",), ("all_includes",),
            ("private",), ("tests/helper.hpp",), ("../RollingHash.hpp",),
        ):
            self.cli("add", *names, success=False)
            self.assertEqual(self.snapshot(), before)
        self.cli("add", "String/RollingHash")
        self.assertIn("String/RollingHash.hpp", self.includes("default_includes.hpp"))
        self.assertNotIn("Others/RollingHash.hpp", self.includes("default_includes.hpp"))

    def test_invalid_manifest_and_stale_headers(self):
        self.cli()
        self.write("default_libraries.txt", "Missing.hpp\n")
        before = self.snapshot()
        self.cli(success=False)
        self.assertEqual(self.snapshot(), before)
        self.write("default_libraries.txt", "# comment\n\nDataStructure/UnionFind.hpp\n")
        self.write("default_includes.hpp", "// manually edited\n")
        before = self.snapshot()
        self.cli("check", success=False)
        self.assertEqual(self.snapshot(), before)
        self.cli()
        self.cli("check")


if __name__ == "__main__":
    unittest.main()
