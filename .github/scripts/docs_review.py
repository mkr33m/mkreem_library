"""Combine independent reviews of the same PR head into one owner request."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import quote


def combine(head, reports):
    if not re.fullmatch("[0-9a-f]{40}", head):
        raise ValueError("Expected the full reviewed PR head SHA")
    findings = set()
    for report in reports:
        if report["head"] != head:
            raise ValueError("Review is stale or refers to another PR head")
        for item in report["findings"]:
            path, line, message = item["path"], item["line"], item["message"].strip()
            if (not path.startswith("docs/") or not path.endswith(".md") or
                    any(not p or p.startswith(".") for p in path.split("/")) or
                    type(line) is not int or line < 1 or not message or len(message.splitlines()) != 1):
                raise ValueError("Expected a Markdown path, positive line number and single-line finding")
            findings.add((path, line, message))
    return sorted(findings)


def request(head, findings):
    if not findings:
        return ""
    pages = sorted({p for p, _, _ in findings})
    mode = "serial effort=medium"
    if len(pages) > 1 and all(re.fullmatch(r"docs/(?:[\w-]+/)*[\w-]+(?:\.[\w-]+)*\.md", p) for p in pages):
        mode = "parallel effort=medium " + " ".join(pages)
    lines = [f"@claude docs {mode}", f"レビュー対象 {head}", "",
             "以下を実装と照合し、担当ページの指摘をまとめて修正してください。", ""]
    lines.extend(f"- {quote(p)}:{n} {message}" for p, n, message in findings)
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reports", type=Path, nargs="+")
    parser.add_argument("--head", help="exact PR head, defaults to the local checkout")
    parser.add_argument("--summary", type=Path, help="append draft diagnostics to an Actions summary")
    args = parser.parse_args()
    head = args.head or subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    findings = combine(head, (json.loads(p.read_text(encoding="utf-8")) for p in args.reports))
    if not findings:
        return
    if args.summary:
        # A failing draft is never pushed. The full original scope must be retried.
        items = "\n".join(f"{quote(p)}:{n} {message}" for p, n, message in findings)
        with args.summary.open("a", encoding="utf-8") as out:
            out.write(f"### 文書の修正点（計 {len(findings)} 件）\n\n")
            out.write(f"対象 `{head}` の下書きは未反映です。元の依頼範囲に全担当分の指摘を加えて再依頼してください。\n\n")
            out.write("~~~text\n" + items.replace("~~~", "%7E%7E%7E")[:60000] + "\n~~~\n")
        return
    body = request(head, findings)
    if len(body) > 60000:
        sys.exit("Review is too large for one comment. Consolidate it before posting.")
    print(body)


if __name__ == "__main__":
    main()
