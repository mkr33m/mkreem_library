"""Exercise planning and publication with real Git trees and no credentials."""

from contextlib import chdir
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import unittest

from docs_plan import apply_patches, plan

SCRIPTS = Path(__file__).resolve().parent


def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()


class DocsPlanTest(unittest.TestCase):
    def setUp(self):
        self.tmp = TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.enterContext(chdir(self.tmp.name))
        git("init", "-q")
        git("config", "user.email", "test@example.invalid")
        git("config", "user.name", "Docs test")
        git("config", "core.autocrlf", "false")
        policy = Path(".github/scripts")
        policy.mkdir(parents=True)
        for script in ("check_docs_diff.py", "lint_docs.py", "docs_plan.py", "docs_context.py"):
            shutil.copyfile(SCRIPTS / script, policy / script)
        Path("docs").mkdir()
        Path("String").mkdir()
        Path("String/A.hpp").write_text("A\n")
        Path("docs/Original.md").write_text("---\ndocumentation_of: //String/A.hpp\n---\n")
        self.commit()
        self.base = git("rev-parse", "HEAD")
        Path("String/A.hpp").write_text("AA\n")
        Path("String/B.hpp").write_text("B\n")
        Path("all_includes.hpp").write_text("changed\n")
        self.commit()

    def commit(self):
        git("add", "-A")
        git("commit", "-qm", "sample")

    def groups(self, request="@claude docs"):
        return [json.loads(w["paths"]) for w in plan(self.base, request)["include"]]

    def test_auto_and_fallback(self):
        self.assertEqual(self.groups(), [["docs/Original.md"], ["docs/B.md"]])
        for request in ["@claude docs serial", "@claude docs\nFix docs/C.md",
                        "@claude docs\nOnly docs/Original.md", "@claude docs update these"]:
            self.assertEqual(self.groups(request), [[]])
        Path("String/A.hpp").unlink()
        self.commit()
        self.assertEqual(self.groups(), [[]])

    def test_no_automatic_split_on_follow_up(self):
        Path("docs/B.md").write_text("---\ndocumentation_of: //String/B.hpp\n---\n")
        self.commit()
        self.assertEqual(self.groups(), [[]])

    def test_explicit_targets(self):
        prefix = "@claude docs parallel "
        pages = [f"docs/{i}.md" for i in range(7)]
        groups = self.groups(prefix + " ".join(pages))
        self.assertEqual(len(groups), 4)
        self.assertCountEqual(sum(groups, []), pages)
        for invalid in ["docs/A.md", "docs/A.md docs/A.md", "docs/A.md docs/../B.md",
                        "docs/A.md B.md", "docs/A.md docs/.hidden.md", "docs/A.md tests/t.cpp"]:
            with self.assertRaises(ValueError):
                self.groups(prefix + invalid)

    def test_effort_defaults_and_overrides(self):
        def levels(command):
            return [w["effort"] for w in plan(self.base, "@claude docs" + command)["include"]]

        self.assertEqual(levels(""), ["high", "high"])
        self.assertEqual(levels(" effort=xhigh"), ["xhigh", "xhigh"])
        self.assertEqual(levels(" serial\nReview docs/Imos.md and docs/lcp_array.md"), ["xhigh"])
        self.assertEqual(levels(" serial\nCheck std::max and effort=max in docs/A.md"), ["high"])
        self.assertEqual(levels(" serial effort=medium\nFix docs/WaveletMatrix.md"), ["medium"])
        self.assertEqual(levels(" parallel docs/Imos.md docs/B.md docs/Segtree2D.md"),
                         ["medium", "high", "xhigh"])
        self.assertEqual(levels(" parallel effort=medium docs/Segtree2D.md docs/B.md:max"),
                         ["medium", "max"])
        Path("String/WaveletMatrix.hpp").write_text("source\n")
        self.commit()
        self.assertEqual(levels(""), ["high", "high", "xhigh"])
        self.assertEqual(levels(" serial"), ["xhigh"])

    def test_effort_grouping(self):
        pages = {"docs/A.md": "medium", "docs/B.md": "xhigh", "docs/C.md": "max",
                 "docs/D.md": "high", "docs/E.md": "medium", "docs/F.md": "high"}
        command = "@claude docs parallel " + " ".join(f"{p}:{e}" for p, e in pages.items())
        workers = plan(self.base, command)["include"]
        self.assertEqual([w["slot"] for w in workers], [0, 1, 2, 3])
        assigned = [(p, w["effort"]) for w in workers for p in json.loads(w["paths"])]
        self.assertCountEqual(assigned, pages.items())

    def test_reject_bad_effort(self):
        for command in ["effort=low", "serial effort=", "serial effort=high --tools",
                        "effort=max effort=medium", "parallel docs/A.md:high docs/A.md:medium",
                        "parallel docs/A.md:xhigh:low docs/B.md", "parallel docs/A.md: docs/B.md",
                        "parallel docs/A.md docs/B.md:--tools", "effort=high parallel docs/A.md docs/B.md"]:
            with self.subTest(command=command), self.assertRaises(ValueError):
                plan(self.base, "@claude docs " + command)

    def artifact(self, folder, name):
        folder.mkdir(parents=True)
        patch = folder / "claude-docs.patch"
        patch.touch()
        if name:
            with Path(name).open("a", newline="\n") as out:
                out.write("updated\n")
            git("add", name)
            patch.write_bytes(subprocess.check_output(["git", "diff", "--cached", "--binary"]))
            git("restore", "--source=HEAD", "--staged", "--worktree", name)
        return patch

    def test_publish(self):
        workers = plan(self.base, "@claude docs")["include"]
        root = Path("artifacts")
        self.artifact(root / "p0", "docs/Original.md")
        with self.assertRaises(ValueError):
            apply_patches(workers, root, "p")
        self.artifact(root / "p1", "docs/B.md")
        apply_patches(workers, root, "p")
        self.assertEqual(git("diff", "--cached", "--name-only"), "docs/B.md\ndocs/Original.md")

    def test_unassigned_or_overlapping(self):
        workers = plan(self.base, "@claude docs")["include"]
        root = Path("artifacts")
        self.artifact(root / "p0", None)
        self.artifact(root / "p1", "docs/Original.md")
        with self.assertRaisesRegex(ValueError, "overlapping"):
            apply_patches([workers[0], dict(workers[0], slot=1)], root, "p")
        with self.assertRaisesRegex(ValueError, "unassigned"):
            apply_patches(workers, root, "p")

    @unittest.skipUnless(os.name == "posix", "GitHub Actions runs these Bash steps on Linux")
    def test_workflow_steps(self):
        import yaml

        workflow = (SCRIPTS.parent / "workflows/claude.yml").read_text()
        jobs = yaml.load(workflow, Loader=yaml.BaseLoader)["jobs"]
        # Keep the fake runner's artifacts outside the tracked working tree.
        root = Path.cwd() / ".git" / "runner"
        shutil.copytree(".github/scripts", root / "policy/.github/scripts")
        env = dict(PATH=os.environ["PATH"], BASE=self.base, REQUEST="@claude docs parallel docs/Original.md:medium docs/B.md:xhigh\nReview both",
                   RUNNER_TEMP=str(root), GITHUB_OUTPUT=str(root / "outputs"),
                   GITHUB_STEP_SUMMARY=str(root / "summary"), HEAD_SHA=git("rev-parse", "HEAD"),
                   CONCLUSION="success", PREFIX="p", GITHUB_WORKSPACE=str(root))

        def run(job, step):
            script = next(s["run"] for s in jobs[job]["steps"] if s.get("id") == step)
            subprocess.run(["bash", "-euc", script], check=True, env=env)

        run("plan", "plan")
        outputs = dict(line.split("=", 1) for line in (root / "outputs").read_text().splitlines())
        self.assertEqual(outputs["parallel"], "true")
        env["WORKERS"] = outputs["workers"]
        workers = json.loads(env["WORKERS"])["include"]
        self.assertEqual([w["effort"] for w in workers], ["medium", "xhigh"])
        summary = (root / "summary").read_text()
        for worker in workers:
            env["WORKER_PATHS"] = worker["paths"]
            path, = json.loads(worker["paths"])
            self.assertIn(f"(`{worker['effort']}`) — `{path}`", summary)
            # Substitute only the model's edit. Package and combine real staged diffs.
            with Path(path).open("a") as out:
                if path == "docs/B.md":
                    out.write("---\ndocumentation_of: //String/B.hpp\n---\n")
                out.write("updated\n")
            run("draft", "patch")
            dest = root / "candidate" / f"p{worker['slot']}"
            dest.mkdir(parents=True)
            shutil.copyfile(root / "claude-docs.patch", dest / "claude-docs.patch")
            git("restore", "--source=HEAD", "--staged", "--worktree", path)
        run("publish", "combine")
        self.assertEqual(git("rev-parse", "HEAD^"), env["HEAD_SHA"])
        self.assertEqual(git("diff", "--name-only", "HEAD^", "HEAD"), "docs/B.md\ndocs/Original.md")

    def test_single_artifact(self):
        workers = plan(self.base, "@claude docs serial")["include"]
        self.artifact(Path("artifacts"), "docs/Original.md")
        apply_patches(workers, Path("artifacts"), "p")
        self.assertEqual(git("diff", "--cached", "--name-only"), "docs/Original.md")


if __name__ == "__main__":
    unittest.main()
