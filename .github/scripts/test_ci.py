"""Exercise the actual merge and deployment checks without GitHub credentials."""

import json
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

        def check(failed=None, result="success"):
            script = required["steps"][0]["run"]
            for job in required["needs"]:
                expression = "${{ needs." + job + ".result }}"
                script = script.replace(expression, result if job == failed else "success")
            return subprocess.run(["bash", "-euc", script], env={}).returncode

        self.assertEqual(check(), 0)
        for job in required["needs"]:
            for result in ("failure", "skipped", "cancelled"):
                with self.subTest(job=job, result=result):
                    self.assertNotEqual(check(job, result), 0)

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
