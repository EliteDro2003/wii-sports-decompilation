# Prepares a git worktree of this repo for building.
#
# Run it from inside the worktree:
#   powershell -ExecutionPolicy Bypass -File tools\setup_worktree.ps1
#
# It links the disc from the main checkout (a junction for sys, a hard link for
# the ISO), copies the main checkout's build folder and ninja state with their
# timestamps, makes them valid here (tools/adopt_build.py), and
# runs ninja once. Only files that differ from the main checkout are rebuilt.
# Do not touch the copied outputs: ninja then drops its stored header
# dependencies and recompiles everything.
# The compilers are copied, not linked: a linked folder makes the worktree's
# build re-extract them into the main checkout.

$ErrorActionPreference = "Stop"

# Tool folders for both dev machines; the first one that exists wins.
$Python = @(
    "C:\Users\<user>\AppData\Local\Programs\Python\Python312",
    "C:\Users\<user>\AppData\Local\Programs\Python\Python312"
) | Where-Object { Test-Path "$_\python.exe" } | Select-Object -First 1
$Ninja = @(
    "C:\Users\<user>\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe",
    "C:\Tools"
) | Where-Object { Test-Path "$_\ninja.exe" } | Select-Object -First 1
if (-not $Python -or -not $Ninja) { throw "Python or ninja not found; add this machine's paths." }
$env:PATH = "$Python;$Ninja;$env:PATH"

$here = (Get-Location).Path
$common = (git rev-parse --path-format=absolute --git-common-dir).Trim()
$main = Split-Path $common -Parent
if ($main -eq $here) { throw "Run this inside a worktree, not the main checkout." }

# Disc
$disc = "orig\RSPE01_01"
New-Item -ItemType Directory -Force $disc | Out-Null
if (-not (Test-Path "$disc\sys")) {
    New-Item -ItemType Junction -Path "$disc\sys" -Target "$main\$disc\sys" | Out-Null
}
Get-ChildItem "$main\$disc" -Filter *.iso | ForEach-Object {
    if (-not (Test-Path "$disc\$($_.Name)")) {
        New-Item -ItemType HardLink -Path "$disc\$($_.Name)" -Target $_.FullName | Out-Null
    }
}

# Build folder and ninja state
$copied = -not (Test-Path "build\RSPE01_01")
if ($copied) {
    robocopy "$main\build" "build" /E /COPY:DAT /DCOPY:DAT /MT:8 /NFL /NDL /NJH /NJS /NP | Out-Null
    foreach ($f in ".ninja_log", ".ninja_deps") {
        if (Test-Path "$main\$f") { Copy-Item "$main\$f" $f }
    }
    python tools\adopt_build.py $main
    if ($LASTEXITCODE -ne 0) { throw "adopt_build.py failed" }
}

python configure.py | Out-Null
if ($copied) { python tools\adopt_build.py --pch }

ninja
if ($LASTEXITCODE -ne 0) { throw "ninja failed" }
& build\tools\dtk.exe shasum -c config/RSPE01_01/build.sha1
