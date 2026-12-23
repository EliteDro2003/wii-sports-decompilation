#!/bin/bash
# mkwt.sh <name>: make the worktree .sync/<name> on branch t2/<name>, seeded from the build of the
# main checkout by tools/setup_worktree.ps1. Use seed.sh when the merge worktree has a newer build.
set -e
[ -n "$1" ] || { echo "usage: mkwt.sh <name>"; exit 1; }
. "$(dirname "${BASH_SOURCE[0]}")/env.sh"
git -C "$WF_ROOT" worktree add -q -b "t2/$1" "$WF_SYNC/$1" "${WF_MAIN_BRANCH:-master}"
cd "$WF_SYNC/$1"
powershell -NoProfile -ExecutionPolicy Bypass -File tools/setup_worktree.ps1 2>&1 | tail -2
git status --short | head
