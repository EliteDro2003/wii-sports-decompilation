# Working with parallel agents

How several agents work on this repository at the same time on one PC, and how their work gets into `master` without breaking it.
The scripts are in [tools/workflow](../tools/workflow). They need Windows with Git Bash.

## The idea

- One **main session** hands out units, merges and lands. It is the only one that moves `master`.
- Each **agent** has its own git worktree, `.sync/<name>`, on its own branch, `t2/<name>`. It owns a set of units and checks them with `python tools/match.py unit <unit>`. It never runs a full build.
- One **merge worktree**, `.sync/integrate` on branch `t2/integrate`, collects finished branches. One full build there covers several branches.
- `master` moves only after that build gives the original hash and the report shows no loss.

`.sync/` is in the main checkout and is ignored by git. It holds worktrees, locks, logs, the compile cache and the notes of the round. Nothing in it is backed up: write what must stay into the repository.

## One round

1. Make a worktree per agent: `bash tools/workflow/seed.sh <name>`.
2. Give each agent its task: the worktree, its units, what is known about them, and the path of the brief ([tools/workflow/brief.md](../tools/workflow/brief.md)).
3. When agents report, write their results to `.sync/notes.md`. Then merge the branches together:

   ```bash
   bash tools/workflow/integrate.sh t2/foo t2/bar 2>&1 | tee .sync/integrate.out
   ```

4. Read the output. It must show `ninja exit 0`, `main.dol: OK` and `gate exit 0`.
5. Land it: `bash tools/workflow/land.sh .sync/integrate.out`. It prints the new `master` commit, or `NOT LANDED`.
6. A finished worktree can take the next task. Run `seed.sh <name>` for a new name, or merge `master` into the old branch.
7. At the end of the round, move new habits into [matching.md](matching.md) under the section that fits, and refresh `HANDOFF.md` and `ROADMAP.md`.

### The report gate

`integrate.sh` compares the new report with `.sync/baseline.json`, the report of the last landed build, through `tools/compare_reports.py`. A function that was matched and is not any more is "lost". One with a lower percentage is "worse". Either fails the gate.

Sometimes a shared header is right and makes one unfinished function a little worse. After you review that, name exactly those functions:

```bash
ACCEPT="FunctionA FunctionB" bash tools/workflow/land.sh .sync/integrate.out
```

A lost function or a unit that no longer links is never accepted this way.

### Two queues

- `slot.py` is the build queue. Two heavy commands run at once, the others wait. Full builds and `--matching` checks go through it.
- `search_slot.py` is the search queue for `match.py permute` and other searches. It also runs two at once, at idle priority, so searches do not hold up builds.

The locks belong to the running process. They are free again when it ends, also after a crash. The lock files stay behind; that is normal.

## Rules that keep it safe

- **No bare `git stash`.** All worktrees share one stash, so one agent can pop the work of another. Commit to the branch instead.
- **Check the branch before you merge or commit.** The scripts stop when the merge worktree is not on `t2/integrate` or the main checkout is not on `master`.
- **`master` is only fast-forwarded.** `land.sh` uses `git merge --ff-only`. If it refuses, `master` has moved: merge `master` into `t2/integrate`, build and land again.
- **Land only what was built.** `land.sh` refuses when the merge worktree has uncommitted changes, or when ninja still has something to compile. The output file must be the one of that exact build.
- **Clean trees only.** `integrate.sh` and `seed.sh` stop when the tree has changes.
- **Agents do not merge, rebase, push or switch branches.** They do not touch files outside their worktree or anything in `orig/`.
- **Commit after every function.** A power loss left commits intact but filled uncommitted files with zeros.
- **Shared headers are committed on their own**, small and with a check of the linked units.
- **Look before you remove a worktree.** Run `git worktree list` and `git status` in it first. Another session may still use it.
- **No attribution lines.** `integrate.sh` prints commit messages that have one.

## Set up a fresh checkout

1. Follow [getting_started.md](getting_started.md) until the main checkout builds and the hash says `OK`.
2. If python or ninja is not on the PATH of Git Bash, write their folders into `.sync/local.sh`. The `python` that Windows puts in `WindowsApps` only opens the Store, so it does not count.

   ```bash
   WF_PYTHON_DIR="C:/path/to/Python312"
   WF_NINJA_DIR="C:/path/to/ninja"
   ```

3. Optional but worth it: build the compile cache with `bash tools/workflow/ocache/build.sh`. Then source `env.sh` and run `python configure.py` again in every checkout that should use it.
4. Make the merge worktree from the main build: `bash tools/workflow/mkwt.sh integrate`.
5. Save the report of that build as the first baseline: `cp .sync/integrate/build/RSPE01_01/report.json .sync/baseline.json`.
6. Copy `tools/workflow/brief.md` to `.sync/brief.md`, adapt it, and start an empty `.sync/notes.md`.

Start every shell with `. tools/workflow/env.sh`.

## The scripts

| Script | What it does |
| --- | --- |
| `env.sh` | Source it first. Finds the main checkout, sets PATH, the version and the compile cache. The variables are listed at its top. |
| `mkwt.sh <name>` | New worktree and branch, seeded from the build of the main checkout with `tools/setup_worktree.ps1`. |
| `seed.sh <name>` | New worktree and branch, or an existing clean one, seeded from the build of the merge worktree. Ninja then has almost nothing to do. It mirrors the build folder: everything in `build/` of the target is replaced, also `build/scratch/`. |
| `integrate.sh <branch>...` | Merges branches into the merge branch, resolves the usual conflicts, builds once, checks hash and report. |
| `land.sh <output>` | Fast-forwards `master` when all checks passed, and saves the new baseline. |
| `merge_symbols.py` | Resolves a conflict in `symbols.txt` address by address. Exit code 1 when both sides changed the same symbol. |
| `merge_configure.py` | Resolves conflicts in `configure.py` that only differ in `Matching` flags. |
| `room.ps1` | Waits until CPU and memory have room, then prints the number of build jobs. Its limits are parameters. |
| `slot.py <command>` | The build queue. `WF_SLOTS` changes the number of slots. |
| `search_slot.py <command>` | The search queue. `WF_SEARCH_SLOTS` changes the number of slots. |
| `var.py` | Tries variants that also change headers, and shows several functions at once. `match.py try` changes only the source file. For long lists of forms of one function, `tools/try_many.py` is much faster: it compiles many in one file. |
| `docs_tools/refresh_docs.py <report>` | Refreshes the numbers and lists in `HANDOFF.md` and `ROADMAP.md`. `--print` only shows them. |
| `ocache/ocache.cs`, `ocache/build.sh` | The compile cache and its build script. |
| `brief.md` | The template for the rules that each agent gets. |

### The compile cache

`ocache.exe` runs in place of the compiler wrapper; `configure.py` uses it when `MWCC_WRAPPER` is set. It reuses an object only when the flags, the source and every header have the same content. All worktrees share it. It cut a full rebuild from about 9 minutes to 1.5 minutes.

- `OCACHE_OFF=1` runs the compiler only. `OCACHE_VERIFY=1` compiles on a hit too and compares.
- The objects and `log.txt` are in `.sync/ocache/`. Nothing removes old objects, so delete the folder when it gets too big.
- Do not rebuild the `.exe` while a build runs.

If `.ninja_log` is damaged, for example after a power loss, ninja downloads its tools again. Pass `--dtk`, `--objdiff`, `--sjiswrap` and `--compilers` to `configure.py` to prevent that.

## What was tested

These are generalised copies of the scripts that ran the rounds up to 2026-12-23. The originals did all merges of those rounds. For the copies:

- Run: `env.sh`, `slot.py`, `search_slot.py`, `room.ps1` (it only reached its "busy" exit), `docs_tools/refresh_docs.py`, and `ocache/build.sh`. The cache it builds compiles, but no object was built with it yet.
- Checked for syntax only: `integrate.sh`, `land.sh`, `seed.sh`, `mkwt.sh`, `merge_symbols.py`, `merge_configure.py` and `var.py`. Watch their first run. Use `SEEDONLY=1` for the first `seed.sh`.
