import os
import re
from html.parser import HTMLParser
from itertools import zip_longest
from pathlib import Path

import yaml


INLINE_MATH = re.compile(r"(?<![\\$])\$([^\n$]+)\$(?!\$)")
INVISIBLE_TAGS = {"code", "pre", "script", "style"}


class ReferenceHTML(HTMLParser):
    def __init__(self):
        super().__init__()
        self.formulas = []
        self.tables = []
        self.links = set()
        self.code_blocks = 0
        self.invisible_depth = 0
        self.table = None

    def handle_starttag(self, tag, attrs):
        if tag in INVISIBLE_TAGS:
            self.invisible_depth += 1
        if tag == "pre":
            self.code_blocks += 1
        if tag == "table":
            self.table = []
            self.tables.append(self.table)
        if self.table is not None:
            if tag == "tr":
                self.table.append(0)
            if tag in {"td", "th"}:
                self.table[-1] += 1
        if tag == "a":
            self.links.add(dict(attrs).get("href"))

    def handle_endtag(self, tag):
        if tag in INVISIBLE_TAGS:
            self.invisible_depth -= 1
        if tag == "table":
            self.table = None

    def handle_data(self, data):
        if not self.invisible_depth:
            self.formulas.extend(INLINE_MATH.findall(data))


def check_page(doc, body, html, source_url):
    page = ReferenceHTML()
    page.feed(html)
    page.close()
    # Ignore C++ examples and inline code when checking the authored Markdown.
    sections = re.split(r"(?m)^```[^\n]*$", body)
    examples = len(sections) // 2
    prose = re.sub(r"`+[^`\n]+`+", "", "\n".join(sections[::2]))
    expected_formulas = INLINE_MATH.findall(prose)
    for expected, actual in zip_longest(expected_formulas, page.formulas):
        if expected != actual:
            raise ValueError(f"{doc}: expected formula {expected!r}, rendered {actual!r}")

    expected_tables = []
    for block in re.findall(r"(?m)(?:^\|[^\n]*\|$\n?)+", prose):
        rows = [row.strip()[1:-1] for row in block.splitlines()]
        # The second line is the Markdown delimiter, so it has no HTML row.
        expected_tables.append([len(re.split(r"(?<!\\)\|", row)) for row in rows[:1] + rows[2:]])
    if expected_tables != page.tables:
        raise ValueError(f"{doc}: expected table rows {expected_tables}, rendered {page.tables}")
    # verification-helper also emits the source and bundled source as code blocks.
    if page.code_blocks != examples + 2:
        raise ValueError(f"{doc}: expected {examples} code examples and two source blocks")
    expected_links = set(re.findall(r"\]\((https?://[^\s)]+)\)", prose)) | {source_url}
    if missing := expected_links - page.links:
        raise ValueError(f"{doc}: missing links {sorted(missing)}")
    return len(expected_formulas)


def main():
    docs = sorted(Path("docs").rglob("*.md"))
    generated = Path(".verify-helper/markdown")
    site = Path("_site")
    revision = os.environ["GITHUB_SHA"]
    source_url = f"{os.environ['GITHUB_SERVER_URL']}/{os.environ['GITHUB_REPOSITORY']}/blob/{revision}"
    if not docs or not (site / "index.html").is_file():
        raise SystemExit("The reference or its rendered index is missing.")

    total_formulas = 0
    errors = []
    for doc in docs:
        _, header, body = doc.read_text(encoding="utf-8").split("---\n", 2)
        target = yaml.safe_load(header)["documentation_of"].removeprefix("//")
        generated_page = generated / f"{target}.md"
        html = site / f"{target}.html"
        if not generated_page.is_file() or not html.is_file():
            raise SystemExit(f"No generated reference for {doc}: {target}")
        if not body.strip() or body.strip() not in generated_page.read_text(encoding="utf-8"):
            raise SystemExit(f"The generated reference omits the content of {doc}.")
        try:
            total_formulas += check_page(doc, body, html.read_text(encoding="utf-8"), f"{source_url}/{target}")
        except ValueError as error:
            errors.append(str(error))

    if errors:
        raise SystemExit("\n".join(errors))
    if (site / "source-revision.txt").read_text(encoding="ascii").strip() != revision:
        raise SystemExit("The rendered source revision does not match this build.")
    print(f"Checked {len(docs)} rendered reference pages and {total_formulas} inline formulas.")


if __name__ == "__main__":
    main()
