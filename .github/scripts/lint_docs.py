"""Preflight the staged Markdown patch after check_docs_diff.py, without executing PR code."""

import json
import os
from pathlib import Path
import re
import subprocess
from urllib.parse import quote, unquote, urljoin, urlsplit

SITE = "https://mkr33m.github.io/mkreem_library/"
PROJECT = urlsplit(SITE)
SOURCE = re.compile(r"""documentation_of:[ \t]+(['"]?)//([^'"]+?)\1(?:[ \t]+#.*)?""")
LINK = re.compile(r"(?<!!)\]\(\s*<?([^\s)>]+)")
LIQUID = re.compile(r"{{|{%-?\s*(endraw|raw|endcomment|comment)\s*-?%}")


def link_error(url, source, files):
    # Relative links resolve under the rendered source path, not under docs/.
    try:
        target = urlsplit(urljoin(SITE + source + ".html", url))
    except ValueError:
        return "malformed Markdown link"
    if target.netloc != PROJECT.netloc:
        return
    path = unquote(target.path)
    if path.endswith(".md"):
        return "link to the published HTML page instead of Markdown"
    if path.removesuffix(".html").endswith((".hpp", ".cpp", ".cc", ".h")):
        relative = path.removeprefix(PROJECT.path).removesuffix(".html")
        if not path.startswith(PROJECT.path) or relative not in files:
            return "missing or miscapitalized reference link"


def lint(text, files):
    lines = text.splitlines()
    source = ""
    start = 0
    if lines[:1] != ["---"] or "---" not in lines[1:]:
        yield 1, "missing or unclosed front matter"
    else:
        end = lines.index("---", 1)
        start = end + 1
        targets = [i for i in range(1, end) if lines[i].startswith("documentation_of:")]
        if len(targets) != 1 or not (match := SOURCE.fullmatch(lines[targets[0]].rstrip())):
            yield 1, "expected exactly one documentation_of: //path/to/source"
        else:
            source = match[2]
            if source not in files:
                yield targets[0] + 1, "documentation_of must match a tracked file (case-sensitive)"
    if not any(line.strip() for line in lines[start:]):
        yield start + 1, "empty Markdown body"
    if lines and not lines[-1].strip():
        yield len(lines), "blank line at end of file"

    fence = raw = None
    for n, line in enumerate(lines, 1):
        if line.endswith((" ", "\t")):
            yield n, "trailing whitespace"
        if n <= start:
            continue
        # Liquid expands before Markdown, even inside C++ examples.
        for token in LIQUID.finditer(line):
            if raw:
                if token[1] == "end" + raw[0]:
                    raw = None
            elif token[1] in ("raw", "comment"):
                raw = token[1], n
            elif token[1]:
                yield n, "unexpected Liquid end tag"
            else:
                yield n, "Liquid interpolation (separate adjacent opening braces in code)"
                break
        if fence:
            marker, _ = fence
            if line.strip().startswith(marker) and not line.strip().strip(marker[0]):
                fence = None
        elif opener := re.match(r"^ {0,3}(`{3,}|~{3,})", line):
            fence = opener[1], n
        elif source and "](" in line:
            for url in LINK.findall(re.sub(r"`[^`]*`", "", line)):
                if error := link_error(url, source, files):
                    yield n, error
    if fence:
        yield fence[1], "unclosed code fence"
    if raw:
        yield raw[1], "unclosed Liquid raw or comment block"


def git(*args):
    return subprocess.check_output(["git", *args])


def main():
    files = {}
    for entry in git("ls-files", "--stage", "-z").split(b"\0")[:-1]:
        metadata, path = entry.split(b"\t", 1)
        mode, oid, stage = metadata.split()
        if mode in (b"100644", b"100755") and stage == b"0":
            files[path.decode("utf-8")] = oid.decode("ascii")

    changed = git("diff", "--cached", "--name-only", "--no-renames", "--diff-filter=AM",
                  "-z", "--", "docs/*.md").decode("utf-8").split("\0")[:-1]
    findings = []
    for path in changed:
        try:
            text = git("cat-file", "blob", files[path]).decode("utf-8")
            issues = lint(text, files)
        except KeyError:
            issues = [(1, "expected a regular file in the Git index")]
        except UnicodeDecodeError:
            issues = [(1, "expected UTF-8 Markdown")]
        # Never echo untrusted source or raw filenames to workflow commands or Markdown.
        findings.extend(dict(path=path, line=n, message=reason) for n, reason in issues)
    errors = [f"{quote(item['path'])}:{item['line']}: {item['message']}" for item in findings]
    print(f"Checked {len(changed)} staged pages, found {len(errors)} issues.")
    if errors:
        if destination := os.getenv("DOCS_DIAGNOSTICS"):
            Path(destination).write_text(json.dumps({"head": os.environ["HEAD_SHA"], "findings": findings}),
                                         encoding="utf-8")
        report = "\n".join(errors)
        if len(report) > 60000:
            report = report[:60000] + "\n(output truncated)"
        print(report)
        if summary := os.getenv("GITHUB_STEP_SUMMARY"):
            with Path(summary).open("a", encoding="utf-8") as out:
                out.write(f"### Markdown checks ({len(errors)} issues)\n\n~~~text\n{report}\n~~~\n")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
