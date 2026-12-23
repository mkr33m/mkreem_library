"""Review the same head once, including failures from separate lint workers."""

import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest

from docs_plan import plan
from docs_review import combine, request

HEAD = "a" * 40
A = {"path": "docs/A.md", "line": 7, "message": "計算量を確認"}
B = {"path": "docs/B.md", "line": 3, "message": "戻り値を確認"}


class ReviewTest(unittest.TestCase):
    def test_group_by_head_and_page(self):
        report = {"head": HEAD, "findings": [B, A]}
        items = combine(HEAD, [report, {"head": HEAD, "findings": [A]}])
        text = request(HEAD, items)
        workers = plan(HEAD, text)["include"]
        self.assertEqual([json.loads(w["paths"]) for w in workers], [["docs/A.md"], ["docs/B.md"]])
        self.assertEqual([w["effort"] for w in workers], ["medium", "medium"])
        self.assertEqual(text.count(A["message"]), 1)
        self.assertEqual(text.count(B["message"]), 1)
        self.assertIn(HEAD, text)
        self.assertEqual(request(HEAD, combine(HEAD, [{"head": HEAD, "findings": []}])), "")
        single = request(HEAD, items[:1])
        self.assertTrue(single.startswith("@claude docs serial effort=medium\n"))
        self.assertEqual(plan(HEAD, single)["include"][0]["effort"], "medium")

    def test_stale_or_invalid(self):
        with self.assertRaises(ValueError):
            combine("b" * 40, [{"head": HEAD, "findings": [A]}])
        for key, value in [("path", "docs/../other.md"), ("path", "a.hpp"),
                           ("line", 0), ("message", ""), ("message", "a\nb")]:
            with self.assertRaises(ValueError):
                combine(HEAD, [{"head": HEAD, "findings": [{**A, key: value}]}])

    def test_staged_failures_combined(self):
        scripts = Path(__file__).resolve().parent
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            (root / "docs").mkdir()
            reports = []
            for name in ("A", "B"):
                source = root / "docs" / f"{name}.md"
                source.write_text("---\ndocumentation_of: //missing.hpp\n---\nbad  \n")
                subprocess.run(["git", "add", "docs"], cwd=root, check=True)
                reports.append(root / f"{name}.json")
                result = subprocess.run([sys.executable, "-I", scripts / "lint_docs.py"],
                                        env=dict(os.environ, DOCS_DIAGNOSTICS=str(reports[-1]),
                                                 HEAD_SHA=HEAD, GITHUB_STEP_SUMMARY=str(root / "local")),
                                        cwd=root, capture_output=True)
                self.assertEqual(result.returncode, 1)
                self.assertEqual(json.loads(reports[-1].read_text())["head"], HEAD)
            summary = root / "summary"
            subprocess.run([sys.executable, "-I", scripts / "docs_review.py", "--head", HEAD,
                            "--summary", summary, *reports], cwd=root, check=True)
            report = summary.read_text(encoding="utf-8")
            self.assertEqual(report.count("trailing whitespace"), 2)
            self.assertEqual(report.count("documentation_of"), 2)
            self.assertIn(HEAD, report)

    @unittest.skipUnless(os.name == "posix", "run the Actions Bash step on Linux")
    def test_failure_summary_workflow(self):
        import yaml

        workflow = Path(".github/workflows/claude.yml").read_text()
        jobs = yaml.load(workflow, Loader=yaml.BaseLoader)["jobs"]
        self.assertIn("failure()", jobs["findings"]["if"])
        self.assertNotIn("findings", jobs["publish"]["needs"])
        draft = jobs["draft"]["steps"]
        checks = next(s for s in draft if s.get("id") == "patch")
        self.assertTrue(checks["env"]["DOCS_DIAGNOSTICS"].endswith("/diagnostics.json"))
        upload = next(s for s in draft if "failure()" in s.get("if", ""))
        self.assertEqual(upload["with"]["path"], checks["env"]["DOCS_DIAGNOSTICS"])
        summary = jobs["findings"]["steps"]
        self.assertEqual(summary[1]["with"]["pattern"],
                         upload["with"]["name"].replace("${{ matrix.slot }}", "*"))
        with TemporaryDirectory() as tmp:
            path = Path(tmp)
            for i, issue in enumerate((A, B)):
                folder = path / "reports" / str(i)
                folder.mkdir(parents=True)
                (folder / "diagnostics.json").write_text(json.dumps({"head": HEAD, "findings": [issue]}))
            output = path / "summary"
            subprocess.run(["bash", "-euc", summary[-1]["run"]], check=True, env=dict(
                PATH=os.environ["PATH"], RUNNER_TEMP=tmp, HEAD_SHA=HEAD, GITHUB_STEP_SUMMARY=str(output)))
            body = output.read_text()
            for issue in (A, B):
                self.assertEqual(body.count(issue["message"]), 1)


if __name__ == "__main__":
    unittest.main()
