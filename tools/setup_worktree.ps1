# Prepares a git worktree of this repo for building.
#
# Run it from inside the worktree:
#   powershell -ExecutionPolicy Bypass -File tools\setup_worktree.ps1
#
# It links the disc from the main checkout (a junction for sys, a hard link for
# the ISO), copies the main checkout's build folder so nothing is rebuilt from
# scratch, marks the copied outputs as up to date, and runs ninja once.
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
if (-not (Test-Path "build\RSPE01_01")) {
    robocopy "$main\build" "build" /E /NFL /NDL /NJH /NJS /NP | Out-Null
    foreach ($f in ".ninja_log", ".ninja_deps") {
        if (Test-Path "$main\$f") { Copy-Item "$main\$f" $f }
    }
}

python configure.py | Out-Null

# The checkout is newer than the copied outputs; mark the outputs as current.
$now = Get-Date
Get-ChildItem build -Recurse -Force | ForEach-Object { $_.LastWriteTime = $now }
ninja -t restat | Out-Null

ninja
if ($LASTEXITCODE -ne 0) { throw "ninja failed" }
& build\tools\dtk.exe shasum -c config/RSPE01_01/build.sha1
