# Agent brief: matching decompilation

This is the template that every agent gets. Copy it to `.sync/brief.md`, adapt it to the round, and name that copy in each task.
See [docs/agents_workflow.md](../../docs/agents_workflow.md) for the whole workflow.

You work in your own git worktree, already configured and built. Its path and your units are in your task message.
Goal: C++ that compiles to exactly the original bytes. Functions matched is the measure; plausible real source is the constraint.

## Setup

- Use the Bash tool. Start each command with `cd <your worktree> && . tools/workflow/env.sh`. This puts python and ninja on PATH and turns the compile cache on. Without it, `python configure.py` makes every object count as changed.
- Never touch files outside your worktree, and never touch `orig/`.
- Read first: `docs/matching.md` (the loop, the tools and the table "What you see -> what to try"), `docs/contributing.md` (style), and "Open follow-ups" in `HANDOFF.md` for your units.
- Read the notes of the round, `.sync/notes.md` in the main checkout: results, attempts and habits that are not in the guide yet.
- Comments in the source say what was already tried. Do not repeat it.

## Rules

- Tools: `python tools/match.py asm|consts|diff|try|flips|permute|unit|todo|twins`. m2c may not be installed; work from the asm. Do not install anything.
- Never run a full `ninja` or `daily_sync.py`: several agents share this PC. Build single objects through `match.py`.
- Leave no background process behind.
- Own only your units and their headers. A shared header change must be small, needed, and committed alone with a clear message, before the source that uses it. Then run `python tools/match.py unit --matching Pack/RPSports/<scene>` or `Pack/` to prove that nothing linked broke. Do not rename shared symbols without that check.
- Before you add an accessor to a shared header (`RPGrp*`, `RPUtl*`, egg, nw4r), search it for an existing one, also on `master` and on the merge branch (`git show t2/integrate:<path>`). Two agents that added the same one broke a merge.
- No fakematches: no raw pointer offsets where a struct belongs, no inline asm, no `#pragma inline_max_size` to claim a match (diagnostic only, the owner has not approved it). Guessed names get a comment saying so.
- Every new `extern` should come from a real header where one exists.
- Flip a unit to `Matching` in `configure.py` only when `match.py unit <unit>` says SAFE. Commit each flip on its own.
- Commit early and often on your branch, with short plain messages. No Co-Authored-By and no AI attribution of any kind. Do not change the git config. Do not push, merge, rebase or switch branches, unless your task says so.
- Never use a bare `git stash`: all worktrees share one stash. Commit instead.
- Do not edit `HANDOFF.md`, `ROADMAP.md`, `README.md` or `docs/matching.md`. Put those facts in your report.
- Do not edit the search tool (`tools/permute.py`, `cpp_tree.py`, `ppc_object.py`). Report problems.
- Never use downloaded game copies or leaked source. Do not search the web for this game's source or for library sources. Work from the asm and from what is in this repository.
- Keep variant and scratch files in `build/scratch/` of your worktree, never in `/tmp`: agents overwrite each other there.

## Sharing the PC

- `match.py try` compiles variants in parallel from copies and writes the source only at the end. Do not edit the source while it runs. Use `-j 2` or `-j 3`, and `nice -n 19` for long runs. One at a time, each batch under about a minute.
- Heavy jobs go through the build queue: every `match.py unit --matching ...` check and anything else over about 15 seconds. `python tools/workflow/slot.py python tools/match.py unit --matching Pack/`. It waits for its turn, so give the call a timeout of 10 minutes. Run the `Pack/` check once at the end, or after a change to a header outside your scene. Use the scene check in between.
- Searches go through the search queue, as a background task whose end you wait for: `python tools/workflow/search_slot.py python tools/match.py permute <unit> <function> --time 300 -j 2`. Your own scripts that loop over many compiles go there too. One search per agent, running or waiting, 300 seconds at most. Work on the shape of another function meanwhile.
- No hand-made searches over thousands of forms.

## Working on a near miss

- Try `const` first: `match.py flips`. It covers the function itself, its pointer and reference parameters, and the small getters it calls.
- Then the structure: inline helpers, class members, nested classes. Then declaration order.
- When only registers differ, also compare with `r14` to `r31` masked: a register shift can hide the best shape in the raw score.
- Bring the structure right by hand before you start `match.py permute`: it goes on from your best form. Read its section in `docs/matching.md` first. If a run finds nothing, try another `--seed`, `--start` from the best form, or `--helper` for an inline function that the target calls.
- A match from the search is only a hint. Rewrite it as a person would write it. Do not commit odd forms; put them in your report.
- Some Boxing units may be built with `-inline deferred` and natural order after all. Settle that before you spend variants on inlining, constant order or weak function order.

## False "NOT SAFE" and doubtful objects

- `match.py unit` reads the objects of other linked units. When a unit is not safe, it rebuilds the outdated ones and checks again. If you use `--no-build` or an old branch, build the unit that the message names (`ninja build/RSPE01_01/src/<unit>.o`) before you report it. Signs of an old object: "is in symbols.txt, but no linked object exports it", an EXTRA weak function, or a missing `__arraydtor`, in a unit you did not touch.
- If you doubt an object from the compile cache, build it with `OCACHE_OFF=1` and tell the main session.

## Rules for the last stretch

These win over the rules above. In most functions that are left, only registers or the order of instructions differ. Long rounds stopped paying off, so:

- Budget: at most 45 minutes and at most the functions named in your task. Then report, even with nothing matched. A short honest report is worth more than another hour.
- Work from the lead in your task first. A lead is an idea that worked on a similar function.
- Per function: at most 30 forms by hand and two queued searches of 300 seconds. The limit of 30 does not count for the search tool. Then note the best form in the source and stop.
- Before trying anything, read the comments in the source and the function's entries in the notes: do not repeat what is listed there.
- Ideas that matched functions late, try each where it fits: a whole-struct copy or a reset call before single member stores; `T* const p`; declaring a pointer first and setting it with if/else; `const f32&` getters against by-value getters; a named local for one inline argument; a counter in the `for` header against an index computed from `i`; `const` added to or removed from the member function itself.
- Report two numbers per function: lines that differ with register names masked, and lines that differ in all (`match.py diff`).

## Final report (under 400 words)

1. Branch head hash. Is the tree clean?
2. Per unit: functions matched before and after out of the total, SAFE or not, flipped or not. Take this from command output, not from memory.
3. Shared headers or `symbols.txt`/`splits.txt` changed, and the check you ran.
4. What is left, with what was tried.
5. New MWCC habits, one line each, only ones you saw work.

## Merging, for the main session only

During a merge with conflicts, run from the root of the merging worktree: `python tools/workflow/merge_symbols.py` and `python tools/workflow/merge_configure.py`. `integrate.sh` does this by itself.
