import hashlib
import json
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, List, Optional

from .project import CHAIN, is_windows, make_flags_str
from .split_project import (
    SplitNinja,
    SplitObject,
    SplitProjectConfig,
    SplitTarget,
    generate_objdiff_config,
)
from .xbox_split import Xbe, auto_units, check_layout, read_splits, read_symbols

XboxObject = SplitObject

MSVC_CFLAGS = [
    "/nologo", "/c", "/Od", "/Oi", "/GF", "/MT", "/W3", "/Gy", "/D_XBOX", "/DNDEBUG",
]
MSVC_LINK_CFLAGS = ["/GL"]


@dataclass
class XboxProjectConfig(SplitProjectConfig):
    cflags: List[str] = field(default_factory=lambda: list(MSVC_CFLAGS))
    xbe_sha1: str = ""
    compiler_dir: Optional[Path] = None

    def xbe_path(self) -> Path:
        return Path("orig") / self.version / "default.xbe"

    def base_obj_path(self, obj: SplitObject) -> Path:
        return self.out_path() / "src" / Path(obj.source).with_suffix(".o")


def find_case_insensitive(directory: Path, name: str) -> Optional[Path]:
    if not directory.is_dir():
        return None
    for entry in directory.iterdir():
        if entry.name.lower() == name.lower():
            return entry
    return None


@dataclass
class MsvcToolchain:
    cl: Path
    include: Optional[Path] = None
    xboxkrnl_lib: Optional[Path] = None


def find_msvc(root: Optional[Path]) -> Optional[MsvcToolchain]:
    if root is None:
        return None
    for xdk in (root, root / "XDK"):
        xbox = find_case_insensitive(xdk, "xbox")
        cl = find_case_insensitive(xbox / "bin" / "vc71", "cl.exe") if xbox else None
        if xbox and cl:
            lib = find_case_insensitive(xbox, "lib")
            return MsvcToolchain(
                cl,
                find_case_insensitive(xbox, "include"),
                find_case_insensitive(lib, "xboxkrnl.lib") if lib else None,
            )
    for bindir in (root, root / "bin", root / "Bin"):
        cl = find_case_insensitive(bindir, "cl.exe")
        if cl is not None:
            return MsvcToolchain(cl)
    return None


def windows_path(path: Path) -> str:
    absolute = path.resolve()
    if is_windows():
        return str(absolute)
    return "Z:" + absolute.as_posix()


def load_layout(config: XboxProjectConfig) -> Dict[str, Any]:
    xbe_path = config.xbe_path()
    if not xbe_path.exists():
        sys.exit(f"{xbe_path}: missing; copy the retail default.xbe there")
    data = xbe_path.read_bytes()
    digest = hashlib.sha1(data).hexdigest()
    if digest != config.xbe_sha1:
        sys.exit(f"{xbe_path}: SHA-1 {digest} != {config.xbe_sha1}")
    splits = config.config_dir() / "splits.txt"
    infos, units = read_splits(splits)
    symbols = read_symbols(config.config_dir() / "symbols.txt")
    check_layout(Xbe(data), infos, units, symbols, str(splits))
    text = infos[".text"]
    mapped = sum(
        split.end - split.start for unit in units for split in unit.sections if split.name == ".text"
    )
    return {
        "units": units,
        "autos": auto_units(infos, units, {"code"}),
        "symbols": symbols,
        "text_bytes": text.end - text.start,
        "mapped_bytes": mapped,
    }


def generate_build(config: XboxProjectConfig) -> None:
    layout = load_layout(config)
    config.check_objects([unit.name for unit in layout["units"]])
    toolchain = find_msvc(config.compiler_dir)
    sources = {obj.name: obj for obj in config.objects} if toolchain is not None else {}
    targets = [
        SplitTarget(unit.name, sources.get(unit.name), unit.auto)
        for unit in [*layout["units"], *layout["autos"]]
    ]
    generate_build_ninja(config, targets, toolchain)
    generate_objdiff_config(config, targets)
    print(
        f"{config.version}: {len(layout['units'])} units + {len(layout['autos'])} auto units, "
        f"{len(layout['symbols'])} symbols, {layout['mapped_bytes']} of {layout['text_bytes']} "
        f".text bytes in listed units"
    )
    if toolchain is None:
        print("No MSVC 7.1 x86 toolchain (--msvc): target objects only, nothing compiled")
        return
    print(f"MSVC: {toolchain.cl}")
    if toolchain.include is None:
        print("  no XDK xbox/include next to it: pass the XDK root for xtl.h")
    print(f"  unit flags: {make_flags_str(config.cflags)}")
    print(f"  final-image order adds {make_flags_str(MSVC_LINK_CFLAGS)} and links with /LTCG")


def generate_build_ninja(
    config: XboxProjectConfig, targets: List[SplitTarget], toolchain: Optional[MsvcToolchain]
) -> None:
    n = SplitNinja(config, __file__)
    n.download_rule()
    objdiff = n.objdiff()
    wrapper_cmd, wrapper_implicit = n.wrapper() if toolchain is not None else ("", [])
    n.newline()

    n.comment("Split the retail XBE into per-unit COFF target objects")
    split_script = config.tools_dir / "xbox_split.py"
    xbe = config.xbe_path()
    splits = config.config_dir() / "splits.txt"
    symbols = config.config_dir() / "symbols.txt"
    summary = config.out_path() / "split.json"
    target_objects = [config.target_obj_path(target.name) for target in targets]
    split_cmd = (
        f"$python {split_script} split --xbe {xbe} --sha1 {config.xbe_sha1} "
        f"--splits {splits} --symbols {symbols} --out {config.out_path() / 'obj'} "
        f"--summary {summary} --auto"
    )
    if toolchain is not None and toolchain.xboxkrnl_lib is not None:
        split_cmd += f" --xboxkrnl-lib {toolchain.xboxkrnl_lib}"
    n.rule(name="xbox_split", command=split_cmd, description="SPLIT $xbe_name", restat=True)
    n.build(
        outputs=[summary, *target_objects],
        rule="xbox_split",
        implicit=[xbe, splits, symbols, split_script],
        variables={"xbe_name": xbe.name},
    )
    n.build(outputs="all_target", rule="phony", inputs=target_objects)
    n.newline()

    sources = [target.source for target in targets if target.source is not None]
    if toolchain is not None:
        n.comment("Compile source with MSVC 7.1 (XDK 5849)")
        include = windows_path(toolchain.include) if toolchain.include is not None else ""
        normalize = f"$python {split_script} normalize $out"
        if is_windows():
            cl_cmd = f'{CHAIN}"set INCLUDE={include}&& {toolchain.cl} $cflags /Fo$out $in && {normalize}"'
        else:
            cl_cmd = f"INCLUDE='{include}' {wrapper_cmd}{toolchain.cl} $cflags /Fo$out $in && {normalize}"
        n.rule(name="xbox_cl", command=cl_cmd, description="CL $out")
        for obj in sources:
            n.build(
                outputs=config.base_obj_path(obj),
                rule="xbox_cl",
                inputs=config.src_dir / obj.source,
                implicit=[toolchain.cl, split_script, *wrapper_implicit],
                variables={"cflags": make_flags_str([*config.cflags, *obj.extra_cflags])},
            )
    n.build(outputs="all_source", rule="phony", inputs=[config.base_obj_path(obj) for obj in sources])
    n.newline()

    downloaded = [objdiff] if config.objdiff_path is None else []
    n.finish(objdiff, ["objdiff.json", "all_source", "all_target", *downloaded], split_script)


def calculate_progress(config: XboxProjectConfig) -> None:
    report_path = config.report_path()
    if report_path.is_file():
        report = json.loads(report_path.read_text(encoding="utf-8"))
        measures = report.get("measures", {})

        def pct(key: str) -> float:
            return float(measures.get(key, 0) or 0)

        print(f"Progress for {config.version} (no link; whole code, auto_* units target-only):")
        print(
            f"  Code: {pct('matched_code_percent'):.2f}% matched "
            f"({measures.get('matched_functions', 0)} / {measures.get('total_functions', 0)} "
            f"functions), fuzzy {pct('fuzzy_match_percent'):.2f}%"
        )
        if int(measures.get("total_data", 0) or 0):
            print(f"  Data: {pct('matched_data_percent'):.2f}% matched")
        else:
            print("  Data: not measured (no data splits in units yet)")
        return
    layout = load_layout(config)
    mapped = layout["mapped_bytes"]
    text = layout["text_bytes"]
    print(f"Xbox {config.version} (no report yet; run `ninja {report_path}`)")
    print(f"  units listed: {len(layout['units'])}, auto units: {len(layout['autos'])}")
    print(f"  symbols: {len(layout['symbols'])}")
    print(f"  .text in listed units: {mapped} / {text} bytes ({100.0 * mapped / text:.2f}%)")
