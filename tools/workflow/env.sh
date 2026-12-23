# env.sh: source this before any build command, in every worktree.
#   . tools/workflow/env.sh
# It finds the main checkout, puts python and ninja on PATH and turns the compile cache on.
#
# Machine-specific values. Set them in the shell, or in .sync/local.sh (git-ignored), which is read first.
#   WF_PYTHON_DIR  folder with python.exe, if python is not on PATH already
#   WF_NINJA_DIR   folder with ninja.exe, if ninja is not on PATH already
#   WF_SYNC        folder for worktrees, locks, logs and the cache (default: <main checkout>/.sync)
#   WF_VERSION     game version to build (default: RSPE01_01)

# The main checkout owns the shared .git folder, also when this runs inside a worktree.
WF_HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
WF_ROOT=$(git -C "$WF_HERE" rev-parse --path-format=absolute --git-common-dir) || return 1
WF_ROOT=$(dirname "$WF_ROOT")
export WF_ROOT
export WF_SYNC="${WF_SYNC:-$WF_ROOT/.sync}"
[ -f "$WF_SYNC/local.sh" ] && . "$WF_SYNC/local.sh"
export WF_VERSION="${WF_VERSION:-RSPE01_01}"
# The scripts next to this file.
export WF_TOOLS="$WF_HERE"

for d in "$WF_PYTHON_DIR" "$WF_NINJA_DIR"; do
  [ -n "$d" ] || continue
  d=$(cygpath -u "$d" 2>/dev/null || echo "$d")   # PATH needs the /c/... form
  case ":$PATH:" in *":$d:"*) ;; *) PATH="$d:$PATH" ;; esac
done
export PATH

# Compile cache: configure.py uses MWCC_WRAPPER when it is set. OCACHE_OFF=1 turns the cache off.
if [ -x "$WF_SYNC/ocache.exe" ]; then
  export MWCC_WRAPPER="$(cygpath -m "$WF_SYNC/ocache.exe" 2>/dev/null || echo "$WF_SYNC/ocache.exe")"
fi
