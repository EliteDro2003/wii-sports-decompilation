# Wii Sports decomp: 100% complete matching decompilation

This Wii Sports decomp is a finished, 100% complete matching decompilation of **Wii Sports** (US Revision 1), the 2006 Nintendo Wii game.
It turns the game's PowerPC machine code back into readable C and C++ source code that compiles to the original game, byte for byte.

This is an independent, AI-assisted spin-off of [doldecomp/ogws](https://github.com/doldecomp/ogws).
It covers all five sports (Tennis, Baseball, Bowling, Golf and Boxing) and the libraries the game is built on.

**Status: finished and tested.** Every function matches and every source file is linked.
The executable built from this source has the same SHA-1 hash as the one on the original disc, and the build was tested and played in the [Dolphin](https://dolphin-emu.org) emulator.

[Progress](#progress) · [Build it](#getting-started) · [FAQ](#faq) · [Documentation](#documentation) · [Contributing](#contributing) · [Credits](#credits)

<!-- progress:start (written by tools/readme_progress.py) -->
## Progress

### 100.00% matched, 100.00% linked

| Whole game | | Code | Count |
| --- | --- | ---: | ---: |
| **Matched** | `█████████████████████████` | **100.00%** | 14,120 of 14,120 functions |
| **Linked** | `█████████████████████████` | **100.00%** | 1,181 of 1,181 units |

- **Matched**: our C++ compiles to exactly the same machine code as the original.
- **Linked**: the whole source file matches, so the built game uses our version of it.

| Sport | | Matched | Linked |
| --- | --- | ---: | ---: |
| Bowling | `█████████████████████████` | 100.00% | 100.00% |
| Tennis | `█████████████████████████` | 100.00% | 100.00% |
| Baseball | `█████████████████████████` | 100.00% | 100.00% |
| Golf | `█████████████████████████` | 100.00% | 100.00% |
| Boxing | `█████████████████████████` | 100.00% | 100.00% |

US Revision 1, share of code size, from a local build on 24 December 2026.
<!-- progress:end -->

> [!NOTE]
> This fork is developed with heavy help from AI coding agents.
> A person directs the work and reviews the results, but has not read every line. Every merge must still rebuild the original executable byte for byte.
> See [AI-assisted work](#ai-assisted-work) below.

> [!IMPORTANT]
> This repository does **not** contain any game assets or assembly.
> You need your own copy of the game. The project is bring-your-own-disc.

## Credits

Almost everything here is the work of the [doldecomp/ogws](https://github.com/doldecomp/ogws) project and its contributors.
This fork started from their repository on 14 December 2026 and keeps its full history.
It regularly merges their new work.

Contributors to this fork:

- [EliteDro2003](https://github.com/EliteDro2003), who directs the work and reviews the results
- [Claude](https://github.com/claude), Anthropic's AI model, which wrote most of this fork's own changes as a coding agent. The specific agents used were Opus 5.1, Opus 5.2, Fable 5.1 and Fable 5.2, with some early and late commits by Opus 5.5 and Opus 5.6

Thank you to everyone who has contributed to ogws:

- [kiwi515](https://github.com/kiwi515), the project lead and by far its largest contributor
- [GibHaltmannKill](https://github.com/GibHaltmannKill)
- [Tanline666](https://github.com/Tanline666)
- [vabold](https://github.com/vabold)
- [snailspeed3](https://github.com/snailspeed3)
- [Alex9303](https://github.com/Alex9303)
- [jpeisach](https://github.com/jpeisach)
- [encounter](https://github.com/encounter), who also makes [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and [objdiff](https://github.com/encounter/objdiff), which this work depends on
- [plyd823](https://github.com/plyd823)
- [akiramusic000](https://github.com/akiramusic000)
- [ThePlayerRolo](https://github.com/ThePlayerRolo)

Other public decompilations also helped with this fork's own changes:

- [doldecomp/forecast](https://github.com/doldecomp/forecast) (Forecast Channel, CC0): source forms for `strtold`, `lyt_window` and the `ef_disc` and `ef_cylinder` emitters
- [Nikman800/wiiplay](https://github.com/Nikman800/wiiplay) (Wii Play, CC0): source forms for `eggModelBoundingInfo` and `ef_animcurve`, and the notes on how the compiler works that made many of the last matches possible
- [revvmp/pokemon-rumble-decomp](https://github.com/revvmp/pokemon-rumble-decomp) (Pokémon Rumble, MIT): read for the last curve functions in `ef_animcurve`; no code was copied

This fork also merges work from [kiwi515/ogws](https://github.com/kiwi515/ogws) and follows Alex9303's [Bowling branch](https://github.com/Alex9303/ogws/tree/Bowling).
For upstream's live progress, see [decomp.dev](https://decomp.dev/doldecomp/ogws), and join their [Discord](https://discord.gg/hKx3FJJgrV) to take part.

ogws is released under [CC0 1.0](LICENSE). This fork keeps that license.

## Supported version

| Version         | SHA-1 hash                                 |
| --------------- | ------------------------------------------ |
| US (Revision 1) | `8bb422971b88b5551a37de98db69557df7b46637` |

Only the US Revision 1 disc (game ID `RSPE01`) is supported.

## Getting started

Check that your copy of the game is a supported version.
Then dump it and follow the build steps in [docs/getting_started.md](docs/getting_started.md).

> [!TIP]
> Not sure which version you have?
>
> Enter this button combination on the title screen, using any remote:
>
> ```text
> A, D-Up, 2, D-Down, B, 1, 1, B, D-Left, A, D-Right
> ```
>
> The build date appears in the bottom-left or bottom-right corner of the screen.

| Build date  | Version         |
| ----------- | --------------- |
| 2006/10/07  | US (Revision 0) |
| 2007/07/05  | US (Revision 1) |

## FAQ

### Is this the original Wii Sports source code?

No. It is new source code, written by studying the machine code in the retail game.
Many names of functions, classes and variables are guesses.

### Does it include the game, a ROM or an ISO?

No. You need a disc image dumped from your own copy of Wii Sports. The build reads what it needs from there.

### Where can I download the Wii Sports decomp?

Clone this repository, or use **Code > Download ZIP** on GitHub. You get source code, not a playable game.
To build the game's executable, you need your own copy of Wii Sports. See [Getting started](#getting-started).

### Is the Wii Sports decomp finished?

Yes. All of the code in the US Revision 1 executable is decompiled, 100% matched and 100% linked.
It is tested by rebuilding the executable and comparing its SHA-1 hash with the original, and by playing the build in Dolphin.
Many names are still guesses, so work on readability can go on.

### Can I play Wii Sports on PC with this?

No. This repository rebuilds the original Wii executable. It is not a PC port or an emulator.

### What does "matching" mean?

A function matches when the compiler turns our source into exactly the same instructions as the original.
When every function and all data in a source file match, the file is linked into the rebuilt game.

### How is this different from doldecomp/ogws?

[ogws](https://github.com/doldecomp/ogws) is the original project, and most of the code here comes from it.
This spin-off adds work done with AI coding agents, which upstream does not accept for SDK code.
See [AI-assisted work](#ai-assisted-work).

### Which tools does it use?

The Metrowerks CodeWarrior (MWCC) PowerPC compiler, [decomp-toolkit](https://github.com/encounter/decomp-toolkit) to split and link the executable, and [objdiff](https://github.com/encounter/objdiff) to compare the results.

## Documentation

| Guide | What it covers |
| --- | --- |
| [Building Wii Sports from source](docs/getting_started.md) | Setup on Windows, macOS and Linux, building and diffing |
| [Matching functions with MWCC](docs/matching.md) | How to match a function, and compiler habits found along the way |
| [Map of the game code](docs/code_map.md) | Where things are in the game code, how it runs, and what the names mean |
| [Contributing](docs/contributing.md) | Project structure and code style |
| [splits.txt](docs/splits.md) and [symbols.txt](docs/symbols.md) | The decomp-toolkit configuration files |
| [Progress report](progress/latest.md) | This fork compared with upstream and other forks |
| [Roadmap](ROADMAP.md) and [current state](HANDOFF.md) | The plan, open problems and the work log |

## AI-assisted work

Most of this fork's own changes were written by AI coding agents, working on tasks a person assigned. That person reviewed the results, but not every line.
A function counts as matched only when the compiled code is identical to the original game.
Each merge must still rebuild the original executable with the SHA-1 hash above.

Upstream does not accept SDK code written by or with the help of large language models (see their [AI/LLM policy](https://github.com/doldecomp/ogws#aillm-policy)).
For that reason, this fork's changes are not submitted upstream as they are.
Anything offered upstream should first be reviewed against their rules by a person.

## Contributing

Follow [docs/contributing.md](docs/contributing.md) for code style and structure, and [docs/matching.md](docs/matching.md) for matching single functions.

> [!CAUTION]
> Do not use leaked material, such as leaked source code or SDK material meant only for licensed developers.
> Debugging information left behind in retail games, such as symbol maps, debug builds or object files, is fine.

## Disclaimer

This is an unofficial fan project for research and preservation.
It is not affiliated with or endorsed by Nintendo. Wii and Wii Sports are trademarks of Nintendo.
