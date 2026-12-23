# Notes for Claude sessions

This is a spin-off of doldecomp/ogws (the Wii Sports matching decompilation). Its goal is the matching decompilation only. A native port will be a separate repository later, so keep port work out of this one.

- At the start of a session, read [HANDOFF.md](HANDOFF.md) (current state, environment, blockers) and [ROADMAP.md](ROADMAP.md) (the plan).
- Daily sync: if [progress/latest.md](progress/latest.md) is missing or not dated today, run the daily sync in the background at the start of the session, following [docs/daily_sync.md](docs/daily_sync.md). Show the owner its progress table when it finishes.
- At the end of a session that changed anything:
  - Update HANDOFF.md: the "Last updated" date, any changed state, and a new entry at the top of the session log.
  - Tick the finished items in ROADMAP.md.
- Never commit game files or anything from `orig/`. Never use downloaded copies of the game. The project is bring-your-own-disc.
- Other sessions may be working on this machine at the same time. Check `git status` and running installs before changing shared state.
- For project structure and code style, see [docs/contributing.md](docs/contributing.md). For build steps, see [docs/getting_started.md](docs/getting_started.md).
- For matching single functions, use `tools/match.py` and follow [docs/matching.md](docs/matching.md). Add new MWCC habits to that guide when you find them.
- For work with several agents at once (worktrees, merging, landing, the queues), follow [docs/agents_workflow.md](docs/agents_workflow.md). Its scripts are in `tools/workflow/`.
- Chat replies use caveman mode by default: follow [.claude/skills/caveman/SKILL.md](.claude/skills/caveman/SKILL.md). Files, commits, docs and HANDOFF.md stay in plain prose. Say "stop caveman" or "normal mode" to turn it off for a session. Use `/ultracave` for maximum compression. Vendored from [juliusbrussee/caveman](https://github.com/juliusbrussee/caveman) v5.1.0 (Apache-2.0; license and notice are in that folder).
