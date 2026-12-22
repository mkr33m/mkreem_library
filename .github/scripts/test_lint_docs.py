"""Exercise the trusted Markdown preflight against staged blobs and real failures."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from lint_docs import lint, SITE

HEADER = "---\ntitle: Example\ndocumentation_of: //Math/detail/sample.hpp\n---\n"
FILES = {"Math/detail/sample.hpp", "Math/test.hpp"}


class MarkdownTest(unittest.TestCase):
    def test_relative_links_and_code(self):
        body = (
            "[target](../test.hpp.html#anchor) [same](" + SITE + "Math/test.hpp.html)\n"
            "[external](https://example.org/README.md) `[inline](docs/note.md)`\n"
            "```cpp\nint a[][2] = { {1, 2}, {3, 4} };\n// [in code](bad.md)\n```\n"
            "{% raw %}{{1,2}}{% endraw %}\n"
        )
        self.assertEqual(list(lint(HEADER + body, FILES)), [])
        quoted = HEADER.replace("//Math/detail/sample.hpp", "'//Math/detail/sample.hpp' # note")
        self.assertEqual(list(lint(quoted + body, FILES)), [])

    def test_front_matter(self):
        for bad in ("", "---\n", HEADER.replace("//", ""), HEADER.replace("Math", "math"),
                    HEADER.replace("title:", "documentation_of:")):
            with self.subTest(bad=bad):
                self.assertTrue(list(lint(bad + "body\n", FILES)))
        self.assertTrue(list(lint(HEADER, FILES)))

    def test_batch_diagnostics(self):
        body = (
            "[case](../Test.hpp.html)\n[wrong](docs/A.md)\ntrailing whitespace  \n"
            "```cpp\nint a[][2] = {{1000000000000LL, 5}, {1, 2}};\n```\n\n"
        )
        self.assertEqual(sorted(n for n, _ in lint(HEADER + body, FILES)), [5, 6, 7, 9, 11])
        for broken in ("```cpp", "{% raw %}", "{% endraw %}", "{% comment %}"):
            self.assertTrue(list(lint(HEADER + broken, FILES)))

    def test_index_only_and_escaped_summary(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            summary = root / "summary"
            source = root / "Math/detail/sample.hpp"
            source.parent.mkdir(parents=True)
            source.touch()
            page = root / "docs/sub/issue[1].md"
            page.parent.mkdir(parents=True)
            page.write_text(HEADER + "ok\n", encoding="utf-8")
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            command = [sys.executable, "-I", str(Path(__file__).resolve().with_name("lint_docs.py"))]

            def run():
                return subprocess.run(command, cwd=root, capture_output=True, text=True,
                                      env=dict(os.environ, GITHUB_STEP_SUMMARY=str(summary)))

            subprocess.run(["git", "add", "."], cwd=root, check=True)
            page.write_text(HEADER + "::error::untrusted  \n", encoding="utf-8")
            self.assertEqual(run().returncode, 0)
            (page.parent / "bad.md").write_bytes(b"\xff")
            subprocess.run(["git", "add", "docs"], cwd=root, check=True)
            page.write_text(HEADER + "repaired but not staged\n", encoding="utf-8")
            result = run()
            self.assertEqual(result.returncode, 1, result)
            for report in [result.stdout, summary.read_text(encoding="utf-8")]:
                self.assertIn("docs/sub/issue%5B1%5D.md:5: trailing whitespace", report)
                self.assertIn("docs/sub/bad.md:1: expected UTF-8", report)
                self.assertNotIn("::error::untrusted", report)


if __name__ == "__main__":
    unittest.main()
