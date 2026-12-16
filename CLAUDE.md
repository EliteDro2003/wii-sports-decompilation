# Notes for Claude sessions

This is a private spin-off of doldecomp/ogws (the Wii Sports matching decompilation). Its goal is a native source port to Meta Quest 3.

- At the start of a session, read [HANDOFF.md](HANDOFF.md) (current state, environment, blockers) and [ROADMAP.md](ROADMAP.md) (the plan).
- At the end of a session that changed anything:
  - Update HANDOFF.md: the "Last updated" date, any changed state, and a new entry at the top of the session log.
  - Tick the finished items in ROADMAP.md.
- Never commit game files or anything from `orig/`. Never use downloaded copies of the game. The project is bring-your-own-disc.
- Other sessions may be working on this machine at the same time. Check `git status` and running installs before changing shared state.
- For project structure and code style, see [docs/contributing.md](docs/contributing.md). For build steps, see [docs/getting_started.md](docs/getting_started.md).
