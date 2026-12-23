#!/bin/bash
# build.sh: compile ocache.cs to .sync/ocache.exe with the C# compiler that comes with Windows.
# Do not run it while a build uses the cache: Windows locks a running .exe.
. "$(dirname "${BASH_SOURCE[0]}")/../env.sh" || exit 1
CSC="${WF_CSC:-/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe}"
OUT="${1:-$WF_SYNC/ocache.exe}"
mkdir -p "$(dirname "$OUT")"
MSYS_NO_PATHCONV=1 "$CSC" /nologo /optimize+ "/out:$(cygpath -w "$OUT")" "$(cygpath -w "$WF_TOOLS/ocache/ocache.cs")" && echo "built $OUT"
