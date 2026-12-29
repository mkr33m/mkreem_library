from pathlib import Path, PurePosixPath
import argparse


ROOT = Path(__file__).resolve().parent
MANIFEST = "default_libraries.txt"
GENERATED = {"all_includes.hpp", "default_includes.hpp"}
EXCLUDED_DIRS = {"detail", "tests", "benchmarks"}


def discover_headers():
    paths = []
    for file in ROOT.rglob("*.hpp"):
        relative = file.relative_to(ROOT)
        if file.name in GENERATED or any(
            part in EXCLUDED_DIRS or part.startswith(".")
            for part in relative.parts[:-1]
        ):
            continue
        if file.is_file():
            paths.append(relative.as_posix())
    return sorted(paths)


def read_defaults(headers):
    registered = set()
    for line_no, line in enumerate(
        (ROOT / MANIFEST).read_text(encoding="utf-8").splitlines(), 1
    ):
        path = line.strip()
        if not path or path.startswith("#"):
            continue
        if path not in headers:
            raise ValueError(f"{MANIFEST}:{line_no}: unknown header: {path}")
        registered.add(path)
    return registered


def resolve_header(name, headers):
    path = PurePosixPath(name.replace("\\", "/"))
    if path.is_absolute() or ".." in path.parts:
        raise ValueError(f"Use a library-relative path: {name}")
    query = path.as_posix()
    if not query.endswith(".hpp"):
        query += ".hpp"
    if "/" in query:
        matches = [header for header in headers if header == query]
    else:
        matches = [header for header in headers if PurePosixPath(header).name == query]
    if not matches:
        raise ValueError(f"Unknown library: {name}. Use 'search' to find it.")
    if len(matches) > 1:
        raise ValueError(f"Ambiguous library: {name}. Specify one of: {', '.join(matches)}")
    return matches[0]


def render_header(filename, headers):
    guard = filename.removesuffix(".hpp") + "_HPP"
    lines = []
    previous = None
    for header in sorted(headers):
        # FastInput opts into a different input backend. Never select it implicitly.
        if filename == "all_includes.hpp" and header == "Others/FastInput.hpp":
            continue
        # Keep insertions at the end of one directory and start of the next apart.
        directory = header.split("/", 1)[0] if "/" in header else "."
        if filename == "all_includes.hpp" and directory != previous:
            if lines:
                lines.append("\n")
            lines.append(f"// {directory}/\n")
            previous = directory
        lines.append(f'#include "{header}"\n')
    includes = "".join(lines)
    return f"#ifndef {guard}\n#define {guard}\n\n{includes}\n#endif // {guard}\n"


def generate(headers, registered):
    for filename, selected in (
        ("all_includes.hpp", headers),
        ("default_includes.hpp", registered),
    ):
        (ROOT / filename).write_text(
            render_header(filename, selected), encoding="utf-8", newline="\n"
        )


def check_generated(headers, registered):
    for filename, selected in (
        ("all_includes.hpp", headers),
        ("default_includes.hpp", registered),
    ):
        path = ROOT / filename
        if not path.is_file() or path.read_text(encoding="utf-8") != render_header(filename, selected):
            raise ValueError(f"{filename} is out of date. Run python3 gen.py.")


def main():
    parser = argparse.ArgumentParser(description="Manage and generate library include headers.")
    commands = parser.add_subparsers(dest="command")
    for action in ("add", "remove"):
        subparser = commands.add_parser(action, help=f"{action} default libraries")
        subparser.add_argument("names", nargs="+", metavar="LIBRARY")
    commands.add_parser("list", help="list registered default libraries")
    search = commands.add_parser("search", help="search available libraries")
    search.add_argument("query")
    commands.add_parser("check", help="check generated headers without changing files")

    args = parser.parse_args()
    try:
        headers = discover_headers()
        if args.command == "search":
            query = args.query.casefold().replace("\\", "/")
            for header in headers:
                if query in header.casefold():
                    print(header)
            return

        registered = read_defaults(headers)
        if args.command == "list":
            print("\n".join(sorted(registered)), end="\n" if registered else "")
            return
        if args.command == "check":
            check_generated(headers, registered)
            return
        if args.command in ("add", "remove"):
            selected = {resolve_header(name, headers) for name in args.names}
            updated = (
                registered | selected if args.command == "add" else registered - selected
            )
            if updated != registered:
                # Keep canonical paths and stable ordering in version control.
                (ROOT / MANIFEST).write_text(
                    "".join(f"{header}\n" for header in sorted(updated)),
                    encoding="utf-8", newline="\n",
                )
            registered = updated

        generate(headers, registered)
    except (ValueError, OSError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
