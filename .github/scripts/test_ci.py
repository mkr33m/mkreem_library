"""Exercise the actual merge and deployment checks without GitHub credentials."""

import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import unittest

import yaml


def jobs(workflow):
    path = Path(f".github/workflows/{workflow}.yml")
    return yaml.load(path.read_text(encoding="utf-8"), Loader=yaml.BaseLoader)["jobs"]


class WorkflowTest(unittest.TestCase):
    def test_branch_rule_and_gate(self):
        required = jobs("verify")["required"]
        rules = json.loads(Path(".github/rulesets/main.json").read_text(encoding="utf-8"))
        checks = next(r["parameters"] for r in rules["rules"] if r["type"] == "required_status_checks")
        self.assertTrue(checks["strict_required_status_checks_policy"])
        self.assertEqual([c["context"] for c in checks["required_status_checks"]], [required["name"]])
        self.assertEqual(required["if"], "always()")
        self.assertEqual(set(required["needs"]), {"regression", "plan", "verify", "build"})

        def check(inline, **changes):
            values = {"regression.result": "success", "plan.result": "success",
                      "plan.outputs.inline": inline,
                      "plan.outputs.rendered": "success" if inline == "true" else "skipped",
                      "verify.result": "skipped" if inline == "true" else "success",
                      "build.result": "skipped" if inline == "true" else "success"}
            script = required["steps"][0]["run"]
            for key, value in {**values, **changes}.items():
                script = script.replace("${{ needs." + key + " }}", value)
            return subprocess.run(["bash", "-euc", script], env={}).returncode

        self.assertNotEqual(check(""), 0)
        for mode in ("true", "false"):
            self.assertEqual(check(mode), 0)
            for key in ("regression.result", "plan.result", "plan.outputs.rendered", "verify.result", "build.result"):
                expected = "success"
                if key in {"verify.result", "build.result"} and mode == "true":
                    expected = "skipped"
                if key == "plan.outputs.rendered" and mode == "false":
                    expected = "skipped"
                for result in ("", "success", "failure", "skipped", "cancelled"):
                    if result != expected:
                        with self.subTest(mode=mode, key=key, result=result):
                            self.assertNotEqual(check(mode, **{key: result}), 0)

    def test_one_or_many_workers_use_the_same_reference_checks(self):
        workflow = jobs("verify")
        self.assertEqual(workflow["verify"]["if"], "needs.plan.outputs.inline == 'false'")
        self.assertEqual(workflow["plan"]["steps"][-1]["if"], "steps.plan.outputs.inline == 'true'")
        for job in ("plan", "build"):
            self.assertEqual(workflow[job]["steps"][-1]["uses"], "./.github/actions/build-reference")
        self.assertEqual(workflow["publish"]["needs"], "required")
        self.assertIn("needs.required.result == 'success'", workflow["publish"]["if"])
        action = yaml.load(Path(".github/actions/build-reference/action.yml").read_text(encoding="utf-8"),
                           Loader=yaml.BaseLoader)
        steps = action["runs"]["steps"]
        self.assertIn("verify_shards.py collect", steps[0]["run"])
        self.assertIn("fast_docs.py", steps[1]["run"])
        self.assertEqual(steps[2]["uses"], "actions/jekyll-build-pages@v1")
        self.assertIn("run.sh rendered", steps[3]["run"])
        self.assertIn("upload-pages-artifact", steps[-1]["uses"])

    def test_parallel_matrix_and_main_only_cache(self):
        workflow = jobs("verify")
        regression = workflow["regression"]
        indices = list(map(int, regression["strategy"]["matrix"]["shard"]))
        self.assertEqual(indices, list(range(len(indices))))
        self.assertIn("${{ matrix.shard }} ${{ strategy.job-total }}", regression["steps"][-1]["run"])
        self.assertEqual(workflow["verify"]["needs"], "plan")
        self.assertEqual(workflow["build"]["needs"], "verify")
        saves = [(name, step.get("if")) for name, job in workflow.items() for step in job.get("steps", [])
                 if step.get("uses", "").startswith("actions/cache/save@")]
        self.assertEqual(saves, [("required", "github.event_name == 'push'")])

    def test_claude_sparse_checkout_and_prompt(self):
        workflow = jobs("claude")
        draft = workflow["draft"]["steps"]
        publish = workflow["publish"]["steps"]
        review = draft[1]["with"]
        self.assertEqual(review["sparse-checkout"], publish[1]["with"]["sparse-checkout"])
        self.assertEqual(publish[0]["with"]["sparse-checkout"], "/.github/scripts/check_docs_diff.py")
        for step in [draft[1], *publish[:2]]:
            self.assertEqual(step["with"]["sparse-checkout-cone-mode"], "false")
            self.assertEqual(step["with"]["persist-credentials"], "false")
        script = next(step["run"] for step in draft if step.get("name") == "Prepare prompt")
        with TemporaryDirectory() as tmp:
            root = Path(tmp)

            def git(*args, stdin=None):
                return subprocess.check_output(["git", *args], text=True, cwd=root, input=stdin).strip()

            git("init", "-q")
            git("config", "user.email", "test@example.invalid")
            git("config", "user.name", "Documentation test")
            for path in ["CLAUDE.md", "docs/sample.md", ".github/scripts/check_docs_diff.py",
                         "Graph/test.hpp", "Graph/zzz", "ac-library/atcoder/zzz"]:
                (root / path).parent.mkdir(parents=True, exist_ok=True)
                (root / path).write_text("sample\n")
            (root / ".github/scripts/docs_context.py").write_bytes(Path(".github/scripts/docs_context.py").read_bytes())
            (root / "docs/sample.md").write_text("---\ndocumentation_of: //Graph/test.hpp\n---\n")
            (root / "tests/verify").mkdir(parents=True)
            (root / "tests/verify/sample.test.cpp").write_text('#include "../../Graph/test.hpp"\n')
            git("add", "-A")
            git("commit", "-qm", "base")
            base = git("rev-parse", "HEAD")
            (root / "Graph/test.hpp").write_text("changed\n")
            git("commit", "-qam", "change")
            git("sparse-checkout", "set", "--no-cone", "--stdin", stdin=review["sparse-checkout"])
            self.assertTrue((root / "Graph/test.hpp").exists())
            self.assertTrue((root / "docs/sample.md").exists())
            self.assertFalse((root / "Graph/zzz").exists())
            self.assertFalse((root / "ac-library/atcoder/zzz").exists())
            subprocess.run(["bash", "-euc", script], check=True, cwd=root, env=dict(
                PATH=os.environ["PATH"], BASE=base, REQUEST="@claude docs\nReview sample", RUNNER_TEMP=tmp,
            ))
            prompt = (root / "claude-docs-prompt.txt").read_text()
            self.assertIn("Graph/test.hpp", prompt)
            self.assertIn("Review sample", prompt)
            self.assertIn("tests/verify/sample.test.cpp", prompt)
            self.assertIn("docs/sample.md", prompt)
            (root / "docs_context.py").unlink()
            (root / "claude-docs-prompt.txt").unlink()
            (root / "docs/sample.md").write_text("edited\n")
            git("add", "-A")
            self.assertEqual(git("diff", "--cached", "--name-only"), "docs/sample.md")

    def test_old_deployment_and_api_failure(self):
        steps = jobs("publish")["deploy"]["steps"]
        self.assertEqual(steps[0]["id"], "check")
        self.assertEqual(steps[1]["if"], "steps.check.outputs.publish == 'true'")
        self.assertTrue(steps[1]["uses"].startswith("actions/deploy-pages@"))
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "output"
            for response, expected in (("echo current", True), ("echo newer", False), ("return 1", False)):
                with self.subTest(response=response):
                    output.write_text("")
                    script = "gh() { " + response + "; }\n" + steps[0]["run"]
                    result = subprocess.run(["bash", "-euc", script], env=dict(
                        GITHUB_SHA="current", GITHUB_REPOSITORY="owner/repo",
                        GITHUB_OUTPUT=str(output), GITHUB_STEP_SUMMARY=str(Path(tmp) / "summary"),
                    ))
                    self.assertEqual(result.returncode == 0, response != "return 1")
                    self.assertEqual(output.read_text().strip() == "publish=true", expected)


if __name__ == "__main__":
    unittest.main()
