#!/usr/bin/env python3
"""Write a title's code again for a later revision of its disc, whose addresses moved.

The sources of `titles/<title>` are copied with every guest address and overlay hash replaced through the revision's table
(`titles/<title><revision>/revision.txt`) and the namespace and includes renamed to `<title><revision>`. An address outside a
comment that the table does not have is an error, so new code cannot keep an address of the first release unseen.
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

ADDRESS = re.compile(r"0x80[0-9A-Fa-f]{6}(?![0-9A-Fa-f])")
DIGEST = re.compile(r"\b[0-9a-f]{64}\b")


def read_table(path: pathlib.Path) -> dict[str, str]:
    table: dict[str, str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            old, new = line.split()
            table[old.lower()] = new
    return table


def translate(source: pathlib.Path, text: str, table: dict[str, str], title: str, name: str) -> str:
    missing: list[str] = []

    def moved(match: re.Match[str], code: bool, number: int) -> str:
        value = table.get(match[0].lower())
        if value is None and code:
            missing.append(f"{source}:{number}: {match[0]}")
        return value or match[0]

    lines = []
    for number, line in enumerate(text.splitlines(), 1):
        code, comment, rest = line.partition("//")
        for pattern in (ADDRESS, DIGEST):
            code = pattern.sub(lambda match: moved(match, True, number), code)
            rest = pattern.sub(lambda match: moved(match, False, number), rest)
        code = re.sub(rf'(#include "){title}/', rf"\g<1>{name}/", code)
        code = re.sub(rf"\bnamespace {title}\b", f"namespace {name}", code)
        code = re.sub(rf"\b{title}::", f"{name}::", code)
        lines.append(code + comment + rest)
    if missing:
        raise SystemExit("not in the revision's table:\n  " + "\n  ".join(missing))
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--source", type=pathlib.Path, required=True, help="titles/<title>")
    parser.add_argument("--table", type=pathlib.Path, required=True)
    parser.add_argument("--name", required=True, help="the copy's directory and namespace")
    parser.add_argument("--output", type=pathlib.Path, required=True, help="the directory that gets <name>/")
    parser.add_argument("files", nargs="+", help="relative to --source")
    args = parser.parse_args()
    table = read_table(args.table)
    for file in args.files:
        source = args.source / file
        text = translate(source, source.read_text(encoding="utf-8"), table, args.source.name, args.name)
        target = args.output / args.name / file
        # An unchanged file keeps its time, so an edit of one source does not rebuild the whole copy.
        if not target.is_file() or target.read_text(encoding="utf-8") != text:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(text, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
