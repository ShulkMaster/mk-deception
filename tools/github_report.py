#!/usr/bin/env python3
"""Format objdiff report changes as a Markdown pull request report.

The full report goes to --output. With --comments-dir, the same report is
also split into numbered comment bodies that fit GitHub's comment size limit;
every row is kept, and a table that spans comments repeats its header.
"""

from argparse import ArgumentParser
from dataclasses import dataclass
import json
from pathlib import Path
import re
from typing import Any, Optional

# GitHub rejects comments longer than 65536 characters. Larger reports are
# split across several comments; leave room for the workflow's marker line.
MAX_COMMENT_CHARS = 60000


@dataclass
class FunctionChange:
    unit: str
    name: str
    size: int
    before: float
    after: float

    @property
    def delta(self) -> float:
        return self.after - self.before


def escape_cell(value: str) -> str:
    return value.replace("|", "\\|").replace("\n", " ")


def unit_name(name: str) -> str:
    return name.removeprefix("main/")


def percent(value: float) -> str:
    if value == 100.0:
        return "100%"
    return f"{value:.2f}%"


def mood(after: float) -> str:
    if after >= 99.0:
        return "🤏"
    if after >= 90.0:
        return "🔥"
    if after >= 70.0:
        return "💪"
    if after >= 40.0:
        return "🛠️"
    return "🌱"


GENERATED_NAME = re.compile(r"^(?:func|fn|lbl)_([0-9A-Fa-f]{8})$")
SYMBOL_LINE = re.compile(r"^(\S+)\s*=\s*(?:\.?[\w.]+:)?0x([0-9A-Fa-f]+);")


@dataclass
class Addresses:
    """Resolves a function's address, so that symbols which moved to another
    unit or were renamed (a new split carved out of auto_* units, a renamed
    function) still pair up between the baseline and the PR."""

    reports: dict[tuple[str, str], int]
    symbols: dict[str, Optional[int]]

    def lookup(self, unit: str, name: str) -> Optional[int]:
        address = self.reports.get((unit, name))
        if address is not None:
            return address
        match = GENERATED_NAME.match(name)
        if match:
            return int(match.group(1), 16)
        return self.symbols.get(name)


def report_addresses(paths: list[Path]) -> dict[tuple[str, str], int]:
    addresses = {}
    for path in paths:
        with path.open(encoding="utf-8") as source:
            report = json.load(source)
        for unit in report.get("units", []):
            for function in unit.get("functions", []):
                address = (function.get("metadata") or {}).get("virtual_address")
                if address is not None:
                    addresses[(unit["name"], function["name"])] = int(address)
    return addresses


def symbol_addresses(paths: list[Path]) -> dict[str, Optional[int]]:
    """Map each symbol name to its address; a name listed at more than one
    address maps to None, so it never pairs."""
    addresses: dict[str, Optional[int]] = {}
    for path in paths:
        for line in path.read_text(encoding="utf-8").splitlines():
            match = SYMBOL_LINE.match(line)
            if not match:
                continue
            name, address = match.group(1), int(match.group(2), 16)
            if name in addresses and addresses[name] != address:
                addresses[name] = None
            else:
                addresses[name] = address
    return addresses


def change_row(unit: str, name: str, before: dict[str, Any], after: dict[str, Any]) -> FunctionChange:
    return FunctionChange(
        unit=unit_name(unit),
        name=name,
        size=int(after.get("size", before.get("size", 0))),
        before=float(before.get("fuzzy_match_percent", 0.0)),
        after=float(after.get("fuzzy_match_percent", 0.0)),
    )


def collect(
    changes: dict[str, Any], addresses: Optional[Addresses] = None
) -> tuple[list[FunctionChange], int]:
    rows = []
    removed: dict[int, list[tuple[str, str, dict[str, Any]]]] = {}
    added: list[tuple[str, str, dict[str, Any]]] = []
    unpaired = 0
    for unit in changes.get("units", []):
        for function in unit.get("functions", []):
            before = function.get("from")
            after = function.get("to")
            if before is not None and after is not None:
                rows.append(change_row(unit["name"], function["name"], before, after))
                continue
            address = addresses.lookup(unit["name"], function["name"]) if addresses else None
            if address is None:
                # No address to pair a rename or a move by.
                unpaired += 1
            elif after is None:
                removed.setdefault(address, []).append((unit["name"], function["name"], before))
            else:
                added.append((unit["name"], function["name"], after))
    for unit, name, after in added:
        candidates = removed.get(addresses.lookup(unit, name)) if addresses else None
        if candidates and len(candidates) == 1:
            _, _, before = candidates.pop()
            rows.append(change_row(unit, name, before, after))
        else:
            unpaired += 1
    unpaired += sum(len(candidates) for candidates in removed.values())
    return [row for row in rows if row.before != row.after], unpaired


def headline(matches: int, improvements: int, regressions: int) -> str:
    if regressions and not (matches or improvements):
        return "💀 **Fatality.** This PR only regresses functions."
    if regressions:
        return "⚠️ **Mixed kombat.** Progress with regressions to review."
    if matches:
        return "🏆 **Flawless victory!** New matches and no regressions."
    if improvements:
        return "🥋 **Round won.** Improvements and no regressions."
    return "😴 **No kontest.** No function match percentages changed."


def progress_table(changes: dict[str, Any]) -> list[str]:
    before = changes.get("from") or {}
    after = changes.get("to") or {}
    rows = [
        ("Code", "matched_code_percent", "matched_code", "total_code"),
        ("Data", "matched_data_percent", "matched_data", "total_data"),
        ("Functions", "matched_functions_percent", "matched_functions", "total_functions"),
        ("Fuzzy", "fuzzy_match_percent", None, None),
    ]
    lines = [
        "| Progress | Before | After | Change |",
        "| --- | ---: | ---: | ---: |",
    ]
    for label, key, count_key, total_key in rows:
        if key not in after:
            continue
        old = float(before.get(key, 0.0))
        new = float(after[key])
        new_text = f"{new:.4f}%"
        if count_key:
            new_text += f" ({int(after.get(count_key, 0)):,} / {int(after.get(total_key, 0)):,})"
        lines.append(f"| {label} | {old:.4f}% | {new_text} | {new - old:+.4f}% |")
    return lines


@dataclass
class Section:
    title: str
    header: list[str]
    rows: list[str]
    empty: str
    open_: bool


def build(
    changes: dict[str, Any], title: str, addresses: Optional[Addresses] = None
) -> tuple[list[str], list[Section]]:
    rows, unpaired = collect(changes, addresses)
    matches = sorted(
        (row for row in rows if row.after == 100.0),
        key=lambda row: (-row.size, row.unit, row.name),
    )
    improvements = sorted(
        (row for row in rows if row.after < 100.0 and row.delta > 0.0),
        key=lambda row: (-row.delta, row.unit, row.name),
    )
    regressions = sorted(
        (row for row in rows if row.delta < 0.0),
        key=lambda row: (row.delta, row.unit, row.name),
    )
    matched_bytes = sum(row.size for row in matches)

    summary = [f"## {title}", "", headline(len(matches), len(improvements), len(regressions)), ""]
    summary.append(
        f"✅ **{len(matches)}** new match{'es' if len(matches) != 1 else ''}"
        f" (+{matched_bytes:,} bytes) · "
        f"📈 **{len(improvements)}** improvement{'s' if len(improvements) != 1 else ''} · "
        f"📉 **{len(regressions)}** regression{'s' if len(regressions) != 1 else ''}"
    )
    if unpaired:
        summary.extend(["", f"<sub>{unpaired} added or removed symbol(s) not compared.</sub>"])
    summary.append("")
    progress = progress_table(changes)
    if len(progress) > 2:
        summary.extend(progress)
        summary.append("")
    if not rows:
        return summary, []

    change_header = [
        "| | Unit | Function | Before | After | Change |",
        "| --- | --- | --- | ---: | ---: | ---: |",
    ]
    sections = [
        Section(
            f"✅ Matches ({len(matches)})",
            ["| | Unit | Function | Size | Before |", "| --- | --- | --- | ---: | ---: |"],
            [
                f"| ✅ | `{escape_cell(row.unit)}` | `{escape_cell(row.name)}` | "
                f"{row.size:,} | {percent(row.before)} |"
                for row in matches
            ],
            "No new matches.",
            open_=len(matches) <= 30,
        ),
        Section(
            f"📈 Improvements ({len(improvements)})",
            change_header,
            [
                f"| {mood(row.after)} | `{escape_cell(row.unit)}` | `{escape_cell(row.name)}` | "
                f"{percent(row.before)} | {percent(row.after)} | {row.delta:+.2f}% |"
                for row in improvements
            ],
            "No improvements.",
            open_=len(improvements) <= 30,
        ),
        Section(
            f"📉 Regressions ({len(regressions)})",
            change_header,
            [
                f"| {'💔' if row.before == 100.0 else '📉'} | `{escape_cell(row.unit)}` | "
                f"`{escape_cell(row.name)}` | {percent(row.before)} | {percent(row.after)} | "
                f"{row.delta:+.2f}% |"
                for row in regressions
            ],
            "No regressions. 🎉",
            open_=True,
        ),
    ]
    return summary, sections


FOOTER = "<sub>Compared against the merge base with `main`. 💔 = lost a full match.</sub>"


def section_open(section: Section, continued: bool) -> list[str]:
    title = f"{section.title} (continued)" if continued else section.title
    return [f"<details{' open' if section.open_ else ''}>", f"<summary><b>{title}</b></summary>", ""]


SECTION_CLOSE = ["", "</details>", ""]


def format_report(summary: list[str], sections: list[Section]) -> str:
    lines = list(summary)
    for section in sections:
        lines.extend(section_open(section, False))
        if section.rows:
            lines.extend(section.header)
            lines.extend(section.rows)
        else:
            lines.append(section.empty)
        lines.extend(SECTION_CLOSE)
    if sections:
        lines.append(FOOTER)
    return "\n".join(lines) + "\n"


def split_comments(summary: list[str], sections: list[Section], limit: int) -> list[str]:
    parts: list[list[str]] = []
    current = list(summary)

    def size(lines: list[str]) -> int:
        return sum(len(line) + 1 for line in lines)

    def flush() -> None:
        nonlocal current
        parts.append(current)
        current = []

    for section in sections:
        body = section.rows or [section.empty]
        header = section.header if section.rows else []
        continued = False
        index = 0
        while index < len(body):
            opening = section_open(section, continued) + header
            if current and size(current) + size(opening) + size(body[index : index + 1]) + size(
                SECTION_CLOSE
            ) > limit:
                flush()
            current.extend(opening)
            # Always place at least one row so an oversized row cannot stall.
            current.append(body[index])
            index += 1
            while index < len(body) and size(current) + len(body[index]) + 1 + size(
                SECTION_CLOSE
            ) <= limit:
                current.append(body[index])
                index += 1
            current.extend(SECTION_CLOSE)
            if index < len(body):
                flush()
                continued = True
    if sections:
        if size(current) + len(FOOTER) + 1 > limit:
            flush()
        current.append(FOOTER)
    flush()

    count = len(parts)
    comments = []
    for number, lines in enumerate(parts, start=1):
        text = "\n".join(lines) + "\n"
        if count > 1:
            text += f"\n<sub>Part {number} of {count}.</sub>\n"
        comments.append(text)
    return comments


def main() -> None:
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("changes", type=Path, help="objdiff report changes JSON")
    parser.add_argument("-o", "--output", type=Path, help="full Markdown report path")
    parser.add_argument(
        "--comments-dir",
        type=Path,
        help="directory for comment-N.md bodies sized for GitHub comments",
    )
    parser.add_argument("--title", default="Objdiff report", help="report heading")
    parser.add_argument(
        "--report",
        type=Path,
        action="append",
        default=[],
        help="full objdiff report (baseline or PR) whose function addresses pair moved symbols",
    )
    parser.add_argument(
        "--symbols",
        type=Path,
        action="append",
        default=[],
        help="symbols.txt whose addresses pair moved symbols the reports do not locate",
    )
    args = parser.parse_args()

    addresses = None
    if args.report or args.symbols:
        addresses = Addresses(report_addresses(args.report), symbol_addresses(args.symbols))
    with args.changes.open(encoding="utf-8") as source:
        summary, sections = build(json.load(source), args.title, addresses)

    output = format_report(summary, sections)
    if args.output:
        args.output.write_text(output, encoding="utf-8")
    else:
        print(output, end="")

    if args.comments_dir:
        args.comments_dir.mkdir(parents=True, exist_ok=True)
        for stale in args.comments_dir.glob("comment-*.md"):
            stale.unlink()
        comments = split_comments(summary, sections, MAX_COMMENT_CHARS)
        for number, text in enumerate(comments, start=1):
            (args.comments_dir / f"comment-{number}.md").write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
