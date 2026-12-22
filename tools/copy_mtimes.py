#!/usr/bin/env python3
"""Give the files of a worktree the timestamps of the same files in another checkout.

Usage: python tools/copy_mtimes.py <other checkout>

Only tracked files whose content is identical in both places are changed. With
the other checkout's build folder and ninja state copied over (timestamps
kept), ninja then rebuilds exactly what differs. Used by setup_worktree.ps1.
"""

import filecmp
import os
import subprocess
import sys

other = sys.argv[1]
names = subprocess.run(["git", "ls-files", "-z"], capture_output=True, check=True).stdout
same = changed = 0
for name in names.decode("utf-8").split("\0"):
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
