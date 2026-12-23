# Daily sync

Adopts new work from upstream ([doldecomp/ogws](https://github.com/doldecomp/ogws)) and chosen forks into this fork, and reports progress for each of them as a percentage.
It runs once a day, when the owner checks in. It never pushes.

## Sources

[tools/sync_sources.txt](../tools/sync_sources.txt) lists the sources. A `merge` source is merged into this fork, in file order. A `report` source is only measured.
To find new candidates, compare every fork branch with upstream:

```sh
gh api "repos/doldecomp/ogws/forks?per_page=100" --paginate --jq '.[].full_name'
gh api "repos/doldecomp/ogws/compare/master...<owner>:<repo>:<branch>" --jq '.ahead_by'
```

## Steps

1. Check `git status` and the running processes. If another session is merging into `master` or has uncommitted changes in files the sync touches, run with `--report` only.
2. Run `python tools/daily_sync.py` from the main checkout. It takes several minutes, because it builds every source. Add `-j 5` to leave CPU for other work.
   - It fetches every source, adding the remote if needed.
   - It resets branch `sync/daily` to `master` in the worktree `.sync/merge`, then merges each `merge` source. After each merge it builds and checks the SHA-1. A conflicting merge is aborted; a merge that breaks the build or the hash is undone.
   - It builds `master`, `sync/daily` and each source in its own worktree under `.sync/` and records the matched and linked code percentages.
   - It writes [progress/latest.md](../progress/latest.md) and appends to `progress/history.csv`.
3. Read `progress/latest.md`.
4. For each source with a conflict, resolve it in `.sync/merge`:
   - Run `git merge --no-edit --no-ff <source>` there again.
   - Keep the matched code from both sides. If both sides decompiled the same function, keep the side that scores higher in `report.json`; if equal, keep upstream's version and names.
   - For `splits.txt` and `symbols.txt`, prefer upstream's split boundaries and names, then reapply our boundary fixes that upstream lacks (see HANDOFF.md). Every symbol must still exist exactly once.
   - Build with `ninja` and check `build/tools/dtk.exe shasum -c config/RSPE01_01/build.sha1`. Commit the merge only if ninja exits 0 and the hash says OK. Otherwise run `git merge --abort` and note the source and its conflicting files for the owner.
   - Spend at most about 30 minutes on one source.
5. If `sync/daily` is ahead of `master` and the hash is OK, fast-forward `master` in the main checkout: `git merge --ff-only sync/daily`. Skip this if the main checkout has uncommitted changes in tracked files.
6. Refresh the tracker in the README with `python tools/readme_progress.py .sync/merge/build/RSPE01_01/report.json`. If `master` was not fast-forwarded in step 5, use the report in `.sync/r-master` instead.
   Commit `README.md`, `progress/latest.md` and `progress/history.csv` on `master`.
7. Add a short entry to the HANDOFF.md session log: what was merged, what conflicted, and the new percentages.
8. Report to the owner: the table from `progress/latest.md`, what was merged, and what still needs a decision.

## Rules

- Never push. The owner pushes.
- Never add a `Co-Authored-By` or any AI attribution line to commits.
- Never commit game files or anything from `orig/`.
- Don't delete the `.sync/` worktrees; they keep builds incremental. To remove one, delete its `orig/RSPE01_01/sys` junction first with `cmd /c rmdir`, then run `git worktree remove`.
