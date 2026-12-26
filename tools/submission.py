"""過去問の検証用 C++ を 1 ファイルにする。提出・通信は行わない。

python tools/submission.py tests/verify/unionfind/unionfind.test.cpp -o answer.cpp
入力・相対 include はリポジトリ内のソースに限る。<...> は提出先のヘッダーを使う。
出典表示が必要な用途には使わない。出力はコンパイル・実行してから利用すること。
"""

import argparse
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
BRAND = re.compile(r"mkreem|mkr33m", re.I)
NOTICE = re.compile(r"copyright|license|spdx|©|著作権", re.I)
TOKEN = re.compile(
    r'(?P<raw>(?:u8|u|U|L)?R"(?P<delim>[^ ()\\\s]{0,16})\(.*?\)(?P=delim)")'
    r'|(?P<comment>//[^\n]*|/\*.*?\*/)'
    r'''|(?P<bad>(?:u8|u|U|L)?R"|/\*)'''
    r'''|(?P<literal>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')'''
    r"""|(?P<number>\d(?:[\w.]|'[\w])*)"""
    r"|(?P<name>[^\W\d]\w*)"
    r"|(?P<space>[ \t\v\f]+)|(?P<other>.)",
    re.S,
)


def logical_lines(source):
    # 先に行継続を処理。生文字列内部では行継続の解釈が異なるため拒否する。
    pieces = re.split(r"\\[ \t]*\n", source)
    pos = 0
    splices = []
    for piece in pieces[:-1]:
        pos += len(piece)
        splices.append(pos)
    line = []
    for match in TOKEN.finditer("".join(pieces)):
        kind, token = match.lastgroup, match.group()
        if kind == "bad" or token in ('"', "'"):
            raise ValueError("未対応または閉じていないリテラル・コメント")
        if kind == "raw" and any(match.start() < i < match.end() for i in splices):
            raise ValueError("生文字列中の行継続には未対応")
        if token == "\n":
            yield line
            line = []
        else:
            line.append((kind, token))
    if line:
        yield line


def bundle(source, root=ROOT):
    root = Path(root).resolve(strict=True)
    names = set()
    aliases = {}
    once = {}
    active = set()
    output = []
    total = 0

    def write(line):
        nonlocal total
        total += len(line) + 1
        if total > 8 * 1024 * 1024:
            raise ValueError("展開結果が大きすぎます")
        output.append(line + "\n")

    def rename(word):
        names.add(word)
        if re.match(r"(?:mkreem|mkr33m)_", word, re.I):
            prefix, rest = word.split("_", 1)
            alias = ("CP_" if prefix.isupper() else "cp_") + rest
            if aliases.setdefault(alias, word) != word:
                raise ValueError(f"識別子の衝突: {alias}")
            return alias
        return word

    def expand(path):
        path = path.resolve(strict=True)
        rel = path.relative_to(root)
        if any(p.startswith(".") for p in rel.parts) or path.suffix not in {
            ".cpp", ".hpp", ".h", ".hh", ".hxx", ".inc"
        } or not path.is_file():
            raise ValueError(f"ソースファイルのみ指定できます: {rel}")
        if path in active or len(active) >= 64:
            raise ValueError(f"循環または深すぎる include: {rel}")
        active.add(path)
        first = True
        for tokens in logical_lines(path.read_text(encoding="utf-8-sig")):
            code = "".join(" " if k == "comment" else v for k, v in tokens).strip()
            comments = [v for k, v in tokens if k == "comment"]
            if not code and len(comments) == 1 and re.match(
                r"//\s*verification-helper\s*:", comments[0]
            ) and not NOTICE.search(comments[0]):
                continue
            directive = re.match(r"#\s*(\w+)", code)
            key = directive[1] if directive else ""
            if code.startswith("%:") or key in {"include_next", "import", "embed"}:
                raise ValueError(f"未対応のプリプロセッサ指令: {rel}")
            if key == "line" or key.isdigit():
                for comment in comments:
                    write(comment)
                continue
            if re.fullmatch(r"#\s*pragma\s+once", code):
                if not first or len(active) == 1:
                    raise ValueError(f"ヘッダー先頭以外の #pragma once: {rel}")
                for comment in comments:
                    write(comment)
                guard = once.setdefault(path, f"CP_SUBMISSION_ONCE_{len(once)}")
                write(f"#ifndef {guard}\n#define {guard}")
                first = False
                continue
            if code:
                first = False
            if key == "include":
                local = re.fullmatch(r'#\s*include\s*"([^"\\:\n]+)"', code)
                if local:
                    for comment in comments:
                        write(comment)
                    if local[1].startswith("/"):
                        raise ValueError("相対 include のみ指定できます")
                    expand(path.parent / local[1])
                    continue
                system = re.fullmatch(r"#\s*include\s*<([\w./+-]+)>", code)
                if not system or system[1].startswith("/") or ".." in system[1].split("/"):
                    raise ValueError(f"未対応の include: {rel}")
            if any(k == "name" and v in {"__has_include", "__has_include_next"} for k, v in tokens):
                raise ValueError(f"ヘッダーの有無に依存するコードには未対応: {rel}")
            # ガード・名前空間の末尾コメント以外の固有名や権利表示は書き換えない。
            rendered = []
            for kind, token in tokens:
                if kind == "name":
                    token = rename(token)
                elif kind == "comment" and (key == "endif" or code == "}") and not NOTICE.search(token):
                    token = re.sub(r"\b(?:mkreem|mkr33m)_\w+", lambda m: rename(m[0]), token, flags=re.I)
                rendered.append(token)
            write("".join(rendered))
        if path in once:
            write("#endif")
        active.remove(path)

    expand(root / source)
    if names.intersection(set(aliases) | set(once.values())) or set(aliases).intersection(once.values()):
        raise ValueError("置換先の名前が既存の識別子と衝突しています")
    result = "".join(output)
    if BRAND.search(result):
        raise ValueError("固有名が残っています。文字列・著作権表示・コメント等を確認してください")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("-o", "--output", type=Path, help="新規ファイル名（既定は標準出力）")
    args = parser.parse_args()
    try:
        data = bundle(args.source).encode("utf-8")
        if args.output is None:
            sys.stdout.buffer.write(data)
        else:
            with args.output.open("xb") as out:
                out.write(data)
    except (OSError, ValueError, RuntimeError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
