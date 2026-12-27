#!/usr/bin/env python3
"""Collect the built game libraries and the mod files into dist/package/ and zip them.

dhewm3 looks for the library next to its executable, not in the mod folder:

    aimassist.dll / aimassist.so
    aimassist/          mod files

usage: package.py VERSION LIBRARY [LIBRARY...]
"""
import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MOD = "aimassist"
IN_PK4 = {"aimassist_info.txt"}


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    version, libraries = sys.argv[1], [Path(p) for p in sys.argv[2:]]

    dist = ROOT / "dist"
    package = dist / "package"
    out = package / MOD
    if package.exists():
        shutil.rmtree(package)
    out.mkdir(parents=True)

    for lib in libraries:
        if lib.stem != MOD or lib.suffix not in (".dll", ".so"):
            sys.exit(f"unexpected library name: {lib}")
        shutil.copy2(lib, package / lib.name)

    # dhewm3 only lists folders that contain a .pk4 in its Mods menu
    with zipfile.ZipFile(out / f"{MOD}.pk4", "w", zipfile.ZIP_DEFLATED) as pk4:
        for name in sorted(IN_PK4):
            pk4.write(ROOT / "mod" / name, name)

    for f in sorted((ROOT / "mod").iterdir()):
        if f.name not in IN_PK4:
            shutil.copy2(f, out / f.name)
    shutil.copy2(ROOT / "COPYING.txt", out / "COPYING.txt")

    target = dist / f"dhewm3-aim-assist-{version}.zip"
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as z:
        for f in sorted(package.rglob("*")):
            if f.is_file():
                z.write(f, f.relative_to(package).as_posix())
    print(target)


main()
