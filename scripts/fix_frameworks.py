#!/usr/bin/env python3
"""Complete the app bundle's dylib/framework deployment.

macdeployqt silently skips Homebrew's symlinked framework dirs (qtdeclarative,
qtmultimedia, ...). This script walks every Mach-O in the bundle, copies any
missing non-system dependency into Contents/Frameworks (preserving framework
structure), rewrites install names to @executable_path/../Frameworks, and
recurses. Idempotent.
"""
import os
import re
import shutil
import subprocess
import sys


def _brew_prefix(formula=None):
    try:
        cmd = ["brew", "--prefix"] + ([formula] if formula else [])
        return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout.strip()
    except Exception:
        return "/opt/homebrew"


APP = sys.argv[1] if len(sys.argv) > 1 else "build/xInstaEasyExport.app"
CONTENTS = os.path.join(APP, "Contents")
FW = os.path.join(CONTENTS, "Frameworks")
QT_LIB = os.path.realpath(os.path.join(_brew_prefix("qt"), "lib"))
BREW_LIB = os.path.join(_brew_prefix(), "lib")
PREFIX = "@executable_path/../Frameworks/"
MACHO_MAGICS = {b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xbe\xba\xfe\xca"}
unresolved = []


def otool_deps(path):
    out = subprocess.run(["otool", "-L", path], capture_output=True, text=True).stdout
    deps = []
    for line in out.splitlines()[1:]:
        m = re.match(r"\s*(\S+)\s+\(", line)
        if m:
            deps.append(m.group(1))
    return deps


def is_system(d):
    return d.startswith("/usr/lib/") or d.startswith("/System/")


def macho_files():
    for root, _, files in os.walk(CONTENTS):
        for f in files:
            p = os.path.join(root, f)
            if os.path.islink(p):
                continue
            try:
                with open(p, "rb") as fh:
                    if fh.read(4) in MACHO_MAGICS:
                        yield p
            except OSError:
                continue


def find_source(rel, name):
    for base in (QT_LIB, BREW_LIB):
        for cand in (os.path.join(base, rel), os.path.join(base, name)):
            if os.path.exists(cand):
                return os.path.realpath(cand)
    return None


def find_in_fw(name):
    """Exact match, else version-tolerant match (libicuuc.79.dylib -> libicuuc.79.1.dylib)."""
    cand = os.path.join(FW, name)
    if os.path.exists(cand):
        return cand
    parts = name.split(".")
    for k in range(len(parts) - 1, 0, -1):
        stem = ".".join(parts[:k])
        for f in sorted(os.listdir(FW)):
            if f.startswith(stem + ".") and f.endswith(".dylib"):
                return os.path.join(FW, f)
    return None


def resolve(dep, referencing):
    if dep.startswith(PREFIX):
        rel = dep[len(PREFIX):]
        cand = find_in_fw(rel)
        if cand:
            return cand
        return find_source(rel, os.path.basename(rel))
    if dep.startswith("@rpath/"):
        rel = dep[len("@rpath/"):]
        return find_source(rel, os.path.basename(rel))
    if dep.startswith("@loader_path/"):
        cand = os.path.normpath(os.path.join(os.path.dirname(referencing), dep[len("@loader_path/"):]))
        if os.path.exists(cand):
            return cand
        found = find_in_fw(os.path.basename(cand))
        if found:
            return found
        return find_source(os.path.basename(cand), os.path.basename(cand))
    if os.path.exists(dep):
        return os.path.realpath(dep)
    return None


def dest_for(src):
    m = re.search(r"/([^/]+\.framework)/Versions/A/([^/]+)$", src)
    if m:
        rel = f"{m.group(1)}/Versions/A/{m.group(2)}"
    else:
        rel = os.path.basename(src)
    return os.path.join(FW, rel), PREFIX + rel


def change(binary, old, new):
    os.chmod(binary, 0o755)   # dylibbundler/homebrew copies may be read-only
    r = subprocess.run(["install_name_tool", "-change", old, new, binary],
                       check=False, capture_output=True, text=True)
    if r.returncode != 0:
        print(f"install_name_tool failed: {binary}: {r.stderr.strip()}", file=sys.stderr)


def ensure(src):
    dest, ref = dest_for(src)
    if os.path.exists(dest):
        return ref
    if ".framework" in src:
        fw_src = src.split(".framework")[0] + ".framework"
        fw_dst = dest.split(".framework")[0] + ".framework"
        if not os.path.exists(fw_dst):
            shutil.copytree(fw_src, fw_dst, symlinks=True)
        if not os.path.exists(dest):
            # macdeployqt may have left a partial framework dir (Resources only)
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            shutil.copy2(src, dest)
    else:
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        shutil.copy2(src, dest)
    os.chmod(dest, 0o755)
    subprocess.run(["install_name_tool", "-id", ref, dest], check=False, capture_output=True)
    for d in otool_deps(dest):
        if is_system(d):
            continue
        s = resolve(d, dest)
        if s is None:
            unresolved.append((d, dest))
            continue
        newref = ensure(s)
        if newref != d:
            change(dest, d, newref)
    return ref


def repair_frameworks():
    """macdeployqt may leave skeleton frameworks (binary or Resources only).
    Re-copy any structurally incomplete framework from its real source."""
    for name in sorted(os.listdir(FW)):
        if not name.endswith(".framework"):
            continue
        fw = os.path.join(FW, name)
        a = os.path.join(fw, "Versions", "A")
        if (os.path.exists(os.path.join(a, "Resources", "Info.plist"))
                and os.path.islink(os.path.join(fw, "Versions", "Current"))):
            continue
        binary = name[: -len(".framework")]
        src = find_source(f"{name}/Versions/A/{binary}", name)
        if src is None:
            print(f"WARNING: cannot repair {name}", file=sys.stderr)
            continue
        fw_src = src.split(".framework")[0] + ".framework"
        shutil.rmtree(fw)
        shutil.copytree(fw_src, fw, symlinks=True)


def main():
    os.makedirs(FW, exist_ok=True)
    repair_frameworks()
    # pre-pass: fix LC_ID_DYLIB of everything already inside Frameworks
    for p in macho_files():
        if not p.startswith(FW + os.sep):
            continue
        rel = os.path.relpath(p, FW)
        ref = PREFIX + rel
        cur = subprocess.run(["otool", "-D", p], capture_output=True, text=True).stdout
        lines = cur.strip().splitlines()
        old_id = lines[1].strip() if len(lines) > 1 else ""
        if old_id and old_id != ref:
            os.chmod(p, 0o755)
            subprocess.run(["install_name_tool", "-id", ref, p], check=False, capture_output=True)
    files = list(macho_files())
    # fixed-point passes: a library copied late in one pass may resolve
    # references that were unresolvable earlier in the same pass
    for _ in range(6):
        unresolved.clear()
        changed = False
        for p in macho_files():
            for d in otool_deps(p):
                if is_system(d):
                    continue
                s = resolve(d, p)
                if s is None:
                    unresolved.append((d, p))
                    continue
                ref = ensure(s)
                if ref != d:
                    change(p, d, ref)
                    changed = True
        if not unresolved and not changed:
            break
    # final verification pass
    bad = []
    for p in macho_files():
        for d in otool_deps(p):
            if is_system(d):
                continue
            if d.startswith(PREFIX):
                if not os.path.exists(os.path.join(FW, d[len(PREFIX):])):
                    bad.append((d, p))
            elif d.startswith("@rpath/") or d.startswith("/opt/homebrew"):
                bad.append((d, p))
    if unresolved or bad:
        print("UNRESOLVED DEPENDENCIES:", file=sys.stderr)
        for d, p in unresolved + bad:
            print(f"  {d}  <-  {p}", file=sys.stderr)
        sys.exit(1)
    print(f"bundle complete: {len(files)} Mach-O files verified, all dependencies internal")


if __name__ == "__main__":
    main()