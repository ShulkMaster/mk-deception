#!/usr/bin/env python3
"""Write one version's section of the pull request report as Markdown.

compare  progress, unit and function tables, with deltas when the baseline exists
gate     the functions below 100%; an empty file when every function matches
"""

from argparse import ArgumentParser, RawDescriptionHelpFormatter
from collections import defaultdict
from dataclasses import dataclass
import json
from pathlib import Path
import re
from typing import Any, Iterator, Optional

Json = dict[str, Any]
Key = tuple[str, str]
Symbols = dict[str, Optional[int]]

GENERATED_NAME = re.compile(r"^_?(?:func|fn|lbl)_([0-9A-Fa-f]{8})$")
SYMBOL_LINE = re.compile(r"^(\S+)\s*=\s*(?:\.?[\w.]+:)?0x([0-9A-Fa-f]+);")
FUZZY_EPSILON = 1e-4
MAX_GATE_ROWS = 500
OPEN_ROWS = 30

NO_SOURCE = "*{} unit{} without source*"
AUTO = "*{} auto unit{} (target only)*"
UNIT_COLUMNS = ["", "Unit", "Fuzzy:", "Δ:", "Functions:", "Δ:", "Code bytes:", "Δ:"]
UNIT_COLUMNS_NO_BASE = ["Unit", "Fuzzy:", "Functions:", "Code bytes:"]
MATCH_COLUMNS = ["", "Unit", "Function", "Size:", "Before:"]
CHANGE_COLUMNS = ["", "Unit", "Function", "Before:", "After:", "Change:"]
PROGRESS = [
    ("Code", "matched_code_percent", "matched_code", "total_code"),
    ("Data", "matched_data_percent", "matched_data", "total_data"),
    ("Functions", "matched_functions_percent", "matched_functions", "total_functions"),
    ("Fuzzy", "fuzzy_match_percent", None, None),
]


def load(path: Path) -> Json:
    return json.loads(path.read_text(encoding="utf-8"))


def fuzzy(item: Json) -> float:
    return float(item.get("fuzzy_match_percent", 0.0))


def functions(report: Json) -> Iterator[tuple[Key, Json]]:
    for unit in report.get("units", []):
        for function in unit.get("functions", []):
            yield (unit["name"], function["name"]), function


def percent(value: float) -> str:
    return "100%" if value == 100.0 else f"{value:.2f}%"


def code(name: str) -> str:
    return "`" + name.removeprefix("main/").replace("|", "\\|").replace("\n", " ") + "`"


def counted(count: int, noun: str, suffix: str = "s") -> str:
    return f"**{count}** {noun}{suffix if count != 1 else ''}"


def table_row(cells: list[str]) -> str:
    return "| " + " | ".join(cells) + " |"


def table(columns: list[str], rows: list[list[str]]) -> list[str]:
    names = [column.removesuffix(":") for column in columns]
    alignment = ["---:" if column.endswith(":") else "---" for column in columns]
    return [table_row(cells) for cells in (names, alignment, *rows)]


def details(title: str, columns: list[str], rows: list[list[str]], empty: str, opened: bool) -> list[str]:
    return [
        f"<details{' open' if opened else ''}>",
        f"<summary><b>{title} ({len(rows)})</b></summary>",
        "",
        *(table(columns, rows) if rows else [empty]),
        "",
        "</details>",
        "",
    ]


@dataclass
class Change:
    unit: str
    name: str
    size: int
    before: float
    after: float

    @property
    def delta(self) -> float:
        return self.after - self.before

    def cells(self, icon: str) -> list[str]:
        values = [percent(self.before), percent(self.after), f"{self.delta:+.2f}%"]
        return [icon, code(self.unit), code(self.name), *values]


def read_symbols(path: Optional[Path]) -> Symbols:
    symbols: Symbols = {}
    for line in path.read_text(encoding="utf-8").splitlines() if path else []:
        if match := SYMBOL_LINE.match(line):
            name, address = match.group(1), int(match.group(2), 16)
            symbols[name] = address if symbols.get(name, address) == address else None
    return symbols


def address_of(name: str, symbols: Symbols) -> Optional[int]:
    if match := GENERATED_NAME.match(name):
        return int(match.group(1), 16)
    return symbols.get(name, symbols.get(name.removeprefix("_")))


def function_changes(base: Json, head: Json, symbols: Symbols) -> tuple[list[Change], int]:
    before, after = dict(functions(base)), dict(functions(head))
    pairs = {key: key for key in after if key in before}
    removed: dict[Optional[int], list[Key]] = defaultdict(list)
    for key in before:
        if key not in after:
            removed[address_of(key[1], symbols)].append(key)
    removed.pop(None, None)
    for key in after:
        if key not in before:
            moved = removed.get(address_of(key[1], symbols), [])
            if len(moved) == 1:
                pairs[key] = moved.pop()
    changes = [
        Change(*key, int(after[key].get("size", 0)), fuzzy(before[old]), fuzzy(after[key]))
        for key, old in pairs.items()
    ]
    unpaired = len(before) + len(after) - 2 * len(pairs)
    return [change for change in changes if change.delta], unpaired


@dataclass
class Stats:
    fuzzy: float
    matched_functions: int
    total_functions: int
    matched_code: int
    total_code: int

    @staticmethod
    def of(units: list[Json]) -> Optional["Stats"]:
        if not units:
            return None
        measures = [unit.get("measures") or {} for unit in units]
        counts = [
            sum(int(measure.get(key, 0)) for measure in measures)
            for key in ("matched_functions", "total_functions", "matched_code", "total_code")
        ]
        average = fuzzy(measures[0])
        if len(measures) > 1:
            weighted = sum(fuzzy(measure) * int(measure.get("total_code", 0)) for measure in measures)
            average = weighted / counts[-1] if counts[-1] else 0.0
        return Stats(average, *counts)

    def cells(self) -> list[str]:
        return [
            percent(self.fuzzy),
            f"{self.matched_functions:,} / {self.total_functions:,}",
            f"{self.matched_code:,} / {self.total_code:,}",
        ]


@dataclass
class UnitRow:
    label: str
    before: Optional[Stats]
    after: Optional[Stats]

    @property
    def delta(self) -> float:
        return (self.after.fuzzy if self.after else 0.0) - (self.before.fuzzy if self.before else 0.0)

    def icon(self) -> str:
        if not self.before:
            return "🆕"
        if not self.after:
            return "🗑️"
        if self.after.fuzzy == 100.0 and self.before.fuzzy < 100.0:
            return "✅"
        if abs(self.delta) > FUZZY_EPSILON:
            return "📈" if self.delta > 0.0 else "📉"
        return "↔️" if self.before.cells()[1:] != self.after.cells()[1:] else ""

    def deltas(self) -> list[str]:
        if not self.before:
            return ["new"] * 3
        if not self.after:
            return ["removed"] * 3
        matched = self.after.matched_functions - self.before.matched_functions
        size = self.after.matched_code - self.before.matched_code
        return [
            f"{self.delta:+.2f}%" if abs(self.delta) > FUZZY_EPSILON else "",
            f"{matched:+,}" if matched else "",
            f"{size:+,}" if size else "",
        ]

    def cells(self) -> list[str]:
        values = self.after.cells() if self.after else ["—"] * 3
        return [self.icon(), self.label, *(cell for pair in zip(values, self.deltas()) for cell in pair)]


def unit_rows(base: Json, head: Json) -> list[UnitRow]:
    reports = [report.get("units", []) for report in (base, head)]
    metadata = [(unit["name"], unit.get("metadata") or {}) for units in reports for unit in units]
    sourced = {name for name, data in metadata if data.get("source_path")}

    def grouped(units: list[Json]) -> dict[str, list[Json]]:
        groups: dict[str, list[Json]] = defaultdict(list)
        for unit in units:
            kind = AUTO if (unit.get("metadata") or {}).get("auto_generated") else NO_SOURCE
            groups[unit["name"] if unit["name"] in sourced else kind].append(unit)
        return groups

    before, after = map(grouped, reports)
    rows = []
    for key in [*sorted(sourced), NO_SOURCE, AUTO]:
        if units := after[key] or before[key]:
            label = code(key) if key in sourced else key.format(len(units), "s" if len(units) != 1 else "")
            rows.append(UnitRow(label, Stats.of(before[key]), Stats.of(after[key])))
    return rows


def progress(before: Optional[Json], after: Json) -> list[str]:
    rows = []
    for label, key, matched, total in PROGRESS:
        if key not in after or (total and not any(int((side or {}).get(total, 0)) for side in (before, after))):
            continue
        value = f"{after[key]:.4f}%"
        if total:
            value += f" ({int(after.get(matched, 0)):,} / {int(after.get(total, 0)):,})"
        if before is None:
            rows.append([label, value])
        else:
            old = before.get(key, 0.0)
            rows.append([label, f"{old:.4f}%", value, f"{after[key] - old:+.4f}%"])
    columns = ["Progress", "Value:"] if before is None else ["Progress", "Before:", "After:", "Change:"]
    return [*table(columns, rows), ""] if rows else []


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


def mood(after: float) -> str:
    for floor, icon in ((99.0, "🤏"), (90.0, "🔥"), (70.0, "💪"), (40.0, "🛠️")):
        if after >= floor:
            return icon
    return "🌱"


def compare(base: Json, head: Json, symbols: Symbols) -> list[str]:
    changes, unpaired = function_changes(base, head, symbols)
    changes.sort(key=lambda change: (change.unit, change.name))
    matches = sorted((c for c in changes if c.after == 100.0), key=lambda c: -c.size)
    better = sorted((c for c in changes if c.delta > 0.0 and c.after < 100.0), key=lambda c: -c.delta)
    worse = sorted((c for c in changes if c.delta < 0.0), key=lambda c: c.delta)
    units = unit_rows(base, head)
    changed = sorted((unit for unit in units if unit.icon()), key=lambda unit: (-unit.delta, unit.label))

    lines = [
        headline(len(matches), len(better), len(worse)),
        "",
        f"✅ {counted(len(matches), 'new match', 'es')} (+{sum(c.size for c in matches):,} bytes) · "
        f"📈 {counted(len(better), 'improvement')} · 📉 {counted(len(worse), 'regression')}",
        "",
    ]
    if unpaired:
        lines += [f"<sub>{unpaired} added or removed symbol(s) not compared.</sub>", ""]
    lines += progress(base.get("measures") or {}, head.get("measures") or {})

    rows = [unit.cells() for unit in changed]
    lines += details("🧩 Units changed", UNIT_COLUMNS, rows, "No unit changed.", len(rows) <= OPEN_ROWS)
    rows = [unit.cells() for unit in units]
    lines += details("📋 All units", UNIT_COLUMNS, rows, "No units.", False)
    if changes:
        rows = [["✅", code(c.unit), code(c.name), f"{c.size:,}", percent(c.before)] for c in matches]
        lines += details("✅ Matches", MATCH_COLUMNS, rows, "No new matches.", len(rows) <= OPEN_ROWS)
        rows = [change.cells(mood(change.after)) for change in better]
        lines += details("📈 Improvements", CHANGE_COLUMNS, rows, "No improvements.", len(rows) <= OPEN_ROWS)
        rows = [change.cells("💔" if change.before == 100.0 else "📉") for change in worse]
        lines += details("📉 Regressions", CHANGE_COLUMNS, rows, "No regressions. 🎉", True)
    return [*lines, "<sub>Compared against `main`. 💔 = lost a full match.</sub>"]


def without_baseline(head: Json) -> list[str]:
    rows = [[unit.label, *(unit.after.cells() if unit.after else [])] for unit in unit_rows({}, head)]
    return [
        "No baseline: values are shown without a delta.",
        "",
        *progress(None, head.get("measures") or {}),
        *details("🧩 Units", UNIT_COLUMNS_NO_BASE, rows, "No units.", len(rows) <= OPEN_ROWS),
    ]


def gate(report: Json, link_broken: bool) -> list[str]:
    bad = [f"{unit} {name} {fuzzy(item):.2f}%" for (unit, name), item in functions(report) if fuzzy(item) < 100.0]
    if link_broken:
        bad.append("retail SHA-1 or link check failed")
    if len(bad) > MAX_GATE_ROWS:
        bad[MAX_GATE_ROWS:] = [f"... and {len(bad) - MAX_GATE_ROWS} more"]
    return ["```", *bad, "```"] if bad else []


def main() -> None:
    parser = ArgumentParser(description=__doc__, formatter_class=RawDescriptionHelpFormatter)
    parser.add_argument("mode", choices=["compare", "gate"])
    parser.add_argument("report", type=Path, help="objdiff report.json")
    parser.add_argument("--title", required=True)
    parser.add_argument("--output", type=Path, required=True, help="Markdown file")
    parser.add_argument("--base", type=Path, help="compare: baseline report.json; may be missing")
    parser.add_argument("--symbols", type=Path, help="compare: symbols.txt, pairs renamed functions by address")
    parser.add_argument("--link-broken", action="store_true", help="gate: the link or SHA-1 check failed")
    args = parser.parse_args()

    report = load(args.report)
    if args.mode == "gate":
        lines = gate(report, args.link_broken)
    elif args.base and args.base.is_file():
        lines = compare(load(args.base), report, read_symbols(args.symbols))
    else:
        lines = without_baseline(report)
    args.output.write_text("\n".join([f"## {args.title}", "", *lines, ""]) if lines else "", encoding="utf-8")


if __name__ == "__main__":
    main()
