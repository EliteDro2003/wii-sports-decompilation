#!/bin/bash
# seed.sh <name>: make the worktree .sync/<name> on branch t2/<name> and give it the build of the
# merge worktree. It keeps output timestamps and backdates the sources, so ninja has nothing to compile.
# SEEDONLY=1: stop before the first ninja run.
[ -n "$1" ] || { echo "usage: seed.sh <name>"; exit 1; }
. "$(dirname "${BASH_SOURCE[0]}")/env.sh" || exit 1
FROM="${WF_MERGE_TREE:-$WF_SYNC/integrate}"   # the worktree whose build is copied
BASE="${WF_MAIN_BRANCH:-master}"              # new branches start here
JOBS="${WF_SEED_JOBS:-3}"
W="$WF_SYNC/$1"
# The copy below deletes what is not in the source build, so never aim it at the source itself.
[ "$W" != "$FROM" ] || { echo "$1 is the worktree to copy from, not seeding"; exit 1; }
[ -d "$FROM/build/$WF_VERSION" ] || { echo "no build in $FROM, use mkwt.sh"; exit 1; }

[ -e "$W/.git" ] || git -C "$WF_ROOT" worktree add -q -b "t2/$1" "$W" "$BASE" || exit 1
cd "$W" || exit 1
[ "$(git branch --show-current)" = "t2/$1" ] || { echo "$1 is not on t2/$1, not seeding"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "$1 has changes, not seeding"; exit 1; }
mkdir -p "orig/$WF_VERSION"
[ -e "orig/$WF_VERSION/sys" ] || powershell -NoProfile -Command "New-Item -ItemType Junction -Path '$(cygpath -w "$W")\\orig\\$WF_VERSION\\sys' -Target '$(cygpath -w "$WF_ROOT")\\orig\\$WF_VERSION\\sys'" >/dev/null
MSYS_NO_PATHCONV=1 robocopy "$(cygpath -w "$FROM")\\build" "$(cygpath -w "$W")\\build" /MIR /COPY:DAT /DCOPY:DAT /MT:8 /NFL /NDL /NJH /NJS /NP >/dev/null
cp -p "$FROM/.ninja_log" "$FROM/.ninja_deps" .
python tools/adopt_build.py "$(cygpath -m "$FROM")"
python configure.py >/dev/null || exit 1
python tools/adopt_build.py --pch
echo "$1 to do: $(ninja -n | grep -c '^\[') steps"
[ -n "$SEEDONLY" ] && exit 0
nice -n 19 ninja -j "$JOBS" > "$WF_SYNC/mk_$1.log" 2>&1; echo "$1 ninja exit $?"
build/tools/dtk.exe shasum -c "config/$WF_VERSION/build.sha1"; git status --short | head -5
