"""python -B tests/test_submission.py"""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))
from submission import bundle


class SubmissionTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name) / "repo"
        self.root.mkdir()

    def put(self, path, body):
        dest = self.root / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(body, encoding="utf-8")
        return dest

    def make(self, source):
        return bundle(self.put("example.cpp", source), self.root)

    def test_conditionals_and_guards(self):
        self.put("lib/a.hpp", """\
#ifndef MKREEM_A_HPP
#define MKREEM_A_HPP
#include "detail/b.hpp"
#define MKREEM_ADD(x) \\
    (mkreem_detail::f(x) + 1)
#endif // MKREEM_A_HPP
""")
        self.put("lib/detail/b.hpp", """\
/* Copyright 2026. SPDX-License-Identifier: MIT */
#pragma once
namespace mkreem_detail {
int f(int x) { return 2 * x; }
} // namespace mkreem_detail
""")
        src = self.put("verify/t.cpp", """\
// verification-helper: PROBLEM https://example.org
#line 10 "mkreem_library/example.cpp"
# 20 "mkr33m/test.cpp" 1
#if 0
#include "../lib/a.hpp"
#endif
# include "../lib/a.hpp" // keep this
#include "../lib/detail/b.hpp"
#include <iostream>
int main() { std::cout << MKREEM_ADD(10); }
""")
        result = bundle(src, self.root)
        self.assertIn("Copyright 2026. SPDX-License-Identifier: MIT", result)
        self.assertIn("// keep this", result)
        self.assertNotRegex(result, r"(?i)mkreem|mkr33m|verification-helper|#line|#pragma once")
        exe = self.root / "example.exe"
        subprocess.run(["g++", "-std=c++17", "-x", "c++", "-", "-o", str(exe)],
                       input=result.encode(), check=True)
        self.assertEqual(subprocess.check_output([str(exe)]), b"21")

    def test_literals_and_comments(self):
        source = r'''/* #include "dummy.hpp"
 #include "missing.hpp"
 */
auto text = R"sample(
#include "absent.hpp"
// verification-helper: PROBLEM keep
#line 99
)sample";
char q = '\'';
auto num = 1'000'000;
auto name = "#include \"absent.hpp\""; // #include "other.hpp"
'''
        self.assertEqual(self.make(source), source)

    def test_macro_and_continuation(self):
        self.put("a.hpp", "int a;")
        result = self.make('#inc\\\nlude "a.hpp"\n#define CAT(n) mkreem_var_##n\n')
        self.assertEqual(result, "int a;\n#define CAT(n) cp_var_##n\n")
        self.assertNotIn("int a;", self.make('// ignored \\\n#include "a.hpp"'))

    def test_refuse_leftovers_and_conflicts(self):
        for source in [
            'auto s = "MkReEm";', '/* Copyright mkr33m */',
            '// verification-helper: SPDX-License-Identifier: MKREEM_ABC',
            'int mkreem_x, cp_x;', 'int mkr33m_x, mkreem_x;',
            '#define MKREEM_GUARD 1\n#define CP_GUARD 0',
        ]:
            with self.subTest(source=source), self.assertRaises(ValueError):
                self.make(source)

    def test_deny_unsupported(self):
        self.put("loop.hpp", '#include "loop.hpp"')
        for source in [
            '#include "loop.hpp"', '#include HEADER', '#include_next "x.hpp"',
            '#if __has_include("x.hpp")', '#include <../other.h>',
            '#include "/abs/path.hpp"', '/* unclosed', '"unclosed',
            'auto s = R"(a\\\nb)";', '#pragma once',
        ]:
            with self.subTest(source=source), self.assertRaises(ValueError):
                self.make(source)

    def test_boundary(self):
        outside = self.put("../out.hpp", "int x;")
        with self.assertRaises(ValueError):
            bundle(outside, self.root)
        with self.assertRaises(ValueError):
            self.make('#include "../out.hpp"')
        self.put(".private/inner.hpp", "int x;")
        with self.assertRaises(ValueError):
            self.make('#include ".private/inner.hpp"')
        self.put("secret.txt", "secret")
        with self.assertRaises(ValueError):
            self.make('#include "secret.txt"')

    def test_symlink(self):
        target = self.put("../external.hpp", "int x;")
        try:
            (self.root / "local.hpp").symlink_to(target)
        except OSError:
            self.skipTest("symlink unavailable")
        with self.assertRaises(ValueError):
            self.make('#include "local.hpp"')

    def test_cli(self):
        tool = self.put("tools/submission.py", (TOOLS / "submission.py").read_text(encoding="utf-8"))
        self.put("verify.cpp", "int main() {}")
        cmd = [sys.executable, "-B", str(tool), "verify.cpp"]
        dest = self.root / "answer.cpp"
        subprocess.run(cmd + ["-o", str(dest)], check=True)
        self.assertEqual(dest.read_bytes(), subprocess.check_output(cmd))
        dest.write_bytes(b"keep")
        self.assertNotEqual(subprocess.run(cmd + ["-o", str(dest)], capture_output=True).returncode, 0)
        self.assertEqual(dest.read_bytes(), b"keep")


if __name__ == "__main__":
    unittest.main()
