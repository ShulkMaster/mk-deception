###
# PS2 (SLUS_208.81) build generator.
#
# The PS2 ELF has one merged PROGBITS section and no symbols, so the DTK
# pipeline in project.py cannot split or link it. This generator writes a
# build.ninja and objdiff.json that:
#   - split the whole ELF into assembly with tools/ps2_split.py and assemble
#     it into target objects: the units listed in config/<version>/splits.txt
#     plus generated auto_* units for the section ranges they leave;
#   - compile the shared source of the listed units with mwccps2;
#   - generate an objdiff report for progress, in which the auto_* units are
#     target-only, like DTK's.
# Nothing is linked, so there is no SHA-1 check of a rebuilt ELF; the retail
# ELF itself is verified before splitting.
###

import importlib.util
import json
import os
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, List, Optional

from .project import CHAIN, EXE, make_flags_str
from .split_project import (
    SplitNinja,
    SplitObject,
    SplitProjectConfig,
    SplitTarget,
    generate_objdiff_config,
)

Ps2Object = SplitObject


@dataclass
class Ps2ProjectConfig(SplitProjectConfig):
    elf_sha1: str = ""
    compiler: str = ""  # decomp.me compiler id, e.g. "mwcps2-3.0.1-020123"
    asflags: List[str] = field(default_factory=list)
    # Tool paths; None means download the pinned tag into build/.
    binutils_path: Optional[Path] = None
    binutils_tag: str = ""
    compilers_path: Optional[Path] = None

    def elf_path(self) -> Path:
        return Path("orig") / self.version / self.version

    def asm_path(self, name: str) -> Path:
        return (self.out_path() / "asm" / name).with_suffix(".s")


def target_units(config: Ps2ProjectConfig) -> List[SplitTarget]:
    """Every unit the split writes: configured objects first, then the
    splits.txt units without source and the generated auto_* units."""
    from . import ps2_split

    splits = config.config_dir() / "splits.txt"
    sections, units = ps2_split.read_splits(splits)
    config.check_objects([unit.name for unit in units])
    sourced = {obj.name for obj in config.objects}
    targets = [SplitTarget(obj.name, obj, False) for obj in config.objects]
    for unit in units:
        if unit.name not in sourced:
            print(f"Note: {unit.name} has no source in configure.py; target only")
            targets.append(SplitTarget(unit.name, None, False))
    autos = ps2_split.auto_units(sections, units, str(splits))
    targets += [SplitTarget(unit.name, None, True) for unit in autos]
    return targets


def generate_build(config: Ps2ProjectConfig) -> None:
    if importlib.util.find_spec("spimdisasm") is None:
        print(
            "Warning: spimdisasm is not installed for this Python; the PS2 split "
            "step will fail.\n"
            "    python3 -m pip install -r tools/requirements-ps2.txt"
        )
    targets = target_units(config)
    generate_build_ninja(config, targets)
    generate_objdiff_config(config, targets)


def generate_build_ninja(config: Ps2ProjectConfig, targets: List[SplitTarget]) -> None:
    n = SplitNinja(config, __file__)

    ###
    # Tooling
    ###
    n.comment("Tooling")
    n.download_rule()
    objdiff = n.objdiff()

    if config.binutils_path is not None:
        binutils = config.binutils_path
        binutils_implicit = None
    else:
        binutils = config.build_dir / "ps2_binutils"
        binutils_implicit = binutils
        n.download(binutils, "ps2_binutils", config.binutils_tag)
    gnu_as = binutils / f"mips-ps2-decompals-as{EXE}"

    provided_compiler = (
        config.compilers_path / "PS2" / config.compiler
        if config.compilers_path is not None
        else None
    )
    if provided_compiler is not None and (provided_compiler / "mwccps2.exe").is_file():
        compiler_dir = provided_compiler
        compiler_implicit = None
    else:
        compiler_dir = config.build_dir / "ps2_compilers" / "PS2" / config.compiler
        compiler_implicit = compiler_dir
        n.download(compiler_dir, "ps2_compiler", config.compiler)
    mwcc = compiler_dir / "mwccps2.exe"

    wrapper_cmd, wrapper_implicit = n.wrapper()
    n.newline()

    ###
    # Split the retail ELF
    ###
    n.comment("Split the retail ELF into assembly")
    asm_dir = config.out_path() / "asm"
    split_script = config.tools_dir / "ps2_split.py"
    elf = config.elf_path()
    splits = config.config_dir() / "splits.txt"
    symbols = config.config_dir() / "symbols.txt"
    n.rule(
        name="ps2_split",
        command=(
            f"$python {split_script} --elf {elf} --sha1 {config.elf_sha1} "
            f"--splits {splits} --symbols {symbols} --out {asm_dir}"
        ),
        description="SPLIT $elf_name",
    )
    macro_inc = asm_dir / "macro.inc"
    n.build(
        outputs=[macro_inc, *(config.asm_path(t.name) for t in targets)],
        rule="ps2_split",
        implicit=[elf, splits, symbols, split_script],
        variables={"elf_name": elf.name},
    )
    n.newline()

    n.comment("Assemble target objects")
    n.rule(
        name="ps2_as",
        command=f"{CHAIN}{gnu_as} $asflags -I {asm_dir} -o $out $in",
        description="AS $out",
    )
    for target in targets:
        n.build(
            outputs=config.target_obj_path(target.name),
            rule="ps2_as",
            inputs=config.asm_path(target.name),
            implicit=[binutils_implicit or gnu_as, macro_inc],
            variables={"asflags": make_flags_str(config.asflags)},
        )
    n.build(
        outputs="all_target",
        rule="phony",
        inputs=[config.target_obj_path(t.name) for t in targets],
    )
    n.newline()

    ###
    # Compile shared source
    ###
    n.comment("Compile source with mwccps2")
    mwcc_cmd = f"{wrapper_cmd}{mwcc} $cflags -MMD -c $in -o $basedir"
    mwcc_implicit: List[Any] = [compiler_implicit or mwcc, *wrapper_implicit]
    if os.name != "nt":
        transform_dep = config.tools_dir / "transform_dep.py"
        mwcc_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_implicit.append(transform_dep)
    n.rule(
        name="mwcc",
        command=mwcc_cmd,
        description="MWCC $out",
        depfile="$basefile.d",
        deps="gcc",
    )
    for obj in config.objects:
        out_path = config.base_obj_path(obj)
        cflags = [*config.cflags, *obj.extra_cflags]
        n.build(
            outputs=out_path,
            rule="mwcc",
            inputs=config.src_dir / obj.source,
            implicit=mwcc_implicit,
            variables={
                "cflags": make_flags_str(cflags),
                "basedir": os.path.dirname(out_path),
                "basefile": out_path.with_suffix(""),
            },
        )
    n.build(
        outputs="all_source",
        rule="phony",
        inputs=[config.base_obj_path(obj) for obj in config.objects],
    )
    n.newline()

    n.finish(objdiff, [objdiff, "objdiff.json", "all_source", "all_target"], split_script)


def calculate_progress(config: Ps2ProjectConfig) -> None:
    report_path = config.report_path()
    if not report_path.is_file():
        sys.exit(f"Report {report_path} not found; run `ninja {report_path}` first")
    report = json.loads(report_path.read_text(encoding="utf-8"))
    measures = report.get("measures", {})

    def pct(key: str) -> float:
        return float(measures.get(key, 0) or 0)

    print(f"Progress for {config.version} (no link; whole ELF, auto_* units target-only):")
    print(
        f"  Code: {pct('matched_code_percent'):.2f}% matched "
        f"({measures.get('matched_functions', 0)} / "
        f"{measures.get('total_functions', 0)} functions), "
        f"fuzzy {pct('fuzzy_match_percent'):.2f}%"
    )
    print(f"  Data: {pct('matched_data_percent'):.2f}% matched")
