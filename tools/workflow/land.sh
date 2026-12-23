#!/bin/bash
# land.sh <saved output of integrate.sh>: fast-forward master, only if the build, the hash and
# the report gate passed and nothing is stale. Prints NOT LANDED and exits 1 otherwise.
# ACCEPT="<function> ...": allow exactly these reviewed functions to be worse. A lost one never passes.
[ -f "$1" ] || { echo "usage: land.sh <integrate.sh output file>"; exit 1; }
OUT=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
. "$(dirname "${BASH_SOURCE[0]}")/env.sh" || exit 1
MERGE_BRANCH="${WF_MERGE_BRANCH:-t2/integrate}"
MERGE_TREE="${WF_MERGE_TREE:-$WF_SYNC/integrate}"
MAIN_BRANCH="${WF_MAIN_BRANCH:-master}"

cd "$MERGE_TREE" || exit 1
tail -7 "$OUT"
[ "$(git branch --show-current)" = "$MERGE_BRANCH" ] || { echo "merge tree is not on $MERGE_BRANCH"; echo NOT LANDED; exit 1; }
[ "$(git -C "$WF_ROOT" branch --show-current)" = "$MAIN_BRANCH" ] || { echo "main checkout is not on $MAIN_BRANCH"; echo NOT LANDED; exit 1; }
grep -q "^building commit $(git rev-parse HEAD)" "$OUT" || { echo "the output is for another commit than $(git rev-parse --short HEAD)"; echo NOT LANDED; exit 1; }
# Nothing may be left to compile: the output must describe this exact tree.
ninja build.ninja >/dev/null; D=$(ninja -n | grep -c MWCC); echo "still due $D"
G=1; grep -q 'gate exit 0' "$OUT" && G=0
if [ $G = 1 ] && [ -n "$ACCEPT" ] && grep -q "functions: 0 lost, $(echo $ACCEPT | wc -w) worse,.*; 0 linked units no longer" "$OUT"; then
  G=0
  for f in $ACCEPT; do grep '^WORSE' "$OUT" | grep -q " $f " && echo "accepted: $f" || G=1; done
fi
if grep -q 'main.dol:.*OK' "$OUT" && [ $G = 0 ] && grep -q 'ninja exit 0' "$OUT" && [ "$D" = 0 ] && [ -z "$(git status --porcelain)" ]; then
  git -C "$WF_ROOT" merge -q --ff-only "$MERGE_BRANCH" && cp "build/$WF_VERSION/report.json" "$WF_SYNC/baseline.json" && git -C "$WF_ROOT" log -1 --oneline
else
  echo NOT LANDED; exit 1
fi
