#!/usr/bin/env python3
"""Make a build folder copied from another checkout valid in this worktree.

Usage: python tools/adopt_build.py <checkout the build came from>
       python tools/adopt_build.py --deps-only
       python tools/adopt_build.py --pch

Used by setup_worktree.ps1, after build/, .ninja_log and .ninja_deps were
copied with their timestamps. Two things have to be fixed for ninja to rebuild
exactly what differs:

- Tracked files with the same content as in the other checkout get its
  timestamps. Files that differ look new.
- .ninja_deps stores the headers of each object by absolute path, because MWCC
  writes them that way. Those paths still name the other checkout, so a header
  edited here would not rebuild anything. They are changed to this worktree.

Run it once more with --pch after configure.py. Ninja knows the precompiled
header by absolute path too, so it would rebuild it and then every object that
uses it. --pch rebuilds only the header, and gives it its old timestamp when
none of the files it includes changed.
"""

import filecmp
import os
import struct
import subprocess
import sys

MAGIC = b"# ninjadeps\n"


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, check=True).stdout.decode("utf-8")


def copy_mtimes(other):
    same = changed = 0
    for name in git("ls-files", "-z").split("\0"):
        theirs = os.path.join(other, name)
        if not name or not os.path.isfile(name) or not os.path.isfile(theirs):
            continue
        if filecmp.cmp(name, theirs, shallow=False):
            st = os.stat(theirs)
            os.utime(name, ns=(st.st_atime_ns, st.st_mtime_ns))
            same += 1
        else:
            os.utime(name)
            changed += 1
    print(f"{same} files unchanged, {changed} differ from {other}")


def read_deps(data):
    """Returns (version, paths by id, last record per output id)."""
    if not data.startswith(MAGIC):
        sys.exit(".ninja_deps: unknown format")
    version, = struct.unpack_from("<i", data, len(MAGIC))
    if version != 4:
        sys.exit(f".ninja_deps: version {version} is not supported")
    pos, paths, records = len(MAGIC) + 4, [], {}
    while pos + 4 <= len(data):
        size, = struct.unpack_from("<I", data, pos)
        body = data[pos + 4:pos + 4 + (size & 0x7FFFFFFF)]
        if len(body) < (size & 0x7FFFFFFF):
            break  # cut off while ninja was writing; ninja drops it too
        pos += 4 + len(body)
        if size & 0x80000000:
            ids = struct.unpack(f"<{len(body) // 4}I", body)
            records[ids[0]] = ids[1:3], ids[3:]
        else:
            check, = struct.unpack("<I", body[-4:])
            if check != ~len(paths) & 0xFFFFFFFF:
                print(f".ninja_deps: bad record after {len(records)} objects; the rest will rebuild")
                break  # ninja does the same
            paths.append(body[:-4].rstrip(b"\0").decode("utf-8"))
    return version, paths, records


def move_deps():
    # Every checkout of this repository, nested ones first.
    lines = git("worktree", "list", "--porcelain").splitlines()
    roots = sorted((l[9:] + "/" for l in lines if l.startswith("worktree ")), key=len, reverse=True)
    here = git("rev-parse", "--show-toplevel").strip() + "/"

    def move(path):
        for root in roots:
            if path.lower().startswith(root.lower()):
                return here + path[len(root):]
        return path

    with open(".ninja_deps", "rb") as f:
        version, paths, records = read_deps(f.read())
    out, ids, moved = bytearray(MAGIC + struct.pack("<i", version)), {}, 0

    def path_id(old):
        nonlocal moved
        path = move(paths[old])
        if path not in ids:
            moved += path != paths[old]
            raw = path.encode("utf-8")
            raw += b"\0" * (-len(raw) % 4)
            out.extend(struct.pack("<I", len(raw) + 4) + raw + struct.pack("<I", ~len(ids) & 0xFFFFFFFF))
            ids[path] = len(ids)
        return ids[path]

    for output, (mtime, inputs) in records.items():
        row = [path_id(output), *mtime, *(path_id(i) for i in inputs)]
        out.extend(struct.pack(f"<I{len(row)}I", 0x80000000 | len(row) * 4, *row))
    with open(".ninja_deps.new", "wb") as f:
        f.write(out)
    os.replace(".ninja_deps.new", ".ninja_deps")
    print(f"{len(records)} objects in .ninja_deps, {moved} paths moved to {here}")


def rebuild_pch():
    with open(".ninja_deps", "rb") as f:
        _, paths, records = read_deps(f.read())
    for output, (_, inputs) in records.items():
        pch = paths[output]
        if not pch.endswith(".mch") or not os.path.exists(pch):
            continue
        st = os.stat(pch)
        changed = [paths[i] for i in inputs if not os.path.exists(paths[i])
                   or os.stat(paths[i]).st_mtime_ns > st.st_mtime_ns]
        subprocess.run(["ninja", os.path.abspath(pch).replace("\\", "/")],
                       stdout=subprocess.DEVNULL, check=True)
        if changed:
            print(f"{os.path.basename(pch)}: {changed[0]} changed, its users will rebuild")
        else:
            os.utime(pch, ns=(st.st_atime_ns, st.st_mtime_ns))
            print(f"{os.path.basename(pch)}: rebuilt, nothing it includes changed")


if len(sys.argv) != 2:
    sys.exit(__doc__)
os.chdir(git("rev-parse", "--show-toplevel").strip())
if sys.argv[1] == "--pch":
    rebuild_pch()
else:
    if sys.argv[1] != "--deps-only":
        copy_mtimes(sys.argv[1])
    move_deps()
