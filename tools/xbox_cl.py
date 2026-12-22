#!/usr/bin/env python3

import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import List, Optional, Tuple

from xbox_split import normalize_coff, undecorate_cdecl

INCLUDE_NOTE = "Note: including file:"


def windows_path(path: Path) -> str:
    absolute = path.resolve()
    return str(absolute) if os.name == "nt" else f"Z:{absolute.as_posix()}"


def match_case(path: Path) -> Optional[Path]:
    if path.exists():
        return path
    parent = path.parent if path.parent == path.parent.parent else match_case(path.parent)
    if parent is None or not parent.is_dir():
        return None
    for entry in parent.iterdir():
        if entry.name.lower() == path.name.lower():
            return entry
    return None


def host_path(text: str, work_dir: Path) -> Optional[Path]:
    if os.name != "nt":
        text = text.replace("\\", "/")
        if text[1:2] == ":":
            text = text[2:]
    return match_case(Path(os.path.normpath(work_dir / text)))


def split_output(output: str, source: Path, work_dir: Path) -> Tuple[List[str], List[Path]]:
    messages: List[str] = []
    headers: List[Path] = []
    for line in output.splitlines():
        if line.startswith(INCLUDE_NOTE):
            header = host_path(line[len(INCLUDE_NOTE):].strip(), work_dir)
            if header is not None and header not in headers:
                headers.append(header)
        elif line.strip() and line.strip() != source.name:
            messages.append(line)
    return messages, headers


def write_depfile(path: Path, output: Path, headers: List[Path], root: Path) -> None:
    names = [
        os.path.relpath(header, root).replace("\\", "/").replace(" ", "\\ ")
        for header in headers
        if header.is_relative_to(root)
    ]
    path.write_text(" \\\n  ".join([f"{output.as_posix()}:", *names]) + "\n", encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="Compile one Xbox source file with MSVC.")
    parser.add_argument("--cl", type=Path, required=True)
    parser.add_argument("--wrapper", type=Path)
    parser.add_argument("--toolchain-include", type=Path)
    parser.add_argument("--work-dir", type=Path, required=True)
    parser.add_argument("--include-dir", type=Path, action="append", default=[])
    parser.add_argument("--depfile", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("source", type=Path)
    parser.add_argument("cflags", nargs=argparse.REMAINDER)
    args = parser.parse_args()

    root = Path.cwd()
    temp_root = args.work_dir / "tmp"
    temp_root.mkdir(parents=True, exist_ok=True)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="cl.", dir=temp_root) as temp_name:
        temp = Path(temp_name).resolve()
        built = temp / args.output.name
        env = dict(os.environ, TMP=str(temp), TEMP=str(temp), TMPDIR=str(temp), INCLUDE="")
        if args.toolchain_include is not None:
            env["INCLUDE"] = windows_path(args.toolchain_include)
        command = [str(args.wrapper.resolve())] if args.wrapper is not None else []
        command += [str(args.cl.resolve()), *args.cflags, "/showIncludes"]
        command += [f"/I{os.path.relpath(path, args.work_dir)}" for path in args.include_dir]
        command += [
            f"/Fo{os.path.relpath(built, args.work_dir.resolve())}",
            os.path.relpath(args.source, args.work_dir),
        ]
        result = subprocess.run(
            command, cwd=args.work_dir, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT
        )
        messages, headers = split_output(
            result.stdout.decode("latin1"), args.source, args.work_dir.resolve()
        )
        if messages:
            print("\n".join(messages))
        if result.returncode != 0:
            return result.returncode if 0 < result.returncode < 256 else 1
        if not built.is_file():
            print(f"{args.source}: cl wrote no object")
            return 1
        built.write_bytes(undecorate_cdecl(normalize_coff(built.read_bytes())))
        write_depfile(args.depfile, args.output, headers, root)
        os.replace(built, args.output)
    return 0


if __name__ == "__main__":
    sys.exit(main())
