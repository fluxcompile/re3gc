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
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GLEE08",  # 0
]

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
config.dtk_tag = "v1.9.0"
config.objdiff_tag = "v3.8.3"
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

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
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
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# CodeWarrior runtime and MSL C flags (libs/PowerPC_EABI_Support, from zeldaret/tww)
_msl_inc = "libs/PowerPC_EABI_Support"
cflags_runtime = [
    *[f for f in cflags_base if not f.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION"))],
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-common off",
    "-inline deferred,auto",
    "-char signed",
    f"-i {_msl_inc}/include",
    "-i libs/dolphin/include",
    f"-i {_msl_inc}/MSL/MSL_C/MSL_Common/Include",
    f"-i {_msl_inc}/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    f"-i {_msl_inc}/MSL/MSL_C/PPC_EABI/Include",
    f"-i {_msl_inc}/MSL/MSL_C++/MSL_Common/Include",
    f"-i {_msl_inc}/Runtime/Inc",
    "-DVERSION=0",
]

# MetroTRK flags (libs/TRK_MINNOW_DOLPHIN, from ACreTeam/ac-decomp; built with GC/1.3 like AC)
cflags_trk = [
    *[f for f in cflags_base if not f.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION", "-inline"))],
    "-sdata 0",
    "-sdata2 0",
    "-inline auto,deferred",
    "-rostr",
    "-char signed",
    "-use_lmw_stmw on",
    "-i libs/TRK_MINNOW_DOLPHIN/include",
    "-i libs/dolphin/include",
    "-i libs/dolphin/include/libc",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

# Game code (leon.rel / claire.rel): built without optimization.
# Pinned by matching Sce_aot_init and Event_init: GC/1.3.2 with -O0,p
# (other versions and -O0,s use _savegpr for 3 saved registers).
cflags_game = [
    *[f for f in cflags_rel if f not in ("-O4,p", "-inline auto")],
    "-O0,p",
    "-inline auto",
]

# MusyX library flags
cflags_musyx = [
    *cflags_base,
    "-Cpp_exceptions on",  # main.dol has extab/extabindex for every MusyX file
    "-str reuse,pool,readonly",
    "-fp_contract off",
    "-i libs/musyx/include",
    "-i libs/musyx/include/compat",
    "-i libs/musyx/include/compat/libc",
    "-DMUSY_TARGET=1",
    "-DMUSY_VERSION_MAJOR=1",
    "-DMUSY_VERSION_MINOR=5",
    "-DMUSY_VERSION_PATCH=4",
    # No extab for the functions RE3's link strips (see musyx/unlinked_begin.h)
    "-DMUSY_LINKED_ONLY",
]

# Most of MusyX matches 1.5.3 code paths: hw_dspctrl, synthmacros and synthvoice only match
# as 1.5.3, while stream.c only matches as 1.5.4.
cflags_musyx_153 = [
    f if f != "-DMUSY_VERSION_PATCH=4" else "-DMUSY_VERSION_PATCH=3" for f in cflags_musyx
]

config.linker_version = "GC/1.3.2"

# HAL sysdolphin (HSD) flags: libs/sysdolphin, from the Melee decomp's baselib (see libs/sysdolphin/README.md).
# Melee builds it with GC/1.2.5n; this copy is a later revision built with GC/1.3.2.
cflags_hsd = [
    *[f for f in cflags_base if not f.startswith(("-i ", "-DVERSION_", "-DBUILD_VERSION"))],
    "-cwd source",
    "-DMUST_MATCH",
    "-i libs/sysdolphin/src",
    "-i libs/sysdolphin/include",
    "-i libs/sysdolphin/include/MSL",
    "-i libs/sysdolphin/src/sysdolphin",
]


# HVQM4 movie decoder (Hudson): GC/1.2.5; the audio half inlines explicitly only and keeps its data out of .sdata.
cflags_hvqm4 = [*[f for f in cflags_hsd if not f.startswith("-inline")], "-inline on"]


# Dolphin SDK flags: the 12/17/2001 SDK's release build (libs/dolphin, from doldecomp/dolsdk2001-dec)
cflags_sdk = [
    "-nodefaults",
    "-proc gekko",
    "-fp hard",
    "-Cpp_exceptions off",
    "-enum int",
    "-O4,p",
    "-inline auto",
    "-char unsigned",
    '-pragma "cats off"',
    "-maxerrors 1",
    "-nosyspath",
    "-I-",
    "-i libs/dolphin/include",
    "-i libs/dolphin/include/libc",
    "-ir libs/dolphin/src",
    "-DRELEASE",
]


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_sdk,
        "src_dir": "libs/dolphin/src",
        "strip_prefix": "dolphin/",
        "progress_category": "sdk",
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


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
# Library definitions. The game code gets its own units below.
config.libs = [
    {
        # HAL sysdolphin base library (libs/sysdolphin, from doldecomp/melee; see its README).
        "lib": "sysdolphin",
        "src_dir": "libs/sysdolphin/src",
        "mw_version": "GC/1.3.2",
        "cflags": cflags_hsd,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "sysdolphin/baselib/id.c"),
            Object(
                Matching,
                "sysdolphin/baselib/hvqm4adec.c",
                mw_version="GC/1.2.5",
                cflags=[*cflags_hvqm4, "-sdata 0", "-sdata2 0"],
            ),
            Object(
                Matching,
                "sysdolphin/baselib/hvqm4dec.c",
                mw_version="GC/1.2.5",
                cflags=[*cflags_hvqm4, "-inline auto"],
            ),
            Object(Matching, "sysdolphin/baselib/debugperf.c"),
            Object(Matching, "sysdolphin/baselib/debugdisp.c"),
            Object(Matching, "sysdolphin/baselib/debugdraw.c"),
            Object(Matching, "sysdolphin/baselib/bytecode.c"),
            Object(Matching, "sysdolphin/baselib/leak.c"),
            Object(Matching, "sysdolphin/baselib/debug.c"),
            Object(Matching, "sysdolphin/baselib/displayfunc.c"),
            Object(Matching, "sysdolphin/baselib/cobj.c"),
            Object(Matching, "sysdolphin/baselib/jobj.c"),
            Object(Matching, "sysdolphin/baselib/class.c"),
            Object(Matching, "sysdolphin/baselib/lobj.c"),
            Object(Matching, "sysdolphin/baselib/state.c"),
            Object(Matching, "sysdolphin/baselib/tev.c"),
            Object(Matching, "sysdolphin/baselib/aobj.c"),
            Object(Matching, "sysdolphin/baselib/object.c"),
            Object(Matching, "sysdolphin/baselib/perf.c"),
            Object(Matching, "sysdolphin/baselib/wobj.c"),
            Object(Matching, "sysdolphin/baselib/objalloc.c"),
            Object(Matching, "sysdolphin/baselib/util.c"),
            Object(Matching, "sysdolphin/baselib/rumble.c"),
            Object(Matching, "sysdolphin/baselib/spline.c"),
            Object(Matching, "sysdolphin/baselib/mtx.c"),
            Object(Matching, "sysdolphin/baselib/pobj.c"),
            Object(Matching, "sysdolphin/baselib/random.c"),
            Object(Matching, "sysdolphin/baselib/list.c"),
            Object(Matching, "sysdolphin/baselib/memory.c"),
            Object(Matching, "sysdolphin/baselib/shadow.c"),
            Object(Matching, "sysdolphin/baselib/fobj.c"),
            Object(Matching, "sysdolphin/baselib/initialize.c"),
            Object(Matching, "sysdolphin/baselib/video.c"),
            Object(Matching, "sysdolphin/baselib/controller.c"),
            Object(Matching, "sysdolphin/baselib/robj.c"),
        ],
    },
    {
        # MusyX sound library: CC0 source from AxioDL/musyx (libs/musyx/LICENSE).
        # Built with GC/1.2.5n, MusyX 1.5.4.
        "lib": "musyx",
        "src_dir": "libs/musyx/src",
        "strip_prefix": "musyx/",
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_musyx,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "musyx/runtime/seq.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/synth.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/seq_api.c"),
            Object(Matching, "musyx/runtime/snd_synthapi.c"),
            Object(Matching, "musyx/runtime/stream.c"),
            Object(Matching, "musyx/runtime/synthdata.c"),
            Object(Matching, "musyx/runtime/synthmacros.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/synthvoice.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/synth_ac.c"),
            Object(Matching, "musyx/runtime/synth_dbtab.c"),
            Object(Matching, "musyx/runtime/synth_adsr.c"),
            Object(Matching, "musyx/runtime/synth_vsamples.c"),
            Object(Matching, "musyx/runtime/s_data.c"),
            Object(Matching, "musyx/runtime/hw_dspctrl.c", cflags=cflags_musyx_153),
            Object(Matching, "musyx/runtime/hw_volconv.c"),
            Object(Matching, "musyx/runtime/snd3d.c"),
            Object(Matching, "musyx/runtime/snd_init.c"),
            Object(Matching, "musyx/runtime/snd_math.c"),
            Object(Matching, "musyx/runtime/snd_midictrl.c"),
            Object(Matching, "musyx/runtime/snd_service.c"),
            Object(Matching, "musyx/runtime/hardware.c"),
            Object(Matching, "musyx/runtime/hw_aramdma.c"),
            Object(Matching, "musyx/runtime/hw_dolphin.c"),
            Object(Matching, "musyx/runtime/hw_memory.c"),
            Object(Matching, "musyx/runtime/dsp_import.c"),
        ],
    },
    # Dolphin SDK 12/17/2001, split from main.dol. Sources: libs/dolphin.
    DolphinLib(
        "amcstubs",
        [
            Object(Matching, "dolphin/amcstubs/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "OdemuExi2",
        [
            Object(Matching, "dolphin/OdemuExi2/DebuggerDriver.c", extra_cflags=["-inline deferred"]),
        ],
    ),
    DolphinLib(
        "odenotstub",
        [
            Object(Matching, "dolphin/odenotstub/odenotstub.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "dolphin/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "os",
        [
            Object(Matching, "dolphin/os/OS.c"),
            Object(Matching, "dolphin/os/OSAlarm.c"),
            Object(Matching, "dolphin/os/OSAlloc.c"),
            Object(Matching, "dolphin/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/os/OSCache.c"),
            Object(Matching, "dolphin/os/OSContext.c"),
            Object(Matching, "dolphin/os/OSError.c"),
            Object(Matching, "dolphin/os/OSFont.c"),
            Object(Matching, "dolphin/os/OSInterrupt.c"),
            Object(Matching, "dolphin/os/OSLink.c"),
            Object(Matching, "dolphin/os/OSMemory.c"),
            Object(Matching, "dolphin/os/OSMutex.c"),
            Object(Matching, "dolphin/os/OSReset.c"),
            Object(Matching, "dolphin/os/OSResetSW.c"),
            Object(Matching, "dolphin/os/OSThread.c"),
            Object(Matching, "dolphin/os/OSTime.c"),
            Object(Matching, "dolphin/os/OSArena.c"),
            Object(Matching, "dolphin/os/OSReboot.c"),
            Object(Matching, "dolphin/os/OSRtc.c"),
            Object(Matching, "dolphin/os/OSSync.c"),
            Object(Matching, "dolphin/os/__start.c"),
            Object(Matching, "dolphin/os/__ppc_eabi_init.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(Matching, "dolphin/exi/EXIBios.c"),
            Object(Matching, "dolphin/exi/EXIUart.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(Matching, "dolphin/si/SIBios.c"),
            Object(Matching, "dolphin/si/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(Matching, "dolphin/vi/vi.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "dolphin/db/db.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "dolphin/mtx/mtx.c", extra_cflags=["-char signed"], mw_version="GC/1.2.5"),  # needs 1.2.5: epilogue order in PSMTXRotAxisRad/C_MTXLookAt
            Object(Matching, "dolphin/mtx/mtxvec.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/mtx/mtx44.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/mtx/vec.c", extra_cflags=["-char signed"]),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            Object(Matching, "dolphin/dvd/dvdlow.c"),
            Object(Matching, "dolphin/dvd/dvdfs.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/dvd/dvd.c"),
            Object(Matching, "dolphin/dvd/dvdqueue.c"),
            Object(Matching, "dolphin/dvd/dvderror.c"),
            Object(Matching, "dolphin/dvd/fstload.c", extra_cflags=["-char signed"]),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "dolphin/pad/Pad.c"),
        ],
    ),
    DolphinLib(
        "ai",
        [
            Object(Matching, "dolphin/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "dolphin/ar/ar.c"),
            Object(Matching, "dolphin/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dolphin/dsp/dsp.c"),
            Object(Matching, "dolphin/dsp/dsp_debug.c"),
            Object(Matching, "dolphin/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "card",
        [
            Object(Matching, "dolphin/card/CARDBios.c"),
            Object(Matching, "dolphin/card/CARDUnlock.c"),
            Object(Matching, "dolphin/card/CARDRdwr.c"),
            Object(Matching, "dolphin/card/CARDBlock.c"),
            Object(Matching, "dolphin/card/CARDDir.c"),
            Object(Matching, "dolphin/card/CARDCheck.c"),
            Object(Matching, "dolphin/card/CARDMount.c"),
            Object(Matching, "dolphin/card/CARDFormat.c"),
            Object(Matching, "dolphin/card/CARDOpen.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/card/CARDCreate.c"),
            Object(Matching, "dolphin/card/CARDRead.c"),
            Object(Matching, "dolphin/card/CARDWrite.c"),
            Object(Matching, "dolphin/card/CARDDelete.c"),
            Object(Matching, "dolphin/card/CARDStat.c"),
            Object(Matching, "dolphin/card/CARDRename.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/card/CARDNet.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "dolphin/gx/GXInit.c"),
            Object(Matching, "dolphin/gx/GXFifo.c"),
            Object(Matching, "dolphin/gx/GXAttr.c"),
            Object(Matching, "dolphin/gx/GXMisc.c"),
            Object(Matching, "dolphin/gx/GXGeometry.c"),
            Object(Matching, "dolphin/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/gx/GXLight.c"),
            Object(Matching, "dolphin/gx/GXTexture.c"),
            Object(Matching, "dolphin/gx/GXBump.c"),
            Object(Matching, "dolphin/gx/GXTev.c"),
            Object(Matching, "dolphin/gx/GXPixel.c"),
            Object(Matching, "dolphin/gx/GXStubs.c"),
            Object(Matching, "dolphin/gx/GXTransform.c"),
            Object(Matching, "dolphin/gx/GXPerf.c"),
        ],
    ),
    {
        # CodeWarrior runtime and MSL C: CC0 source from zeldaret/tww (libs/PowerPC_EABI_Support/LICENSE),
        # built with GC/1.3.
        "lib": "Runtime.PPCEABI.H",
        "src_dir": "libs",
        "mw_version": "GC/1.3",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__mem.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__va_arg.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/global_destructor_chain.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/runtime.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__init_cpp_exceptions.cpp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/Gecko_ExceptionPPC.cp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/GCN_mem_alloc.c", extra_cflags=["-str nopool"]),
        ],
    },
    {
        "lib": "MSL_C.PPCEABI.bare.H",
        "src_dir": "libs",
        "mw_version": "GC/1.3",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/abort_exit.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/alloc.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/errno.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ctype.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/direct_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/file_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/FILE_POS.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mbstring.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/misc_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/printf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/rand.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/float.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/scanf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/string.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtoul.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/uart_console_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/math_ppc.c"),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "src_dir": "libs",
        "mw_version": "GC/1.3",
        "cflags": cflags_trk,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "TRK_MINNOW_DOLPHIN/mainloop.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/nubevent.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/nubinit.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/msg.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/msgbuf.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/serpoll.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/usr_put.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/dispatch.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/msghndlr.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/support.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mutex_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/notify.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/flush_cache.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mem_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/targimpl.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/targsupp.s"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/__exception.s"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/dolphin_trk.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mpc_7xx_603e.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/main_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/dolphin_trk_glue.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/targcont.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/target_options.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/mslsupp.c"),
        ],
    },
]

# Game units: every game/ unit in splits.txt (found by tools/game_islands.py / game_splits.py).
# The game code is in main.dol. GC/1.3.2r with small data (cflags_game_dol) is confirmed by
# m_start.c.
_game_units = sorted(u for u in (
    l.rstrip()[:-1] for l in (Path("config") / config.version / "splits.txt").read_text().splitlines()
    if l and not l[0].isspace() and l.rstrip().endswith(":")) if u.startswith("game/"))
# Game units decompiled to a full match (linked). The rest are built and diffed if a source exists.
GAME_MATCHING = {
    "game/gx_model.c",
    "game/mc_card.c",
    "game/mc_main.c",
    "game/om.c",
    "game/oba.c",
    "game/sca.c",
    "game/spl.c",
    "game/spl_sce.c",
    "game/spl_auto.c",
    "game/main.c",
    "game/md_sub.c",
    "game/mem_card.c",
    "game/om_tile.c",
    "game/monitor.c",
    "game/musicbox.c",
    "game/pad.c",
    "game/light.c",
    "game/psp.c",
    "game/stage1.c",
    "game/stage2.c",
    "game/stage3.c",
    "game/stage4.c",
    "game/stage5.c",
    "game/stage6.c",
    "game/stage7.c",
    "game/st_file.c",
    "game/st_box.c",
    "game/status.c",
    "game/st_map.c",
    "game/sub.c",
    "game/sub_limb.c",
    "game/opening.c",
    "game/ending.c",
    "game/epilog.c",
    "game/gearbox.c",
    "game/staff_r.c",
    "game/jill_sel.c",
    "game/r214_ol.c",
    "game/radar.c",
    "game/title.c",
    "game/warning.c",
    "game/tera_view.c",
    "game/tera_mem.c",
    "game/tera_list.c",
    "game/tera_eff.c",
    "game/SND.c",
    "game/m_main.c",
    "game/m_start.c",
    "game/sys_init.c",
    "game/sys_frame.c",
    "game/sys_main.c",
    "game/sys_heap.c",
    "game/sys_line.c",
    "game/sys_pad.c",
    "game/sys_mem.c",
    "game/sys_aram.c",
    "game/sys_dvd.c",
    "game/sys_dvderr.c",
    "game/my_main.c",
    "game/em_sub.c",
    "game/moji_sub.c",
    "game/snd_emu.c",
    "game/snd_sub.c",
    "game/hvqm_bufa.c",
    "game/hvqm_bufv.c",
    "game/hvqm_reader.c",
    "game/HVQM4PlayerEx.c",
    "game/movie_sub_HVQM.c",
    "game/movie.c",
    "game/hvqm_alloc.c",
    "game/bgm_tbl.c",
    "game/sub_bgm.c",
    "game/stream2.c",
    "game/shi_han.c",
    "game/joint.c",
    "game/trans.c",
    "game/lzsh5.c",
    "game/shiba01.c",
    "game/em26.c",
    "game/em_set.c",
    "game/em2d.c",
    "game/em2c.c",
    "game/em40.c",
    "game/em_sce.c",
    "game/misc_bgm.c",
    "game/result.c",
    "game/xa.c",
    "game/em21.c",
    "game/em22.c",
    "game/em23.c",
    "game/em25.c",
    "game/em30.c",
    "game/em33.c",
    "game/em32.c",
    "game/em34.c",
    "game/em36.c",
    "game/em37.c",
    "game/em38.c",
    "game/diedemo.c",
    "game/mojidisp.c",
    "game/config.c",
    "game/em39.c",
    "game/em3e.c",
    "game/em27.c",
    "game/tmd.c",
    "game/st_item.c",
    "game/door.c",
    "game/sce_at.c",
    "game/rain.c",
    "game/select.c",
    "game/sce0.c",
    "game/sce1.c",
    "game/sce2.c",
    "game/diespr.c",
    "game/sys_print.c",
    "game/em10.c",
    "game/em16.c",
    "game/em20.c",
    "game/player.c",
    "game/pl_wep.c",
    "game/shi_tsk.c",
    "game/d_put.c",
    "game/libgte.c",
    "game/root_ck.c",
    "game/pc_sys.c",
    "game/room.c",
    "game/pc_event.c",
    "game/esp.c",
    "game/esp_r.c",
    "game/game.c",
}
# The game code is in the DOL and uses small data.
cflags_game_dol = [f for f in cflags_game if f not in ("-sdata 0", "-sdata2 0")]
# Some game files are optimized: per-unit flags.
cflags_game_opt = [f if f != "-O0,p" else "-O4,p" for f in cflags_game_dol]
# The -O4 units are listed by hand in config/<ver>/game_o4.txt.
_o4_path = Path("config") / config.version / "game_o4.txt"
GAME_CFLAGS = {
    u: cflags_game_opt for u in (_o4_path.read_text().split() if _o4_path.exists() else [])
    if not u.startswith("#")
}
config.libs.append({
    "lib": "game",
    "mw_version": "GC/1.3.2r",
    "cflags": cflags_game_dol,
    "progress_category": "game",
    "objects": [Object(u in GAME_MATCHING, u, **({"cflags": GAME_CFLAGS[u]} if u in GAME_CFLAGS else {}))
                for u in _game_units],
})

# Objects with no unit in splits.txt yet (their range was not ported) cannot be linked.
_splits_path = Path("config") / config.version / "splits.txt"
_split_units = {l.rstrip()[:-1] for l in _splits_path.read_text().splitlines()
                if l and not l[0].isspace() and l.rstrip().endswith(":") and l.rstrip() != "Sections:"}
for _lib in config.libs:
    for _obj in _lib["objects"]:
        if _obj.name not in _split_units:
            _obj.completed = False
config.reconfig_deps += [_splits_path]

config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
]
config.progress_each_module = args.verbose
config.progress_report_args = []

if args.mode == "configure":
    generate_build(config)
elif args.mode == "progress":
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
