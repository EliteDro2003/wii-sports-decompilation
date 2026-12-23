#!/bin/bash
# integrate.sh <branch>...: merge finished agent branches into the merge branch, then one build for all.
# Run it as:  bash tools/workflow/integrate.sh t2/foo t2/bar 2>&1 | tee .sync/integrate.out
# land.sh reads that output. Nothing here touches master.
set -o pipefail
. "$(dirname "${BASH_SOURCE[0]}")/env.sh" || exit 1
MERGE_BRANCH="${WF_MERGE_BRANCH:-t2/integrate}"   # the branch of the merge worktree
MERGE_TREE="${WF_MERGE_TREE:-$WF_SYNC/integrate}" # the merge worktree
BASELINE="$WF_SYNC/baseline.json"                 # report of the last landed build
SYMBOLS="config/$WF_VERSION/symbols.txt"

cd "$MERGE_TREE" || exit 1
[ "$(git branch --show-current)" = "$MERGE_BRANCH" ] || { echo "merge tree is not on $MERGE_BRANCH"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "merge tree not clean"; exit 1; }
for b in "$@"; do
  msg="Merge the ${b#t2/} agent work"
  git merge -q --no-ff --no-edit -m "$msg" "$b" || {
    U=$(git diff --name-only --diff-filter=U)
    if echo "$U" | grep -qx "$SYMBOLS"; then python "$WF_TOOLS/merge_symbols.py" && git add "$SYMBOLS"; fi
    if echo "$U" | grep -qx configure.py; then python "$WF_TOOLS/merge_configure.py" && git add configure.py; fi
    if [ -z "$(git diff --name-only --diff-filter=U)" ]; then git commit -qm "$msg"
    else echo "CONFLICT in $b:"; git diff --name-only --diff-filter=U; exit 1; fi
  }
done
J=$(powershell -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$WF_TOOLS/room.ps1")" | tr -d "\r") || { echo "PC too busy, merged but not built"; exit 1; }
COMMIT=$(git rev-parse HEAD)
echo "building commit $COMMIT"   # land.sh lands only this commit
echo "using $J jobs"
python "$WF_TOOLS/slot.py" ninja -j "$J" > "$WF_SYNC/integrate.log" 2>&1; N=$?
echo "ninja exit $N"
if [ $N != 0 ]; then
  grep -A12 "### mwcceppc\|ninja: error" "$WF_SYNC/integrate.log" | cut -c1-160 | head -50
  echo "BUILD FAILED, nothing checked"; exit 1
fi
build/tools/dtk.exe shasum -c "config/$WF_VERSION/build.sha1"; HASH=$?
# The report gate: no function may be lost or worse than in the last landed build.
python tools/compare_reports.py "$BASELINE" "build/$WF_VERSION/report.json" --all > "$WF_SYNC/compare.log"
GATE=$?; echo "gate exit $GATE"
grep -v GAINED "$WF_SYNC/compare.log" | tail -15
grep -c GAINED "$WF_SYNC/compare.log"
# Commit messages must not carry tool attribution. Any line printed here needs a look.
git log master..HEAD --format=%B | grep -n "${WF_FORBIDDEN:-Co-Authored\|Claude\|Anthropic}"
[ $HASH = 0 ] && [ $GATE = 0 ]   # the exit code: 0 only when the hash and the report gate passed
