#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import subprocess
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object as ProjectObject,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)
from tools import ps2_project
from extern.sdk import sdk_configure


class Object(ProjectObject):
    # Accepts `Matching` or `Matching(...)` as the status; tools.project stores a bool.
    def __init__(self, completed: Any, name: str, **options: Any) -> None:
        super().__init__(bool(completed), name, **options)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GQNE5D",  # 0 -- USA (DOL-GQNE-USA)
    "SLUS_208.81",  # 1 -- PS2 USA (SLUS-20881)
]
PS2_VERSIONS = ["SLUS_208.81"]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

if not Path("extern/gameware/src").is_dir():
    try:
        subprocess.run(["git", "submodule", "update", "--init", "--recursive"], check=True)
    except (OSError, subprocess.CalledProcessError) as e:
        sys.exit(f"Failed to fetch git submodules ({e}); run `git submodule update --init --recursive`.")

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.3"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

gcdisplay_asset_dir = Path("build") / config.version / "include" / "platform"
gcdisplay_asset_outputs = [
    gcdisplay_asset_dir / "gcdisplay_loading_palette.inc",
    gcdisplay_asset_dir / "gcdisplay_loading_image.inc",
]
retail_include_dir = Path("build") / config.version / "include"
retail_include_outputs = [
    retail_include_dir / "platform" / "gcmcardmsg_text_literals.inc",
    retail_include_dir / "game" / "nbc_general_text.inc",
    retail_include_dir / "runtime" / "fonts_data.inc",
    retail_include_dir / "src" / "game" / "ai_big_boss_reaction_table.inc",
    retail_include_dir / "src" / "game" / "ai_pchr_state_weights.inc",
    retail_include_dir / "src" / "game" / "moves_scan_tables.inc",
    retail_include_dir / "src" / "game" / "reactions_table.inc",
    retail_include_dir / "src" / "game" / "reactions_table_prototypes.inc",
    retail_include_dir / "src" / "game" / "sound_bank_data.inc",
    retail_include_dir / "src" / "game" / "sound_call_tables.inc",
    retail_include_dir / "src" / "math" / "gxmath_sqrt_table.inc",
]
retail_include_inputs = [
    Path("build") / config.version / "obj" / name
    for name in [
        "ai.o",
        "fonts.o",
        "gxMath.o",
        "gcmcardmsg.o",
        "moves.o",
        "nbc.o",
        "pselect.o",
        "reactions.o",
        "sound.o",
    ]
]
asm_sequence_manifest = Path("config") / config.version / "asm_sequences.json"
asm_sequence_output = retail_include_dir / "runtime" / "asm_sequences.inc"
asm_sequence_inputs = [
    Path("build") / config.version / "asm" / path
    for path in [
        "mk_proc.s",
        "Runtime.PPCEABI.H.a/Gecko_setjmp.s",
        "Runtime.PPCEABI.H.a/runtime.s",
        "libmwsfdg.a/crimw/dev/sofdec/src/sfdcore/mpv/mpv_umc.s",
        "libmwsfdg.a/crimw/dev/sofdec/src/cft/srcgc/cftyp422_ppc.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/dolphin_trk.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/dolphin_trk_glue.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/targimpl.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/flush_cache.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/mpc_7xx_603e.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Export/targsupp.s",
        "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/__exception.s",
        "os.a/__start.s",
        "os.a/OS.s",
        "os.a/OSContext.s",
        "os.a/OSMemory.s",
        "os.a/OSReset.s",
        "rpskin.a/skingcnasm.s",
    ]
]
config.custom_build_rules = [
    {
        "name": "gcdisplay_assets",
        "command": "$python tools/generate_gcdisplay_assets.py $in $out_dir",
        "description": "ASSETS gcdisplay",
        "restat": True,
    },
    {
        "name": "retail_includes",
        "command": (
            "$python tools/generate_retail_includes.py "
            "--object-root $object_root --output-root $output_root"
        ),
        "description": "RETAIL INCLUDES",
        "restat": True,
    },
    {
        "name": "asm_sequences",
        "command": (
            "$python tools/generate_asm_sequences.py "
            "--manifest $manifest --version $version --build-root build"
        ),
        "description": "RETAIL ASM SEQUENCES",
        "restat": True,
    },
]
config.custom_build_steps = {
    "pre-compile": [
        {
            "outputs": gcdisplay_asset_outputs,
            "rule": "gcdisplay_assets",
            "inputs": Path("build") / config.version / "obj" / "gcdisplay.o",
            "implicit": [Path("tools/generate_gcdisplay_assets.py")],
            "variables": {"out_dir": gcdisplay_asset_dir},
        },
        {
            "outputs": retail_include_outputs,
            "rule": "retail_includes",
            "inputs": retail_include_inputs,
            "implicit": [Path("tools/generate_retail_includes.py")],
            "variables": {
                "object_root": Path("build") / config.version / "obj",
                "output_root": retail_include_dir,
            },
        },
        {
            "outputs": asm_sequence_output,
            "rule": "asm_sequences",
            "inputs": asm_sequence_inputs,
            "implicit": [Path("tools/generate_asm_sequences.py"), asm_sequence_manifest],
            "variables": {
                "manifest": asm_sequence_manifest,
                "version": config.version,
            },
        },
    ],
}

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
# Request preset on decomp.me Discord; see CONTRIBUTING.md
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-sym on",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    "-i extern/gameware/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    cflags_base.append("-DDEBUG=1")
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

config.linker_version = "GC/2.7"

game_mw_version = "GC/2.7"
softdec_mw_version = game_mw_version


# PrimeDecomp SDK (extern/sdk). An SdkObject keeps the MKD unit name and is built
# from the PrimeDecomp source, compiler, flags and headers for SDK_VERSION.
# Its include path holds only the SDK headers.
SDK_DIR = "extern/sdk"
SDK_VERSION = sdk_configure.sdk_versions(SDK_DIR)["DOLPHIN_2004_04"]
cflags_sdk_base = [
    *(
        flag
        for flag in cflags_base
        if not flag.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION"))
    ),
    f"-i {SDK_DIR}/include",
    f"-i {SDK_DIR}/libc",
    f"-DSDK_VERSION={SDK_VERSION}",
]
sdk_objects = {
    obj.name: (lib, obj)
    for lib in sdk_configure.modules_for(SDK_VERSION, cflags_sdk_base, sdk_dir=SDK_DIR)
    for obj in lib["objects"]
}


def SdkObject(completed: bool, name: str, source: str) -> Object:
    lib, obj = sdk_objects[source]
    return Object(
        completed,
        name,
        source=source,
        src_dir=obj.options["src_dir"] or lib["src_dir"],
        mw_version=obj.options["mw_version"] or lib["mw_version"],
        cflags=obj.options["cflags"] or lib["cflags"],
        extra_cflags=obj.options["extra_cflags"],
    )


# Helper function for Dolphin libraries
def DolphinLib(
    lib_name: str, objects: List[Object], mw_version: str = "GC/1.2.5n"
) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": mw_version,
        "cflags": cflags_base,
        "progress_category": "sdk",
        "objects": objects,
    }


cflags_gameware_gcn = [
    "-DGW_RW_VERSION=0x36003",
    "-DGW_PLATFORM_GCN",
]

cflags_game = [
    *cflags_base,
    *cflags_gameware_gcn,
]

cflags_renderware = [
    *cflags_base,
    "-lang=c",
    "-fp fmadd",
    "-fp_contract off",
    "-char signed",
    "-str reuse",
    "-common off",
    "-O4,p",
    *cflags_gameware_gcn,
]


def RenderWareLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "src_dir": "extern/gameware/src",
        "cflags": cflags_renderware,
        "progress_category": "renderware",
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


class MatchingStatus:
    """`Matching` links the object for every version.
    `Matching("GQNE5D", ...)` links it only for the versions listed."""

    def __bool__(self) -> bool:
        return True

    def __call__(self, *versions: str) -> bool:
        for version in versions:
            if version not in VERSIONS:
                raise ValueError(f"Unknown version in Matching: {version}")
        return config.version in versions


Matching = MatchingStatus()       # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


config.warn_missing_config = False
config.warn_missing_source = False
config.libs = [
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": game_mw_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/__mem.o",
                source="runtime/__mem.c",
            ),
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/__va_arg.o",
                source="runtime/__va_arg.c",
            ),
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/__init_cpp_exceptions.o",
                source="runtime/__init_cpp_exceptions.cpp",
            ),
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/global_destructor_chain.o",
                source="runtime/global_destructor_chain.c",
            ),
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/runtime.o",
                source="runtime/runtime.c",
            ),
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/Gecko_setjmp.o",
                source="runtime/Gecko_setjmp.c",
            ),
            Object(
                Matching,
                "Runtime.PPCEABI.H.a/GCN_mem_alloc.o",
                source="runtime/GCN_mem_alloc.c",
                extra_cflags=["-str reuse,nopool,readonly"],
            ),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "mw_version": game_mw_version,
        "cflags": [*cflags_runtime, "-inline deferred", "-sdata 0", "-sdata2 0"],
        "progress_category": "sdk",
        "objects": [
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/usr_put.o",
                source="dolphin/trk_minnow_dolphin/usr_put.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/dispatch.o",
                source="dolphin/trk_minnow_dolphin/dispatch.c",
                extra_cflags=["-str reuse,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/nubevent.o",
                source="dolphin/trk_minnow_dolphin/nubevent.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/nubinit.o",
                source="dolphin/trk_minnow_dolphin/nubinit.c",
                extra_cflags=["-str reuse,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/serpoll.o",
                source="dolphin/trk_minnow_dolphin/serpoll.c",
                extra_cflags=["-sdata 8", "-str reuse,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/runtime_libs/gamedev/cust_connection/utils/common/CircleBuffer.o",
                source="dolphin/trk_minnow_dolphin/CircleBuffer.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/runtime_libs/gamedev/cust_connection/utils/common/MWTrace.o",
                source="dolphin/trk_minnow_dolphin/MWTrace.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/runtime_libs/gamedev/cust_connection/utils/gc/MWCriticalSection_gc.o",
                source="dolphin/trk_minnow_dolphin/MWCriticalSection_gc.cpp",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/runtime_libs/gamedev/cust_connection/cc/exi2/GCN/EXI2_DDH_GCN/main.o",
                source="dolphin/trk_minnow_dolphin/EXI2_DDH_GCN/main.c",
                extra_cflags=["-sdata 8", "-str reuse,nopool,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/runtime_libs/gamedev/cust_connection/cc/exi2/GCN/EXI2_GDEV_GCN/main.o",
                source="dolphin/trk_minnow_dolphin/EXI2_GDEV_GCN/main.c",
                extra_cflags=["-sdata 8", "-str reuse,nopool,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/mem_TRK.o",
                source="dolphin/trk_minnow_dolphin/mem_TRK.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/mainloop.o",
                source="dolphin/trk_minnow_dolphin/mainloop.c",
                extra_cflags=["-enum min"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/notify.o",
                source="dolphin/trk_minnow_dolphin/notify.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/main_TRK.o",
                source="dolphin/trk_minnow_dolphin/main_TRK.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/dolphin_trk_glue.o",
                source="dolphin/trk_minnow_dolphin/dolphin_trk_glue.c",
                extra_cflags=["-str reuse,nopool,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/dolphin_trk.o",
                source="dolphin/trk_minnow_dolphin/dolphin_trk.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Export/mslsupp.o",
                source="dolphin/trk_minnow_dolphin/mslsupp.c",
                cflags=[*cflags_runtime, "-sdata 0", "-sdata2 0", "-enum min"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/UDP_Stubs.o",
                source="dolphin/trk_minnow_dolphin/UDP_Stubs.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/msg.o",
                source="dolphin/trk_minnow_dolphin/msg.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/support.o",
                source="dolphin/trk_minnow_dolphin/support.c",
                extra_cflags=["-str reuse,nopool,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/msghndlr.o",
                source="dolphin/trk_minnow_dolphin/msghndlr.c",
                extra_cflags=["-str reuse,nopool,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/targimpl.o",
                source="dolphin/trk_minnow_dolphin/targimpl.c",
                extra_cflags=["-str reuse,nopool,readonly"],
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/flush_cache.o",
                source="dolphin/trk_minnow_dolphin/flush_cache.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/mpc_7xx_603e.o",
                source="dolphin/trk_minnow_dolphin/mpc_7xx_603e.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Export/targsupp.o",
                source="dolphin/trk_minnow_dolphin/targsupp.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Processor/ppc/Generic/__exception.o",
                source="dolphin/trk_minnow_dolphin/__exception.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/targcont.o",
                source="dolphin/trk_minnow_dolphin/targcont.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Os/dolphin/target_options.o",
                source="dolphin/trk_minnow_dolphin/target_options.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/mutex_TRK.o",
                source="dolphin/trk_minnow_dolphin/mutex_TRK.c",
            ),
            Object(
                Matching,
                "TRK_MINNOW_DOLPHIN.a/MetroTRK/Portable/msgbuf.o",
                source="dolphin/trk_minnow_dolphin/msgbuf.c",
            ),
        ],
    },
    DolphinLib(
        "OdemuExi2",
        [
            Object(
                Matching,
                "OdemuExi2.a/OdemuExi2Lib/DebuggerDriver.o",
                source="dolphin/odemuexi2/DebuggerDriver.c",
            ),
        ],
    ),
    {
        "lib": "MSL_C.PPCEABI.bare.H",
        "mw_version": game_mw_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/FILE_POS.o",
                source="runtime/FILE_POS.C",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/buffer_io.o",
                source="runtime/buffer_io.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.o",
                source="runtime/e_rem_pio2.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/ansi_files.o",
                source="runtime/ansi_files.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.o",
                source="runtime/ansi_fp.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.o",
                source="runtime/e_fmod.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/mbstring.o",
                source="runtime/mbstring.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.o",
                source="runtime/e_log.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/mem_funcs.o",
                source="runtime/mem_funcs.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.o",
                source="runtime/e_atan2.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/PPC_EABI/SRC/math_ppc.o",
                source="runtime/math_ppc.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.o",
                source="runtime/e_pow.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.o",
                source="runtime/k_rem_pio2.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.o",
                source="runtime/e_sqrt.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.o",
                source="runtime/s_atan.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.o",
                source="runtime/s_ldexp.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/abort_exit.o",
                source="runtime/abort_exit.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.o",
                source="runtime/s_floor.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/mem.o",
                source="runtime/mem.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/qsort.o",
                source="runtime/qsort.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/printf.o",
                source="runtime/printf.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/strtold.o",
                source="runtime/strtold.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/strtoul.o",
                source="runtime/strtoul.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.o",
                source="runtime/s_modf.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.o",
                source="runtime/s_ceil.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/extras.o",
                source="runtime/extras.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log10.o",
                source="runtime/e_log10.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/PPC_EABI/SRC/uart_console_io_gcn.o",
                source="runtime/uart_console_io_gcn.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.o",
                source="runtime/k_cos.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.o",
                source="runtime/s_sin.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.o",
                source="runtime/s_cos.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/char_io.o",
                source="runtime/char_io.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/direct_io.o",
                source="runtime/direct_io.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/file_io.o",
                source="runtime/file_io.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/locale.o",
                source="runtime/locale.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/string.o",
                source="runtime/string.c",
            ),
            SdkObject(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/float.o",
                "Runtime/float.c",
            ),
            Object(
                Matching("GQNE5D"),
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/alloc.o",
                source="runtime/alloc.c",
                extra_cflags=["-use_lmw_stmw on", "-str reuse,pool,readonly"],
            ),
            SdkObject(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/errno.o",
                "Runtime/errno.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/wchar_io.o",
                source="runtime/wchar_io.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/signal.o",
                source="runtime/signal.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.o",
                source="runtime/k_sin.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.o",
                source="runtime/w_pow.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.o",
                source="runtime/s_frexp.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_sqrt.o",
                source="runtime/w_sqrt.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.o",
                source="runtime/w_atan2.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log10.o",
                source="runtime/w_log10.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.o",
                source="runtime/w_log.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.o",
                source="runtime/w_fmod.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.o",
                source="runtime/s_copysign.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/ctype.o",
                source="runtime/ctype.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/rand.o",
                source="runtime/rand.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/scanf.o",
                source="runtime/scanf.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/MSL_Common/Src/misc_io.o",
                source="runtime/misc_io.c",
            ),
            Object(
                Matching,
                "MSL_C.PPCEABI.bare.H.a/MSL/MSL_C/PPC_EABI/SRC/critical_regions.gamecube.o",
                source="runtime/critical_regions.gamecube.c",
            ),
        ],
    },
    {
        "lib": "game",
        "mw_version": game_mw_version,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(Matching, "debug_file.o", source="runtime/debug_file.c"),
            Object(Matching("GQNE5D"), "mk_cmdscript.o", source="runtime/mk_cmdscript.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "script_functions.o", source="runtime/script_functions.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "mk_hwfile.o", source="runtime/mk_hwfile.c",
                   extra_cflags=["-inline on,noauto,deferred", "-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "mk_fileinfo.o", source="runtime/mk_fileinfo.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "pakfile.o", source="runtime/pakfile.c"),
            Object(Matching, "mk_vtbl.o", source="runtime/mk_vtbl.c"),
            Object(Matching,
                "mk_plugins.o",
                source="runtime/mk_plugins.c",
                extra_cflags=["-use_lmw_stmw on", "-O4,s"],
            ),
            Object(Matching, "gxVect.o", source="math/gxVect.c"),
            Object(Matching("GQNE5D"), "gxQuat.o", source="math/gxQuat.c", extra_cflags=["-use_lmw_stmw on", "-O4,s", "-opt nocse"]),
            Object(
                Matching,
                "gxMat.o",
                source="math/gxMat.c",
                extra_cflags=["-use_lmw_stmw on", "-O4,s"],
            ),
            Object(Matching, "gxMath.o", source="math/gxMath.c"),
            Object(Matching("GQNE5D"), "mk_math.o", source="math/mk_math.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching, "MovieSubtitle_GC.o", source="movie/MovieSubtitle_GC.cpp"),
            Object(Matching, "fog.o", source="platform/fog.c"),
            Object(Matching, "fast_rw.o", source="platform/fast_rw.c"),
            Object(Matching, "gcspecskin.o", source="game/gcspecskin.c",
                   extra_cflags=(["-O4,s", "-use_lmw_stmw on", "-inline auto,deferred"] if config.version == "GQNE5D" else (["-O4,s", "-use_lmw_stmw on"]))),
            Object(Matching, "gcinstance.o", source="platform/gcinstance.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "gcpipemanager.o", source="platform/gcpipemanager.c",
                   extra_cflags=["-O3,s", "-use_lmw_stmw on", "-inline auto,deferred"]),
            Object(Matching, "joy.o", source="platform/joy.c", extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching, "MovieConfig.o", source="movie/MovieConfig.cpp"),
            Object(Matching, "MovieManager.o", source="movie/MovieManager.cpp",
                   extra_cflags=["-use_lmw_stmw on", "-inline noauto,deferred", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "MovieManagerGC_Disp.o", source="movie/MovieManagerGC_Disp.cpp", extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline auto,deferred,level=2", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "MkMovies.o", source="movie/MkMovies.cpp",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "gprofile_gcn.o", source="platform/gprofile_gcn.c"),
            Object(Matching, "mwMemNewDelete.o", source="mw/mwMemNewDelete.cpp"),
            Object(Matching, "mwFileGlue.o", source="mw/mwFileGlue.cpp",
                   extra_cflags=["-str reuse,pool,readonly"]),
            Object(
                Matching,
                "MovieManagerGC_RW_Disp.o",
                source="movie/MovieManagerGC_RW_Disp.cpp",
                extra_cflags=["-use_lmw_stmw", "on", "-O4,s"],
            ),
            Object(Matching, "pwrbar.o", source="game/pwrbar.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "fx.o", source="game/fx.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching, "jab.o", source="game/jab.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "blood.o", source="game/blood.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "pfxscript.o", source="game/pfxscript.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline noauto"]),
            Object(Matching("GQNE5D"), "reactions.o", source="game/reactions.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly", "-inline noauto"]),
            Object(Matching("GQNE5D"), "fatality.o", source="game/fatality.c",
                   extra_cflags=(["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly", "-inline auto,deferred"] if config.version == "GQNE5D" else (["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly"]))),
            Object(Matching("GQNE5D"), "ncs.o", source="game/ncs.c",
                   extra_cflags=(["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-inline noauto,deferred"] if config.version == "GQNE5D" else (["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]))),
            Object(Matching("GQNE5D"), "collision.o", source="game/collision.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline noauto,deferred"]),
            Object(Matching("GQNE5D"), "ejb.o", source="game/ejb.c",
                   extra_cflags=["-inline noauto", "-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "moves.o", source="game/moves.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "mwMem_MultiThread.o", source="mw/mwMem_MultiThread.c"),
            Object(Matching, "mwMemPlatform.o", source="mw/mwMemPlatform.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching, "mwMemPriv.o", source="mw/mwMemPriv.c",
                   extra_cflags=["-opt", "off", "-O4,s"]),
            Object(Matching("GQNE5D"), "mwMemHdrless.o", source="mw/mwMemHdrless.c",
                   extra_cflags=["-opt", "off", "-O4,s", "-use_lmw_stmw on", "-inline noauto"]),
            Object(Matching, "mwMemDebug.o", source="mw/mwMemDebug.c",
                   extra_cflags=["-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "mwMemFixed.o", source="mw/mwMemFixed.c",
                   extra_cflags=["-use_lmw_stmw on", "-O3,s"]),
            Object(Matching("GQNE5D"), "mwMemNormal.o", source="mw/mwMemNormal.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching, "mwMem.o", source="mw/mwMem.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline auto,deferred,level=2",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "sound_assets.o", source="game/sound_assets.c"),
            Object(Matching, "sound_settings.o", source="game/sound_settings.c"),
            Object(Matching, "sound_groups.o", source="game/sound_groups.c"),
            Object(Matching, "anims.o", source="runtime/anims.c"),
            Object(Matching("GQNE5D"), "mk_anim.o", source="runtime/mk_anim.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "controller.o", source="game/controller.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline deferred",
                                 "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "switch.o", source="game/switch.c", extra_cflags=(["-O4,s", "-use_lmw_stmw on"] if config.version == "GQNE5D" else ([]))),
            Object(Matching("GQNE5D"), "game.o", source="game/game.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "plyr.o", source="game/plyr.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly", "-inline noauto"]),
            Object(Matching, "io.o", source="platform/io.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline auto,deferred",
                                 "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "shadow.o", source="runtime/shadow.c", extra_cflags=["-use_lmw_stmw on", "-O4,s", "-opt noloop", "-inline auto,deferred", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "hashtable.o", source="runtime/hashtable.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching, "section_config.o", source="runtime/section_config.c"),
            Object(Matching, "section_slot_file.o", source="runtime/section_slot_file.c", extra_cflags=["-use_lmw_stmw on", "-str reuse,pool,readonly", "-O4,s", "-inline noauto"]),
            Object(Matching, "section.o", source="runtime/section.c", extra_cflags=["-use_lmw_stmw on", "-str reuse,pool,readonly", "-O4,s"]),
            Object(Matching("GQNE5D"), "asset.o", source="runtime/asset.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching, "bgnd_nbc.o", source="game/bgnd_nbc.c"),
            Object(Matching, "specular.o", source="game/specular.c", extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching("GQNE5D"), "minigames.o", source="game/minigames.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly",
                                 "-inline deferred,level=2"]),
            Object(Matching("GQNE5D"), "pz_moves.o", source="game/pz_moves.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "pz_fatality.o", source="game/pz_fatality.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching("GQNE5D"), "pz_fighters.o", source="game/pz_fighters.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "mk_chess.o", source="game/mk_chess.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly",
                                 "-inline noauto,deferred"]),
            Object(Matching, "bgnd_jmt.o", source="game/bgnd_jmt.c", extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "bgnd_jtb.o", source="game/bgnd_jtb.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "mcardmsg.o", source="game/mcardmsg.c",
                   extra_cflags=["-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "memcard.o", source="game/memcard.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly",
                                 "-inline auto,level=2"]),
            Object(Matching("GQNE5D"), "sound.o", source="game/sound.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "nbc.o", source="game/nbc.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"]),
            Object(Matching, "acb.o", source="game/acb.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "image.o", source="runtime/image.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "fonts.o", source="runtime/fonts.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching("GQNE5D"), "tga.o", source="runtime/tga.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str", "reuse,pool,readonly"]),
            Object(Matching, "instance.o", source="runtime/instance.c", extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching("GQNE5D"), "light.o", source="runtime/light.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-pragma \"opt_propagation off\""]),
            Object(Matching, "gcInit.o", source="platform/gcInit.c"),
            Object(Matching, "gcdisplay.o", source="platform/gcdisplay.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "main.o", source="platform/main.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching, "gcARam.o", source="platform/gcARam.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-opt", "nocse",
                                 "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "mtRand2.o", source="runtime/mtRand2.c", extra_cflags=["-O4,s"]),
            Object(Matching("GQNE5D"), "utils.o", source="runtime/utils.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "mk_mem.o", source="runtime/mk_mem.c",
                   extra_cflags=["-opt", "off", "-O4,s", "-use_lmw_stmw on"]),
            Object(Matching("GQNE5D"), "mk_struct.o", source="runtime/mk_struct.c",
                   extra_cflags=["-use_lmw_stmw on", "-str reuse,pool,readonly", "-O4,s",
                                 "-inline on,noauto"]),
            Object(Matching, "mk_pdata.o", source="runtime/mk_pdata.c",
                   extra_cflags=["-use_lmw_stmw on", "-opt", "off", "-O4,s"]),
            Object(Matching("GQNE5D"), "mk_proc.o", source="runtime/mk_proc.c",
                   extra_cflags=["-opt", "off", "-O4,s", "-use_lmw_stmw on"]),
            Object(Matching("GQNE5D"), "mk_pebble.o", source="runtime/mk_pebble.c",
                   extra_cflags=["-O3,s", "-use_lmw_stmw on"]),
            Object(Matching("GQNE5D"), "mk_obj.o", source="runtime/mk_obj.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "mk_particle.o", source="runtime/mk_particle.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline auto,deferred"]),
            Object(Matching("GQNE5D"), "bgnd.o", source="game/bgnd.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str", "reuse,pool,readonly", "-inline auto,deferred,level=2"]),
            Object(Matching("GQNE5D"), "bgnd_mab.o", source="game/bgnd_mab.c",
                   extra_cflags=(["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-inline auto,deferred"] if config.version == "GQNE5D" else (["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]))),
            Object(Matching("GQNE5D"), "constrain.o", source="game/constrain.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching, "ai.o", source="game/ai.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline noauto"]),
            Object(Matching, "jmt.o", source="game/jmt.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "projectile.o", source="game/projectile.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on"]),
            Object(Matching("GQNE5D"), "konquest.o", source="game/konquest.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred,level=2"]),
            Object(Matching("GQNE5D"), "konquest_missions.o",
                   source="game/konquest_missions.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "konquest_npc.o", source="game/konquest_npc.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred,level=2"]),
            Object(Matching("GQNE5D"), "konquest_interior.o",
                   source="game/konquest_interior.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred,level=2"]),
            Object(Matching("GQNE5D"), "konquest_time.o",
                   source="game/konquest_time.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred,level=2"]),
            Object(Matching("GQNE5D"), "cam.o", source="runtime/cam.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-inline auto,deferred"]),
            Object(Matching, "krypt.o", source="game/krypt.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred"]),
            Object(Matching, "mab.o", source="game/mab.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "gcmcicon.o", source="platform/gcmcicon.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly", "-inline deferred"]),
            Object(Matching("GQNE5D"), "gcmcard.o", source="platform/gcmcard.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly", "-inline auto,deferred"]),
            Object(Matching("GQNE5D"), "gcmcardmsg.o", source="platform/gcmcardmsg.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-opt nocse",
                                 "-inline noauto,deferred", "-str reuse,pool,readonly"]),
            Object(Matching, "gcio.o", source="platform/gcio.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching, "disc_error.o", source="platform/disc_error.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str", "reuse,pool,readonly"]),
            Object(Matching, "gcutils.o", source="platform/gcutils.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s", "-common off",
                                 "-inline auto,deferred",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "settings.o", source="game/settings.c", extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "nis.o", source="game/nis.c", extra_cflags=(["-use_lmw_stmw on", "-O3,s", "-str reuse,pool,readonly"] if config.version == "GQNE5D" else (["-use_lmw_stmw on", "-O3,p", "-str reuse,pool,readonly"]))),
            Object(Matching("GQNE5D"), "attract.o", source="game/attract.c", extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"]),
            Object(Matching, "menu.o", source="game/menu.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "pselect.o", source="game/pselect.c",
                   extra_cflags=(["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"] if config.version == "GQNE5D" else (["-O4,s", "-use_lmw_stmw on"]))),
            Object(Matching("GQNE5D"), "cloth.o", source="game/cloth.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline auto,deferred,level=2"]),
            Object(Matching("GQNE5D"), "weapon.o", source="game/weapon.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "ladder.o", source="game/ladder.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-inline auto,deferred"]),
            Object(Matching("GQNE5D"), "ending.o", source="game/ending.c", extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly"]),
            Object(Matching, "mwScreenEngineGlue.o", source="mw/mwScreenEngineGlue.cpp",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on", "-bool off", "-RTTI on", "-str reuse,pool,readonly", "-inline auto,deferred,level=2"]),
            Object(Matching, "plyrprofile.o", source="game/plyrprofile.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str reuse,pool,readonly",
                                 "-inline noauto,deferred"]),
            Object(Matching, "konquest_items.o", source="game/konquest_items.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly"]),
            Object(Matching, "mwMemHeap.o", source="mw/mwMemHeap.c",
                   extra_cflags=["-O4,s", "-use_lmw_stmw on",
                                 "-str", "reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "konquest_nav.o", source="game/konquest_nav.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred,level=2"]),
            Object(Matching, "display.o", source="platform/display.c", extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching("GQNE5D"), "jdn.o", source="game/jdn.c", extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"]),
            Object(Matching, "mk_render.o", source="runtime/mk_render.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s"]),
            Object(Matching("GQNE5D"), "konquest_save.o", source="game/konquest_save.c",
                   extra_cflags=["-use_lmw_stmw on", "-O4,s",
                                 "-str reuse,pool,readonly",
                                 "-inline auto,deferred,level=2"]),
        ],
    },
    {
        "lib": "libadxgca",
        "mw_version": game_mw_version,
        "cflags": cflags_base,
        "progress_category": "sofdec",
        "objects": [
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsvm.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsvm.c",
                extra_cflags=["-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxf/adx_fcch.o",
                source="libadxgca/crimw/dev/adx/src/adxf/adx_fcch.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxf/adx_fini.o",
                source="libadxgca/crimw/dev/adx/src/adxf/adx_fini.c",
                extra_cflags=["-O2,p", "-sdata", "0", "-sdata2", "0",
                              "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxf/adx_fs.o",
                source="libadxgca/crimw/dev/adx/src/adxf/adx_fs.c",
                extra_cflags=["-O4,p", "-sdata", "0", "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/gcci/gcci_sub.o",
                source="libadxgca/crimw/dev/adx/src/gcci/gcci_sub.c",
                extra_cflags=["-O1", "-sdata", "0",
                              "-pragma", "\"explicit_zero_data on\""],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_sfa.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_sfa.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_bahx.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_bahx.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/srcgc/adx_gc.o",
                source="libadxgca/crimw/dev/adx/src/adxt/srcgc/adx_gc.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/srcgc/adx_rnaa.o",
                source="libadxgca/crimw/dev/adx/src/adxt/srcgc/adx_rnaa.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching("GQNE5D"),
                "libadxgca.a//crimw/dev/adx/src/adxt/srcgc/adx_mgc.o",
                source="libadxgca/crimw/dev/adx/src/adxt/srcgc/adx_mgc.c",
                extra_cflags=[
                    "-O2,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-inline noauto,deferred"
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/srcgc/adx_sugc.o",
                source="libadxgca/crimw/dev/adx/src/adxt/srcgc/adx_sugc.c",
                extra_cflags=[
                    "-O2,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly"
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_stmc.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_stmc.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                    "-inline", "auto,deferred",
                ],
            ),
            Object(
                Matching("GQNE5D"),
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_bsc.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_bsc.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_sje.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_sje.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_sjd.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_sjd.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_tsvr.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_tsvr.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching("GQNE5D"),
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_tlk.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_tlk.c",
                extra_cflags=(["-O4,p", "-sdata", "0", "-sdata2", "0", "-str", "reuse,readonly", "-use_lmw_stmw", "on", "-lang=c++", "-inline", "auto,deferred"] if config.version == "GQNE5D" else ([
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ])),
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_inis.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_inis.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_fsvr.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_fsvr.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_insh.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_insh.c",
                extra_cflags=["-O2,p", "-sdata", "0", "-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_xpnd.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_xpnd.c",
                extra_cflags=["-O4,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_bau.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_bau.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                    "-use_lmw_stmw",
                    "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_bwav.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_bwav.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                    "-use_lmw_stmw",
                    "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/cvfs/cri_cvfs.o",
                source="libadxgca/crimw/dev/adx/src/cvfs/cri_cvfs.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                    "-use_lmw_stmw",
                    "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_crs.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_crs.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_errs.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_errs.c",
                extra_cflags=["-O4,p", "-sdata", "0", "-sdata2", "0", "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_amp.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_amp.c",
                extra_cflags=["-O4,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_bsps.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_bsps.c",
                extra_cflags=["-O4,p", "-sdata", "0", "-sdata2", "0", "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_baif.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_baif.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                    "-use_lmw_stmw",
                    "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_dcd3.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_dcd3.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_dcd.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_dcd.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-pooldata",
                    "off",
                    "-str",
                    "reuse,readonly",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/adxt/adx_dcd5.o",
                source="libadxgca/crimw/dev/adx/src/adxt/adx_dcd5.c",
                extra_cflags=["-O4,p", "-sdata", "0", "-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/axrna/rna_err.o",
                source="libadxgca/crimw/dev/adx/src/axrna/rna_err.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/axrna/rna_res.o",
                source="libadxgca/crimw/dev/adx/src/axrna/rna_res.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                    "-use_lmw_stmw",
                    "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/axrna/ax_rna.o",
                source="libadxgca/crimw/dev/adx/src/axrna/ax_rna.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/axrna/rna_crs.o",
                source="libadxgca/crimw/dev/adx/src/axrna/rna_crs.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/lsc/lsc_err.o",
                source="libadxgca/crimw/dev/adx/src/lsc/lsc_err.c",
                extra_cflags=["-O4,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/lsc/lsc_crs.o",
                source="libadxgca/crimw/dev/adx/src/lsc/lsc_crs.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/lsc/lsc_ini.o",
                source="libadxgca/crimw/dev/adx/src/lsc/lsc_ini.c",
                extra_cflags=["-sdata", "0", "-sdata2", "0",
                              "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/lsc/lsc_svr.o",
                source="libadxgca/crimw/dev/adx/src/lsc/lsc_svr.c",
                extra_cflags=[
                    "-sdata", "0", "-str", "reuse,readonly",
                    "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/lsc/lsc.o",
                source="libadxgca/crimw/dev/adx/src/lsc/lsc.c",
                extra_cflags=[
                    "-sdata", "0", "-str", "reuse,readonly",
                    "-use_lmw_stmw", "on", "-inline", "auto,deferred",
                ],
            ),
            Object(Matching,
                "libadxgca.a//crimw/dev/adx/src/mfci/mfci.o",
                source="libadxgca/crimw/dev/adx/src/mfci/mfci.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(Matching,
                "libadxgca.a//crimw/dev/adx/src/gcci/gcci.o",
                source="libadxgca/crimw/dev/adx/src/gcci/gcci.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/svm/svm.o",
                source="libadxgca/crimw/dev/adx/src/svm/svm.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                    "-use_lmw_stmw",
                    "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/sj/sj_err.o",
                source="libadxgca/crimw/dev/adx/src/sj/sj_err.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/sj/sj_crs.o",
                source="libadxgca/crimw/dev/adx/src/sj/sj_crs.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/sj/sj_utl.o",
                source="libadxgca/crimw/dev/adx/src/sj/sj_utl.c",
                extra_cflags=["-sdata", "0", "-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/sj/sj_mem.o",
                source="libadxgca/crimw/dev/adx/src/sj/sj_mem.c",
                extra_cflags=[
                    "-O4,p",
                    "-sdata",
                    "0",
                    "-sdata2",
                    "0",
                    "-str",
                    "reuse,readonly",
                ],
            ),
            Object(Matching,
                "libadxgca.a//crimw/dev/adx/src/sj/sj_rbf.o",
                source="libadxgca/crimw/dev/adx/src/sj/sj_rbf.c",
                extra_cflags=[
                    "-O4,p", "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libadxgca.a//crimw/dev/adx/src/sj/sj_uni.o",
                source="libadxgca/crimw/dev/adx/src/sj/sj_uni.c",
                extra_cflags=["-O2,p", "-sdata", "0"],
            ),
        ],
    },
    {
        "lib": "libmwsfdg",
        "mw_version": softdec_mw_version,
        "cflags": cflags_base,
        "progress_category": "sofdec",
        "objects": [
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfx_ARGB8888PLN.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfx_ARGB8888PLN.c",
                extra_cflags=["-use_lmw_stmw on", "-str", "readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfx_Y84C44.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfx_Y84C44.c",
                extra_cflags=["-use_lmw_stmw on", "-str", "readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdrsc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdrsc.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsbt.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsbt.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_inf.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_inf.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_set.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_set.c",
                extra_cflags=["-sdata2", "0", "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sud/sud_lib.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sud/sud_lib.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsee.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsee.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdrna.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdrna.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsst.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsst.c",
                extra_cflags=["-sdata", "0", "-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwstm.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwstm.c",
                extra_cflags=["-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsl.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsl.c",
                extra_cflags=["-sdata", "0", "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdset.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdset.c",
                extra_cflags=["-sdata", "0", "-str", "reuse,readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdlib.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdlib.c",
                extra_cflags=["-sdata", "0", "-sdata2", "0", "-str", "reuse,readonly", "-use_lmw_stmw", "on", "-inline", "auto,deferred"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdfrm.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdfrm.c",
                extra_cflags=[
                    "-sdata", "0", "-str", "reuse,readonly",
                    "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsvr.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsvr.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdsfx.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdsfx.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                    "-pragma", "\"opt_propagation off\"",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdply.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdply.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching("GQNE5D"),
                "libmwsfdg.a//crimw/dev/sofdec/src/mwply/mwsfdcre.o",
                source="libmwsfdg/crimw/dev/sofdec/src/mwply/mwsfdcre.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0",
                    "-str", "reuse,readonly", "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/cft/srcgc/cftcoladj.o",
                source="libmwsfdg/crimw/dev/sofdec/src/cft/srcgc/cftcoladj.c",
                extra_cflags=["-sdata 0", "-sdata2 0"],
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/cft/srcgc/cftfx.o",
                source="libmwsfdg/crimw/dev/sofdec/src/cft/srcgc/cftfx.c",
                extra_cflags=[
                    "-sdata", "0", "-sdata2", "0", "-inline", "auto,deferred",
                    "-use_lmw_stmw", "on",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/cft/srcgc/cftyp422_ppc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/cft/srcgc/cftyp422_ppc.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-inline noauto", "-use_lmw_stmw on",
                    '-pragma "force_active on"',
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_mc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_mc.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_vlc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_vlc.c",
                extra_cflags=["-sdata 0", "-inline noauto,deferred", "-use_lmw_stmw on", "-pragma \"force_active on\""],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_cmc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_cmc.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_lib.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_lib.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-use_lmw_stmw on",
                    "-inline auto,deferred", "-str reuse,readonly",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_err.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_err.c",
                extra_cflags=["-sdata 0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_get.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_get.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_frm.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_frm.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_dec.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_dec.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-use_lmw_stmw on",
                    "-str reuse,readonly", "-O3"
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_hdec.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_hdec.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-use_lmw_stmw on",
                    "-str reuse,readonly"
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_bdec.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_bdec.c",
                extra_cflags=["-sdata 0", "-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_cdec.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_cdec.c",
                extra_cflags=["-sdata 0", "-sdata2 0", "-use_lmw_stmw on"],
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_mcy.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_mcy.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_umc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_umc.c",
                extra_cflags=["-use_lmw_stmw", "on", "-sdata2 0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpvabdec.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpvabdec.c",
                extra_cflags=["-sdata 0", "-sdata2 0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/dct/dct_ver.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/dct/dct_ver.c",
                extra_cflags=["-sdata 0"],
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/dct/dct_ac.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/dct/dct_ac.c",
                extra_cflags=["-sdata 0", "-sdata2", "0", "-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/dct/dct_fsri.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/dct/dct_fsri.c",
                extra_cflags=["-sdata 0", "-sdata2", "0", "-use_lmw_stmw", "on", "-pragma", "\"opt_loop_invariants off\""],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/memcpy/mcp_not.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/memcpy/mcp_not.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_deli.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_deli.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_emp.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_emp.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mpv/mpv_m2v.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mpv/mpv_m2v.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mps/mps_del.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mps/mps_del.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mps/mps_dec.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mps/mps_dec.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mps/mps_get.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mps/mps_get.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/mps/mps_lib.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/mps/mps_lib.c",
                extra_cflags=["-sdata 0", "-sdata2 0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_sud.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_sud.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_alp.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_alp.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_lib.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_lib.c",
                extra_cflags=["-sdata 0", "-sdata2 0", "-str reuse,readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_zmv.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_zmv.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-str reuse,readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_cnv.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_cnv.c",
                extra_cflags=["-sdata 0", "-sdata2 0", "-str reuse,readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_cnv_to_ARGB8888PLN.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_cnv_to_ARGB8888PLN.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-str reuse,readonly",
                    "-use_lmw_stmw on"
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_cnv_to_Y84C44.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_cnv_to_Y84C44.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-str reuse,readonly",
                    "-use_lmw_stmw on"
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_YCC420PLN_to_Y84C44.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_YCC420PLN_to_Y84C44.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-str reuse,readonly",
                    "-use_lmw_stmw on"
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfx/sfx_YCC420PLN_to_ARGB8888PLN.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfx/sfx_YCC420PLN_to_ARGB8888PLN.c",
                extra_cflags=[
                    "-sdata 0", "-sdata2 0", "-str reuse,readonly",
                    "-use_lmw_stmw on"
                ],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_mem.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_mem.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_lib.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_lib.c",
                extra_cflags=["-sdata", "0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_con.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_con.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_aoap.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_aoap.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_hds.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_hds.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_pl2.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_pl2.c",
            ),
            Object(Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_set.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_set.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_see.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_see.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_vom.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_vom.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_adxt.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_adxt.c",
                extra_cflags=["-sdata 0", "-sdata2 0", "-use_lmw_stmw on", "-pooldata off"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_mps.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_mps.c",
                extra_cflags=["-use_lmw_stmw on", "-sdata 0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_mpvf.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_mpvf.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_mpv.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_mpv.c",
                extra_cflags=["-use_lmw_stmw on", "-sdata 0", "-sdata2 0", "-inline auto,deferred"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_buf.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_buf.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_ply.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_ply.c",
                extra_cflags=["-sdata", "0", "-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_pts.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_pts.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_tim.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_tim.c",
                extra_cflags=["-sdata", "0", "-sdata2", "0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_trn.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_trn.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_uo.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_uo.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_tst.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_tst.c",
                extra_cflags=["-sdata", "0", "-use_lmw_stmw", "on"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfd/sfd_tmr.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfd/sfd_tmr.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/sfh/sfh_main.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/sfh/sfh_main.c",
                extra_cflags=["-sdata 0", "-sdata2 0", "-use_lmw_stmw on", "-str readonly"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/memcpyd.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/memcpyd.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/muldiv.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/muldiv.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/muldivr.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/muldivr.c",
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/memsetd.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/memsetd.c",
                extra_cflags=["-O2,p"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/cmptime.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/cmptime.c",
                extra_cflags=["-O1"],
            ),
            Object(
                Matching("GQNE5D"),
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/uty_tmr.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/uty_tmr.c",
                extra_cflags=["-sdata", "0"],
            ),
            Object(
                Matching,
                "libmwsfdg.a//crimw/dev/sofdec/src/sfdcore/uty/uty_ppc.o",
                source="libmwsfdg/crimw/dev/sofdec/src/sfdcore/uty/uty_ppc.c",
            ),
        ],
    },
    {
        "lib": "mwMovie",
        "mw_version": game_mw_version,
        "cflags": cflags_base,
        "progress_category": "midway",
        "objects": [
            Object(
                Matching,
                "mwMovie_release.a/mk6/mwMovie/build/gc/mwMovie_Data/release/mwMovie.o",
                source="movie/mwMovie.cpp",
                extra_cflags=["-opt nopeephole", "-schedule off", "-str reuse,pool"],
            ),
            Object(
                Matching,
                "mwMovie_release.a/mk6/mwMovie/build/gc/mwMovie_Data/release/mwMovieGC.o",
                source="movie/mwMovieGC.cpp",
                extra_cflags=["-opt nopeephole", "-schedule off", "-str reuse,pool"],
            ),
        ],
    },
    {
        "lib": "libmwfile",
        "mw_version": game_mw_version,
        "cflags": cflags_base,
        "progress_category": "midway",
        "objects": [
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileServer.o",
                source="mw/mwFileServer.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline auto,deferred,level=2", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFile.o",
                source="mw/mwFile.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileCommand.o",
                source="mw/mwFileCommand.cpp",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFilePlugin.o",
                source="mw/mwFilePlugin.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileHandle.o",
                source="mw/mwFileHandle.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileXPHandle.o",
                source="mw/mwFileXPHandle.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileAsync.o",
                source="mw/mwFileAsync.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileMount.o",
                source="mw/mwFileMount.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline auto,deferred,level=2", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmwfile.a/mk6/mwFile/build/gcn/mwfile_gcn_Data/GAMECUBE_HW2_Rel/mwFileGCPlatform.o",
                source="mw/mwFileGCPlatform.cpp",
                extra_cflags=["-use_lmw_stmw on", "-O4,s", "-inline auto,deferred,level=2", "-str reuse,pool,readonly"],
            ),
        ],
    },
    {
        "lib": "libmsl",
        "mw_version": game_mw_version,
        "cflags": cflags_base,
        "progress_category": "midway",
        "objects": [
            Object(
                Matching("GQNE5D"),
                "libmsl.a/listpool.o",
                source="libmsl/listpool.c",
                extra_cflags=["-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmsl.a/mslstub.o",
                source="libmsl/mslstub.c",
            ),
            Object(
                Matching,
                "libmsl.a/mslsupport.o",
                source="libmsl/mslsupport.cpp",
            ),
            Object(
                Matching,
                "libmsl.a/mslmem.o",
                source="libmsl/mslmem.cpp",
            ),
            Object(
                Matching,
                "libmsl.a/mslcore.o",
                source="libmsl/mslcore.cpp",
                extra_cflags=[
                    "-use_lmw_stmw on", "-str", "reuse,pool,readonly"
                ],
            ),
            Object(
                Matching,
                "libmsl.a/mslqueue.o",
                source="libmsl/mslqueue.c",
            ),
            Object(
                Matching,
                "libmsl.a/mslBank.o",
                source="libmsl/mslBank.cpp",
                extra_cflags=[
                    "-use_lmw_stmw on", "-str", "reuse,pool,readonly"
                ],
            ),
            Object(
                Matching,
                "libmsl.a/mslBankLoadAsyncQueue.o",
                source="libmsl/mslBankLoadAsyncQueue.cpp",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching("GQNE5D"),
                "libmsl.a/mslSound.o",
                source="libmsl/mslSound.cpp",
                extra_cflags=(["-use_lmw_stmw on", "-str reuse,pool,readonly"] if config.version == "GQNE5D" else (["-use_lmw_stmw on"])),
            ),
            Object(
                Matching,
                "libmsl.a/mslWave.o",
                source="libmsl/mslWave.cpp",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmsl.a/mslgcn.o",
                source="libmsl/mslgcn.cpp",
                extra_cflags=["-use_lmw_stmw on",
                              "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmsl.a/mslSoundBuffer.o",
                source="libmsl/mslSoundBuffer.cpp",
                extra_cflags=["-use_lmw_stmw on", "-inline auto,deferred", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmsl.a/mslStreamFile.o",
                source="libmsl/mslStreamFile.cpp",
                extra_cflags=["-use_lmw_stmw on", "-str reuse,pool,readonly", "-inline auto,deferred"],
            ),
            Object(
                Matching,
                "libmsl.a/mslGCN_ARamBlock.o",
                source="libmsl/mslGCN_ARamBlock.cpp",
                extra_cflags=[
                    "-use_lmw_stmw on", "-inline", "deferred,level=4",
                    "-str", "reuse,pool,readonly"
                ],
            ),
            Object(
                Matching,
                "libmsl.a/mslStreamCache.o",
                source="libmsl/mslStreamCache.cpp",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmsl.a/CriticalSection.o",
                source="libmsl/CriticalSection.c",
                extra_cflags=["-use_lmw_stmw on", "-str", "reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "libmsl.a/RedBlackTree.o",
                source="libmsl/RedBlackTree.c",
                extra_cflags=["-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "libmsl.a/ExtHeapMgr.o",
                source="libmsl/ExtHeapMgr.c",
                extra_cflags=[
                    "-use_lmw_stmw on", "-opt", "nocse", "-inline", "all"
                ],
            ),
        ],
    },
    {
        "lib": "mwScreenEngine",
        "mw_version": game_mw_version,
        "cflags": cflags_base,
        "progress_category": "midway",
        "objects": [
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenEvent.o",
                source="mwScreenEngine/ScreenEvent.cpp",
                extra_cflags=["-O4,s"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenAnimKey.o",
                source="mwScreenEngine/ScreenAnimKey.cpp",
                extra_cflags=["-O4,s"],
            ),
            Object(
                Matching("GQNE5D"),
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenAnimControl.o",
                source="mwScreenEngine/ScreenAnimControl.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline on,noauto"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenAnimEffect.o",
                source="mwScreenEngine/ScreenAnimEffect.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline off"],
            ),
            Object(
                Matching("GQNE5D"),
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenAnimScene.o",
                source="mwScreenEngine/ScreenAnimScene.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline off"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenAnimAction.o",
                source="mwScreenEngine/ScreenAnimAction.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline off"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenMatrixStack.o",
                source="mwScreenEngine/ScreenMatrixStack.cpp",
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenClient.o",
                source="mwScreenEngine/ScreenClient.cpp",
                extra_cflags=["-inline auto,level=1"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenParams.o",
                source="mwScreenEngine/ScreenParams.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline noauto"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenResourceLibrary.o",
                source="mwScreenEngine/ScreenResourceLibrary.cpp",
                extra_cflags=["-inline auto,level=1"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenUtil.o",
                source="mwScreenEngine/ScreenUtil.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline auto,level=1"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/Screen.o",
                source="mwScreenEngine/Screen.cpp",
                extra_cflags=[
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-inline off",
                    "-sdata 0",
                    "-str pool,readonly",
                ],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenSet.o",
                source="mwScreenEngine/ScreenSet.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline off", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenMgr.o",
                source="mwScreenEngine/ScreenMgr.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-inline noauto"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenActionStack.o",
                source="mwScreenEngine/ScreenActionStack.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline noauto,level=1"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenNode.o",
                source="mwScreenEngine/ScreenNode.cpp",
                extra_cflags=["-sdata 0", "-sdata2 0", "-str reuse,pool,readonly", "-inline auto,level=1"],
            ),
            Object(
                Matching("GQNE5D"),
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenObject.o",
                source="mwScreenEngine/ScreenObject.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline noauto"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenAction.o",
                source="mwScreenEngine/ScreenAction.cpp",
                extra_cflags=[
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-sdata 0",
                    "-sdata2 0",
                    "-str reuse,pool,readonly",
                ],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenScreenAction.o",
                source="mwScreenEngine/ScreenScreenAction.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline auto,level=1"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenMiscAction.o",
                source="mwScreenEngine/ScreenMiscAction.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline off"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/GameVariables.o",
                source="mwScreenEngine/GameVariables.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline auto,level=1"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenControl.o",
                source="mwScreenEngine/ScreenControl.cpp",
                extra_cflags=["-O4,s", "-use_lmw_stmw on", "-inline off", "-str reuse,pool,readonly"],
            ),
            Object(
                Matching,
                "mwScreenEngineGCrelease.a/mk6/mwScreenEngine/mwScreenEngineGC_Data/release/ScreenInstancer.o",
                source="mwScreenEngine/ScreenInstancer.cpp",
                extra_cflags=[
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-inline off",
                    "-str reuse,pool,readonly",
                ],
            ),
        ],
    },
    {
        "lib": "libmkparticle",
        "mw_version": game_mw_version,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/pfx_memory.o",
                source="libmkparticle/pfx_memory.c",
                extra_cflags=["-schedule off", "-inline noauto", "-opt nopeephole", "-pragma \"optimize_for_size on\""],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/color.o",
                source="libmkparticle/color.c",
                extra_cflags=["-schedule off"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/supported.o",
                source="libmkparticle/supported.c",
                extra_cflags=["-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/pfxmath.o",
                source="libmkparticle/pfxmath.c",
                extra_cflags=["-O4,s", "-schedule off", "-fp_contract off"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/table.o",
                source="libmkparticle/table.c",
            ),
            Object(
                Matching("GQNE5D"),
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/vm_update.o",
                source="libmkparticle/vm_update.c",
                extra_cflags=["-O4,s", "-inline noauto", "-schedule off", "-fp_contract off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/shader.o",
                source="libmkparticle/shader.c",
                extra_cflags=["-schedule off"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/init.o",
                source="libmkparticle/init.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/texture_anim.o",
                source="libmkparticle/texture_anim.c",
                extra_cflags=["-O4,s", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/vm_kill.o",
                source="libmkparticle/vm_kill.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching("GQNE5D"),
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/vm_spawn.o",
                source="libmkparticle/vm_spawn.c",
                extra_cflags=[
                    "-O4,s", "-inline off", "-schedule off",
                    "-fp_contract off", "-opt nopeephole", "-str reuse,pool",
                ],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/compile.o",
                source="libmkparticle/compile.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole", "-str reuse,pool"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/emitter.o",
                source="libmkparticle/emitter.c",
                extra_cflags=[
                    "-O4,s", "-inline off", "-schedule off",
                    "-fp_contract off", "-opt nopeephole",
                ],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/geometry.o",
                source="libmkparticle/geometry.c",
                extra_cflags=["-O4,s", "-schedule off", "-fp_contract off", "-opt nopeephole"],
            ),
            Object(
                Matching("GQNE5D"),
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/random.o",
                source="libmkparticle/random.c",
                extra_cflags=["-O4,s", "-schedule off", "-fp_contract off", "-inline noauto", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/CompileFields.o",
                source="libmkparticle/CompileFields.c",
                extra_cflags=["-O4,s", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/vm_initialize.o",
                source="libmkparticle/vm_initialize.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/streams.o",
                source="libmkparticle/streams.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/behavior.o",
                source="libmkparticle/behavior.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/fields.o",
                source="libmkparticle/fields.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/globals.o",
                source="libmkparticle/globals.c",
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/texture_bridge.o",
                source="libmkparticle/texture_bridge.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/metrics.o",
                source="libmkparticle/metrics.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole", "-pooldata off", "-str reuse,pool"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/config.o",
                source="libmkparticle/config.c",
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/gc_state.o",
                source="libmkparticle/gc_state.c",
                extra_cflags=["-use_lmw_stmw on", "-inline off", "-schedule off"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/gc_render.o",
                source="libmkparticle/gc_render.c",
                extra_cflags=["-O4,s", "-inline on,noauto", "-schedule off", "-fp_contract off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/gc_2d.o",
                source="libmkparticle/gc_2d.c",
                extra_cflags=["-use_lmw_stmw on", "-schedule off", "-fp_contract off", "-pragma \"optimize_for_size on\"", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/gc_font.o",
                source="libmkparticle/gc_font.c",
                extra_cflags=["-O4,s", "-inline off", "-schedule off", "-opt nopeephole"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/pfx2d.o",
                source="libmkparticle/pfx2d.c",
                extra_cflags=["-O4,s", "-schedule off", "-opt nopeephole", "-inline noauto"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/pfxfont.o",
                source="libmkparticle/pfxfont.c",
                extra_cflags=["-O4,s", "-schedule off", "-opt nopeephole", "-str pool", "-inline noauto"],
            ),
            Object(
                Matching,
                "libmkparticle_release.a/mk6/particles/build/gc/mkparticle_gc_Data/release/particle.o",
                source="libmkparticle/particle.c",
                extra_cflags=["-O4,s", "-schedule off", "-inline off",
                              "-fp_contract off", "-opt nopeephole"],
            ),
        ],
    },
    DolphinLib(
        "ax",
        [
            Object(Matching, "ax.a/AX.o", source="dolphin/ax/AX.c"),
            Object(Matching, "ax.a/AXAlloc.o", source="dolphin/ax/AXAlloc.c"),
            Object(Matching, "ax.a/AXAux.o", source="dolphin/ax/AXAux.c"),
            Object(Matching, "ax.a/AXCL.o", source="dolphin/ax/AXCL.c"),
            Object(Matching, "ax.a/AXOut.o", source="dolphin/ax/AXOut.c"),
            Object(Matching, "ax.a/AXSPB.o", source="dolphin/ax/AXSPB.c"),
            Object(Matching, "ax.a/AXVPB.o", source="dolphin/ax/AXVPB.c"),
            Object(Matching, "ax.a/AXProf.o", source="dolphin/ax/AXProf.c"),
            Object(Matching, "ax.a/AXComp.o", source="dolphin/ax/AXComp.c"),
            Object(Matching, "ax.a/DSPCode.o", source="dolphin/ax/DSPCode.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "base.a/PPCArch.o", source="dolphin/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "os",
        [
            Object(Matching, "os.a/OS.o", source="dolphin/os/OS.c"),
            Object(Matching, "os.a/OSAlloc.o", source="dolphin/os/OSAlloc.c"),
            Object(Matching, "os.a/OSError.o", source="dolphin/os/OSError.c"),
            Object(Matching, "os.a/OSAlarm.o", source="dolphin/os/OSAlarm.c"),
            Object(
                Matching,
                "os.a/OSInterrupt.o",
                source="dolphin/os/OSInterrupt.c",
            ),
            Object(Matching, "os.a/OSContext.o", source="dolphin/os/OSContext.c"),
            Object(Matching, "os.a/OSExec.o", source="dolphin/os/OSExec.c"),
            Object(Matching, "os.a/OSFont.o", source="dolphin/os/OSFont.c"),
            Object(Matching, "os.a/OSRtc.o", source="dolphin/os/OSRtc.c"),
            Object(Matching, "os.a/OSThread.o", source="dolphin/os/OSThread.c"),
            Object(Matching, "os.a/OSArena.o", source="dolphin/os/OSArena.c"),
            Object(Matching, "os.a/OSCache.o", source="dolphin/os/OSCache.c", extra_cflags=["-inline noauto"]),
            Object(
                Matching,
                "os.a/OSAudioSystem.o",
                source="dolphin/os/OSAudioSystem.c",
            ),
            Object(
                Matching,
                "os.a/OSLink.o",
                source="dolphin/os/OSLink.c",
            ),
            Object(
                Matching,
                "os.a/OSSync.o",
                source="dolphin/os/OSSync.c",
                extra_cflags=["-opt nopeephole"],
            ),
            Object(Matching, "os.a/OSReboot.o", source="dolphin/os/OSReboot.c"),
            Object(
                Matching,
                "os.a/OSTime.o",
                source="dolphin/os/OSTime.c",
            ),
            Object(
                Matching,
                "os.a/OSMemory.o",
                source="dolphin/os/OSMemory.c",
                extra_cflags=["-inline noauto"],
            ),
            Object(Matching, "os.a/OSMessage.o", source="dolphin/os/OSMessage.c"),
            Object(Matching, "os.a/OSResetSW.o", source="dolphin/os/OSResetSW.c"),
            Object(Matching, "os.a/OSReset.o", source="dolphin/os/OSReset.c"),
            Object(Matching, "os.a/OSMutex.o", source="dolphin/os/OSMutex.c"),
            Object(Matching, "os.a/__start.o", source="dolphin/__start.c"),
            Object(
                Matching,
                "os.a/__ppc_eabi_init.o",
                source="dolphin/os/__ppc_eabi_init.cpp",
                extra_cflags=["-lang=c"],
            ),
        ],
    ),
    DolphinLib(
        "sp",
        [
            Object(Matching, "sp.a/sp.o", source="dolphin/sp.c"),
        ],
    ),
    DolphinLib(
        "odenotstub",
        [
            SdkObject(Matching, "dvd.a/dvdfs.o", "dolphin/dvd/dvdfs.c"),
            Object(
                Matching,
                "odenotstub.a/odenotstub.o",
                source="dolphin/odenotstub/odenotstub.c",
            ),
        ],
    ),
    DolphinLib(
        "amcstubs",
        [
            Object(
                Matching,
                "amcstubs.a/AmcExi2Stubs.o",
                source="dolphin/amcstubs/AmcExi2Stubs.c",
            ),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            SdkObject(Matching, "dvd.a/dvd.o", "dolphin/dvd/dvd.c"),
            SdkObject(Matching, "dvd.a/dvdlow.o", "dolphin/dvd/dvdlow.c"),
            SdkObject(Matching, "dvd.a/dvdfatal.o", "dolphin/dvd/dvdfatal.c"),
            SdkObject(Matching, "dvd.a/dvdidutils.o", "dolphin/dvd/dvdidutils.c"),
            SdkObject(Matching, "dvd.a/dvderror.o", "dolphin/dvd/dvderror.c"),
            SdkObject(Matching, "dvd.a/dvdqueue.o", "dolphin/dvd/dvdqueue.c"),
            SdkObject(Matching, "dvd.a/fstload.o", "dolphin/dvd/fstload.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dsp.a/dsp.o", source="dolphin/dsp/dsp.c"),
            Object(Matching, "dsp.a/dsp_task.o", source="dolphin/dsp/dsp_task.c"),
            Object(
                Matching,
                "dsp.a/dsp_debug.o",
                source="dolphin/dsp/dsp_debug.c",
            ),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "db.a/db.o", source="dolphin/db/db.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(
                Matching,
                "exi.a/EXIBios.o",
                source="dolphin/exi/EXIBios.c",
                extra_cflags=["-schedule off"],
            ),
            Object(
                Matching,
                "exi.a/EXIUart.o",
                source="dolphin/exi/EXIUart.c",
            ),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(Matching, "vi.a/vi.o", source="dolphin/vi/vi.c"),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(
                Matching,
                "pad.a/Pad.o",
                source="dolphin/pad/Pad.c",
            ),
            Object(
                Matching,
                "pad.a/Padclamp.o",
                source="dolphin/pad/Padclamp.c",
                extra_cflags=["-fp_contract off"],
            ),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "ar.a/ar.o", source="dolphin/ar/ar.c"),
            Object(Matching, "ar.a/arq.o", source="dolphin/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "ai",
        [
            Object(Matching, "ai.a/ai.o", source="dolphin/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(
                Matching,
                "si.a/SIBios.o",
                source="dolphin/si/SIBios.c",
            ),
            Object(
                Matching,
                "si.a/SISamplingRate.o",
                source="dolphin/si/SISamplingRate.c",
            ),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            SdkObject(Matching, "mtx.a/mtxvec.o", "dolphin/mtx/mtxvec.c"),
            SdkObject(Matching, "mtx.a/quat.o", "dolphin/mtx/quat.c"),
            SdkObject(Matching, "mtx.a/mtx44.o", "dolphin/mtx/mtx44.c"),
            SdkObject(Matching, "mtx.a/vec.o", "dolphin/mtx/vec.c"),
            SdkObject(Matching, "mtx.a/mtx.o", "dolphin/mtx/mtx.c"),
        ],
    ),
    DolphinLib(
        "mix",
        [
            Object(
                Matching,
                "mix.a/mix.o",
                source="dolphin/mix/mix.c",
            ),
        ],
    ),
    DolphinLib(
        "vm",
        [
            Object(Matching, "vm.a/VM.o", source="libmkparticle/VM.c"),
            Object(
                Matching,
                "vm.a/VMPageReplacement.o",
                source="libmkparticle/VMPageReplacement.c",
            ),
            Object(
                Matching,
                "vm.a/VMMapping.o",
                source="libmkparticle/VMMapping.c",
                extra_cflags=["-opt nostrength"],
            ),
        ],
        mw_version="GC/2.7",
    ),
    DolphinLib(
        "vmbase",
        [
            Object(
                Matching,
                "vmbase.a/VMBase.o",
                source="libmkparticle/VMBase.c",
            ),
        ],
        mw_version="GC/2.7",
    ),
    DolphinLib(
        "card",
        [
            SdkObject(Matching, "card.a/CARDBios.o", "dolphin/card/CARDBios.c"),
            SdkObject(Matching, "card.a/CARDUnlock.o", "dolphin/card/CARDUnlock.c"),
            SdkObject(Matching, "card.a/CARDBlock.o", "dolphin/card/CARDBlock.c"),
            SdkObject(Matching, "card.a/CARDRdwr.o", "dolphin/card/CARDRdwr.c"),
            SdkObject(Matching, "card.a/CARDDir.o", "dolphin/card/CARDDir.c"),
            SdkObject(Matching, "card.a/CARDCheck.o", "dolphin/card/CARDCheck.c"),
            SdkObject(Matching, "card.a/CARDFormat.o", "dolphin/card/CARDFormat.c"),
            SdkObject(Matching, "card.a/CARDMount.o", "dolphin/card/CARDMount.c"),
            SdkObject(Matching, "card.a/CARDRead.o", "dolphin/card/CARDRead.c"),
            SdkObject(Matching, "card.a/CARDWrite.o", "dolphin/card/CARDWrite.c"),
            SdkObject(Matching, "card.a/CARDCreate.o", "dolphin/card/CARDCreate.c"),
            SdkObject(Matching, "card.a/CARDOpen.o", "dolphin/card/CARDOpen.c"),
            SdkObject(Matching, "card.a/CARDDelete.o", "dolphin/card/CARDDelete.c"),
            SdkObject(Matching, "card.a/CARDStatEx.o", "dolphin/card/CARDStatEx.c"),
            SdkObject(Matching, "card.a/CARDStat.o", "dolphin/card/CARDStat.c"),
            SdkObject(Matching, "card.a/CARDNet.o", "dolphin/card/CARDNet.c"),
        ],
    ),
    {
        "lib": "gx",
        "mw_version": "GC/1.2.5n",
        "cflags": [*cflags_base, "-DDOLPHIN_SDK", "-i src/dolphin/gx"],
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "gx.a/GXInit.o", source="dolphin/gx/GXInit.c",
                   extra_cflags=['-pragma "peephole off"']),
            SdkObject(Matching, "gx.a/GXFifo.o", "dolphin/gx/GXFifo.c"),
            SdkObject(Matching, "gx.a/GXMisc.o", "dolphin/gx/GXMisc.c"),
            SdkObject(Matching, "gx.a/GXAttr.o", "dolphin/gx/GXAttr.c"),
            SdkObject(Matching, "gx.a/GXBump.o", "dolphin/gx/GXBump.c"),
            SdkObject(Matching, "gx.a/GXGeometry.o", "dolphin/gx/GXGeometry.c"),
            SdkObject(Matching, "gx.a/GXFrameBuf.o", "dolphin/gx/GXFrameBuf.c"),
            SdkObject(Matching, "gx.a/GXLight.o", "dolphin/gx/GXLight.c"),
            SdkObject(Matching, "gx.a/GXTev.o", "dolphin/gx/GXTev.c"),
            SdkObject(Matching, "gx.a/GXTransform.o", "dolphin/gx/GXTransform.c"),
            Object(Matching, "gx.a/GXTexture.o", source="dolphin/gx/GXTexture.c"),
            SdkObject(Matching, "gx.a/GXPerf.o", "dolphin/gx/GXPerf.c"),
            SdkObject(Matching, "gx.a/GXPixel.o", "dolphin/gx/GXPixel.c"),
            SdkObject(Matching, "gx.a/GXDisplayList.o", "dolphin/gx/GXDisplayList.c"),
        ],
    },
    RenderWareLib(
        "rwcore",
        [
            Object(Matching, "rwcore.a/bacolor.obj", source="bacolor.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/babinfrm.obj", source="babinfrm.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rwcore.a/babintex.obj", source="babintex.c"),
            Object(Matching, "rwcore.a/bacamera.obj", source="bacamera.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto", "-fp_contract", "on"]),
            Object(NonMatching, "rwcore.a/dl2drend.obj", source="dl2drend.c"),
            Object(NonMatching, "rwcore.a/dlsprite.obj", source="dlsprite.c"),
            Object(NonMatching, "rwcore.a/nodeDolphinSubmitNoLight.obj", source="nodeDolphinSubmitNoLight.c"),
            Object(Matching, "rwcore.a/dltoken.obj", source="dltoken.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rwcore.a/dlbrkpt.obj", source="dlbrkpt.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rwcore.a/dldevice.obj", source="dldevice.c"),
            Object(NonMatching, "rwcore.a/dlraster.obj", source="dlraster.c"),
            Object(NonMatching, "rwcore.a/dlconvrt.obj", source="dlconvrt.c"),
            Object(NonMatching, "rwcore.a/dlrendst.obj", source="dlrendst.c"),
            Object(NonMatching, "rwcore.a/dltextur.obj", source="dltextur.c"),
            Object(NonMatching, "rwcore.a/dltexdic.obj", source="dltexdic.c"),
            Object(NonMatching, "rwcore.a/baim3d.obj", source="baim3d.c"),
            Object(NonMatching, "rwcore.a/p2altmdl.obj", source="p2altmdl.c"),
            Object(Matching, "rwcore.a/p2renderstate.obj", source="p2renderstate.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/p2resort.obj", source="p2resort.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rwcore.a/im3dpipe.obj", source="im3dpipe.c"),
            Object(Matching, "rwcore.a/bapipe.obj", source="bapipe.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/batypehf.obj", source="batypehf.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/bafsys.obj", source="bafsys.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rwcore.a/bamatrix.obj", source="bamatrix.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto", "-fp_contract", "on"]),
            Object(Matching, "rwcore.a/basync.obj", source="basync.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rwcore.a/bavector.obj", source="bavector.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/baimras.obj", source="baimras.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/baimage.obj", source="baimage.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/palquant.obj", source="palquant.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto", "-fp_contract", "on"]),
            Object(Matching, "rwcore.a/baerr.obj", source="baerr.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/rwgrp.obj", source="rwgrp.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/resmem.obj", source="resmem.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/baresour.obj", source="baresour.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/baresamp.obj", source="baresamp.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto", "-fp_contract", "on"]),
            Object(Matching, "rwcore.a/baraster.obj", source="baraster.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rwcore.a/batextur.obj", source="batextur.c"),
            Object(Matching, "rwcore.a/osintf.obj", source="osintf.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/babbox.obj", source="babbox.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rwcore.a/badevice.obj", source="badevice.c"),
            Object(Matching, "rwcore.a/baframe.obj", source="baframe.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/batkbin.obj", source="batkbin.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/batkreg.obj", source="batkreg.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rwcore.a/rwstring.obj", source="rwstring.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rwcore.a/babinary.obj", source="babinary.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/bamemory.obj", source="bamemory.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(Matching, "rwcore.a/bastream.obj", source="bastream.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rwcore.a/p2dep.obj", source="p2dep.c"),
            Object(NonMatching, "rwcore.a/p2define.obj", source="p2define.c"),
            Object(Matching, "rwcore.a/p2heap.obj", source="p2heap.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rwcore.a/p2core.obj", source="p2core.c"),
        ],
    ),
    RenderWareLib(
        "rpmatfx",
        [
            Object(NonMatching, "rpmatfx.a/rpmatfx.obj", source="rpmatfx.c"),
            Object(NonMatching, "rpmatfx.a/effectPipesGcn.obj", source="effectPipesGcn.c"),
            Object(NonMatching, "rpmatfx.a/multiTex.obj", source="multiTex.c"),
            Object(NonMatching, "rpmatfx.a/multiTexEffect.obj", source="multiTexEffect.c"),
            Object(NonMatching, "rpmatfx.a/multiTexGcnData.obj", source="multiTexGcnData.c"),
            Object(NonMatching, "rpmatfx.a/multiTexGcnPipe.obj", source="multiTexGcnPipe.c"),
            Object(NonMatching, "rpmatfx.a/multiTexGcn.obj", source="multiTexGcn.c"),
            Object(NonMatching, "rpmatfx.a/nbtGen.obj", source="nbtGen.c"),
        ],
    ),
    RenderWareLib(
        "rpworld",
        [
            Object(Matching, "rpworld.a/babinwor.obj", source="babinwor.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rpworld.a/baclump.obj", source="baclump.c"),
            Object(NonMatching, "rpworld.a/bageomet.obj", source="bageomet.c"),
            Object(NonMatching, "rpworld.a/bamesh.obj", source="bamesh.c"),
            Object(NonMatching, "rpworld.a/bameshop.obj", source="bameshop.c"),
            Object(Matching, "rpworld.a/basector.obj", source="basector.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rpworld.a/bapipew.obj", source="bapipew.c"),
            Object(NonMatching, "rpworld.a/alphapass.obj", source="alphapass.c"),
            Object(NonMatching, "rpworld.a/baworld.obj", source="baworld.c"),
            Object(NonMatching, "rpworld.a/baworobj.obj", source="baworobj.c"),
            Object(NonMatching, "rpworld.a/wrldpipe.obj", source="wrldpipe.c"),
            Object(NonMatching, "rpworld.a/nodeGameCubeWorldSectorAllInOne.obj", source="nodeGameCubeWorldSectorAllInOne.c"),
            Object(NonMatching, "rpworld.a/nodeGameCubeAtomicAllInOne.obj", source="nodeGameCubeAtomicAllInOne.c"),
            Object(NonMatching, "rpworld.a/gcpipe.obj", source="gcpipe.c"),
            Object(Matching, "rpworld.a/setup.obj", source="setup.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rpworld.a/instanceworld.obj", source="instanceworld.c"),
            Object(NonMatching, "rpworld.a/gclights.obj", source="gclights.c"),
            Object(NonMatching, "rpworld.a/gcmorph.obj", source="gcmorph.c"),
            Object(NonMatching, "rpworld.a/ibuffer.obj", source="ibuffer.c"),
            Object(NonMatching, "rpworld.a/vtxfmt.obj", source="vtxfmt.c"),
            Object(Matching, "rpworld.a/geomcond.obj", source="geomcond.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rpworld.a/instancegeom.obj", source="instancegeom.c"),
            Object(NonMatching, "rpworld.a/geominst.obj", source="geominst.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rpworld.a/itools.obj", source="itools.c"),
            Object(NonMatching, "rpworld.a/vtools.obj", source="vtools.c"),
            Object(NonMatching, "rpworld.a/native.obj", source="native.c"),
            Object(Matching, "rpworld.a/vtxdesc.obj", source="vtxdesc.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(Matching, "rpworld.a/vbuffer.obj", source="vbuffer.c", extra_cflags=["-opt", "off", "-opt", "space"]),
            Object(NonMatching, "rpworld.a/bamatlst.obj", source="bamatlst.c"),
            Object(NonMatching, "rpworld.a/bamateri.obj", source="bamateri.c"),
            Object(Matching, "rpworld.a/balight.obj", source="balight.c", extra_cflags=["-opt", "off", "-opt", "space", "-fp_contract", "on"]),
        ],
    ),
    RenderWareLib(
        "rpskin",
        [
            Object(NonMatching, "rpskin.a/skingcng.obj", source="skingcng.c"),
            Object(NonMatching, "rpskin.a/instanceskin.obj", source="instanceskin.c"),
            Object(NonMatching, "rpskin.a/rpskin.obj", source="rpskin.c"),
            Object(Matching, "rpskin.a/bsplit.obj", source="bsplit.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
            Object(NonMatching, "rpskin.a/skinplatform.obj", source="skinplatform.c"),
            Object(NonMatching, "rpskin.a/skinstream.obj", source="skinstream.c"),
            Object(NonMatching, "rpskin.a/skinmatrixblend.obj", source="skinmatrixblend.c"),
            Object(NonMatching, "rpskin.a/skingcnasm.obj", source="skingcnasm.c"),
            Object(NonMatching, "rpskin.a/skingcn.obj", source="skingcn.c"),
        ],
    ),
    RenderWareLib(
        "rpspecular",
        [
            Object(NonMatching, "rpspecular.a/rpspecular.obj", source="rpspecular.c"),
        ],
    ),
    RenderWareLib(
        "rphanim",
        [
            Object(Matching, "rphanim.a/stdkey.obj", source="stdkey.c", extra_cflags=["-opt", "off", "-opt", "space", "-fp_contract", "on"]),
            Object(NonMatching, "rphanim.a/rphanim.obj", source="rphanim.c"),
        ],
    ),
    RenderWareLib(
        "rtanim",
        [
            Object(Matching, "rtanim.a/rtanim.obj", source="rtanim.c", extra_cflags=["-opt", "off", "-opt", "space"]),
        ],
    ),
    RenderWareLib(
        "rtquat",
        [
            Object(Matching, "rtquat.a/rtquat.obj", source="rtquat.c", extra_cflags=["-opt", "off", "-opt", "space", "-inline", "noauto"]),
        ],
    ),
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "Dolphin SDK"),
    ProgressCategory("midway", "Midway Libraries"),
    ProgressCategory("sofdec", "CRIWARE"),
    ProgressCategory("renderware", "RenderWare"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

cflags_ps2_game = [
    "-i build/GQNE5D/include",
    "-i extern/gameware/include",
    "-enum int",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-RTTI off",
    "-str reuse",
    "-DBUILD_VERSION=0",
    "-DGW_RW_VERSION=0x36003",
    "-DGW_PLATFORM_PS2",
    "-lang=c",
]
ps2_game_units = [
    ("fx.o", "game/fx.c", []),
    ("jdn.o", "game/jdn.c", []),
    ("ncs.o", "game/ncs.c", ["-str reuse,pool,readonly", "-inline noauto,deferred"]),
    ("acb.o", "game/acb.c", ["-str reuse,pool,readonly"]),
    ("fatality.o", "game/fatality.c", ["-str reuse,pool,readonly"]),
    ("mcardmsg.o", "game/mcardmsg.c", ["-str reuse,pool,readonly"]),
    ("pfxscript.o", "game/pfxscript.c", ["-inline noauto"]),
    ("konquest_missions.o", "game/konquest_missions.c", ["-str reuse,pool,readonly",
                                                         "-inline auto,deferred,bottomup"]),
    ("konquest_interior.o", "game/konquest_interior.c", ["-str reuse,pool,readonly",
                                                         "-inline auto,deferred,bottomup"]),
    ("konquest_items.o", "game/konquest_items.c", ["-str reuse,pool,readonly"]),
    ("bgnd_mab.o", "game/bgnd_mab.c", ["-str reuse,pool,readonly", "-inline auto,deferred"]),
    ("nis.o", "game/nis.c", ["-O3,p"]),
    ("konquest_time.o", "game/konquest_time.c", ["-str reuse,pool,readonly", "-inline auto,deferred,bottomup"]),
    ("konquest.o", "game/konquest.c", ["-str reuse,pool,readonly", "-inline auto,deferred,bottomup"]),
    ("konquest_npc.o", "game/konquest_npc.c", ["-str reuse,pool,readonly", "-inline auto,deferred,bottomup"]),
    ("konquest_nav.o", "game/konquest_nav.c", ["-str reuse,pool,readonly", "-inline auto,deferred,bottomup"]),
    ("konquest_save.o", "game/konquest_save.c", ["-str reuse,pool,readonly", "-inline auto,deferred,bottomup"]),
    ("krypt.o", "game/krypt.c", ["-str reuse,pool,readonly", "-inline auto,deferred"]),
    ("mk_mem.o", "runtime/mk_mem.c", []),
    ("minigames.o", "game/minigames.c", ["-str reuse,pool,readonly", "-inline noauto,deferred"]),
]
ps2_config = ps2_project.Ps2ProjectConfig(
    version=config.version,
    build_dir=args.build_dir,
    elf_sha1="7657eff03bbfd816c541693812ab6bea076f0cf9",
    compiler="mwcps2-3.0.1b87-031208",
    cflags=[
        "-nodefaults",
        "-nosyspath",
        "-O4,p",
        f"-i config/{config.version}/include",
        "-i include",
        "-DNDEBUG=1",
        "-DVERSION_SLUS_208_81",
    ],
    asflags=["-EL", "-march=r5900", "-mabi=eabi", "-G0", "-no-pad-sections"],
    objects=[
        ps2_project.Ps2Object(
            "mwMem.o",
            "mw/mwMem.c",
            extra_cflags=["-inline on", "-str reuse,pool,readonly", "-O3,p"],
            progress_category="game",
        ),
        *(
            ps2_project.Ps2Object(
                name,
                source,
                extra_cflags=[*cflags_ps2_game, *flags],
                progress_category="game",
            )
            for name, source, flags in ps2_game_units
        ),
    ],
    progress_categories=config.progress_categories,
    binutils_path=args.binutils,
    binutils_tag="v0.10",
    compilers_path=args.compilers,
    objdiff_path=args.objdiff,
    objdiff_tag=config.objdiff_tag,
    wrapper=getattr(args, "wrapper", None),
    wibo_tag=config.wibo_tag,
)

if config.version in PS2_VERSIONS:
    if args.mode == "configure":
        ps2_project.generate_build(ps2_config)
    elif args.mode == "progress":
        ps2_project.calculate_progress(ps2_config)
    else:
        sys.exit("Unknown mode: " + args.mode)
elif args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
