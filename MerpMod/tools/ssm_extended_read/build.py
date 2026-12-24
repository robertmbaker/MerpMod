"""Build a patch image that contains only the SSM extended read feature.

    python3 build.py --toolchain DIR --target A2TB000N --out DIR [--off]

DIR is the GNUSH v13.01 root, the folder that holds bin/sh-elf-gcc. Writes
<target>.elf and <target>.mot. --off builds the same thing with the feature
switched off, for comparison.

Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later
"""
import argparse
import pathlib
import subprocess

HERE = pathlib.Path(__file__).resolve().parent
PROJECT = HERE.parent.parent
SOURCES = ["Metadata.c", "Identifier.c", "SsmExtendedRead.c"]
# The same code generation options as MerpMod/Makefile.
CFLAGS = ["-Wall", "-c", "-x", "c", "-m2e", "-mrenesas", "-mieee", "-g", "-g2"]


def build(toolchain, target, out, enabled=True, defines=(), source_dir=None):
    toolchain, out = pathlib.Path(toolchain), pathlib.Path(out)
    out.mkdir(parents=True, exist_ok=True)
    source_dir = pathlib.Path(source_dir or PROJECT / "ecuhacks")
    objects = []
    for name in SOURCES:
        obj = out / (name[:-2] + ".o")
        src = source_dir / name
        if not src.exists():
            src = PROJECT / "ecuhacks" / name
        subprocess.run(
            [toolchain / "bin/sh-elf-gcc", *CFLAGS,
             "-I", HERE / "standalone", "-I", PROJECT / "include",
             "-I", PROJECT / "Targets" / target,
             "-D", f"_TARGET_HEADER_={target}.h",
             "-D", f"SSM_EXTENDED_READ={int(enabled)}",
             *defines, "-o", obj, src],
            check=True)
        objects.append(obj)
    # No libraries on purpose: a call into libgcc would land outside the patch.
    for suffix, extra in ((".elf", []), (".mot", ["--oformat", "srec"])):
        subprocess.run(
            [toolchain / "bin/sh-elf-ld", *objects, "-renesas", "-e", "_ResetHandler",
             "-T", PROJECT / "include/LinkerScript.txt",
             "-T", HERE / "standalone/standalone.txt",
             *extra, "-o", out / (target + suffix)],
            check=True)
    return out / (target + ".mot")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--toolchain", required=True)
    ap.add_argument("--target", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--off", action="store_true")
    a = ap.parse_args()
    print(build(a.toolchain, a.target, a.out, not a.off))
