# Handoff

Current state of this repo, for whoever picks it up next: a person or a Claude session.
Update it at the end of every working session. The plan lives in [ROADMAP.md](ROADMAP.md).

_Last updated: 2026-12-24_

## Where I left off

Written on 2026-12-24, after round 8. Start here.

- **State: complete.** Every function of US Rev 1 matches (14,120 of 14,120) and every unit links (1,181 of 1,181). The hash of the built game is right. 2026-12-23 started at 71.66% and 55.71%.
- **Pushed:** rounds 6 and 7, on 2026-12-24 (`395504c1`). The owner decides about each push.
- **This checkout is a new clone,** made after the history was rewritten. Its `.sync/` holds the notes, the brief, the round rules (`round5.md`), the compile cache and ten agent worktrees plus `integrate`. The main build uses the compile cache in this `.sync/` and no longer needs the old checkout. The history of `origin/master` was rewritten once more during round 5, to add attribution lines. The commits of round 5 were replayed on the new history before the push. The files are the same as the ones that were built and checked. The `t2/<name>` branches, the worktrees in `.sync/` and the local branch `backup/round5-old-history` still have the old history: do not merge or push from them, and make new worktrees for the next round.
- **What is left:** nothing to match. Open work is review: guessed names and forms ("To review" below), merging upstream, and US Rev 0, which this repository does not build completely.
- **What the 100% rests on.** A few forms are not proven to be the original source. The owner accepted `#pragma optimization_level 0` around `DBInitInterrupts`, an unused local in `LoadResourceTraining`, a dead store in `RPSportsText3DScore::Calc` and a cast in `BlendMgr::Calc`. `RPTnsTarget` links because five plain source changes, chosen by the size they add, take one function one unit over the inline limit. Earlier rounds accepted more forms like these: see "To review" below and the REVIEW marks in the source. Five files hold a pragma: `DebuggerDriver.c`, `hidd_conn.c` and `RPBowCtrl.cpp` (`dont_inline`), `g3d_resanmchr.cpp` (`fp_contract`) and `HBMGUIManager.cpp` (`opt_propagation off`). Some low-level library files hold hand-written assembly.
- **What solved the last functions (round 8):** array entries bound to references at the top of the loop (`CreateVs`), a byte read back through the value pointer (the three curves, with help from `revvmp/pokemon-rumble-decomp`, MIT), and the inliner's own sizes (`tools/mwcc_trace.py --inline`, for `RPTnsTarget`).
- **What solved functions in round 7: our own tracer.** `tools/mwcc_trace.py` shows which register the compiler gave to each value and in what order. `tools/mwcc_sim.py` replays that with another numbering, so the change that gives the original's registers is known before the source is touched. Five functions that had resisted thousands of forms matched on the first day: `RPGolKCol::VisitColumn`, `fn_80320EFC`, `RPBoxCtrlCpu::Think`, `fn_80318EB0` and `BlendMgr::Calc`. Always trace first. See "Tracing the compiler" in [docs/matching.md](docs/matching.md).
- **What solved functions in round 6:** a written model of how the compiler numbers and colours registers and schedules instructions, from the notes of the Wii Play decompilation (`tools/LEVERS.md` and `tools/MATCHING.md` in `Nikman800/wiiplay`). With it an agent first derives which value is coloured too early or too late, and then picks the form that moves exactly that value. It matched `RPSportsLytBwgGlfScorecard::Calc`, `RPBowLytCountNagitaoshi::Calc`, `RPBowBallModel::Draw` and `RPBoxArm::Calc` within an hour each, and took `fn_80320EFC` from 282 differing lines to 10. The habits are in [docs/matching.md](docs/matching.md) under "The colouring model".
- **What solved functions in round 5:** other public matching decompilations. `doldecomp/forecast` (Forecast Channel) and `Nikman800/wiiplay` (Wii Play) are CC0 and use the same compiler, GC/3.0a5.2. They gave `strtold`, `ef_disc`, `ef_cylinder`, `lyt_window`, `eggModelBoundingInfo` and most of `ef_animcurve`. Wii Play has the same RP engine and the same versions of NW4R and EGG as this game. Forecast has later library versions, so only some files fit. See "Look at other matching decompilations" in [docs/matching.md](docs/matching.md). The other new habits: a getter that returns a named local (`RPTnsPole::CollideBall`), a static of the function instead of the class (`RPGrpModelRfl::DrawGX`), and a named `int` local for a row index (`RPBowField::Draw`).
- **Memory limits the searches.** `match.py permute` stops when less than 6 GB of memory is free. With ten agents and other sessions open, every search of round 5 stopped after 10 to 60 seconds. Run searches when the PC is quiet.
- **What solved the last functions:** plainer source without leftovers of register tries, the right parameter order of a callee, and code moved into an inline member. The guide has them under "Try these first" and "Arguments of a call".
- **Branches named `t2/<name>`** are only on this machine and are merged. Look at `git worktree list` and `git status` in each worktree before you remove anything.
- **Unattended search:** `tools/permute_batch.py` runs a list of functions for hours. It compiles many variants in one file now, which is 1.6 to 4.6 times faster. A match from it must be turned into natural code before it is committed. `fn_80320EFC` cannot be searched at the moment: the cut unit gives other code than the real one.

To pick up again:

1. Run `git status` and the daily sync (see CLAUDE.md).
2. Go through the review lists below. Every change must keep the hash and the report at 100%.
3. Merge upstream when it moves, and check the build after each merge.

How the rounds are run:

- Each agent has its own worktree in `.sync/` (git-ignored), owns a set of units and checks them with `python tools/match.py unit <unit>`. The main session merges several branches into `t2/integrate`, runs one full build, compares the report with the last one, and only then moves `master` forward. No function may be lost.
- The scripts are in `tools/workflow/` and explained in [docs/agents_workflow.md](docs/agents_workflow.md). `.sync/` (git-ignored, on the main machine) holds the notes of all agents (`notes.md`), their brief (`brief.md`), the queues and the compile cache.
- `.sync/ocache.exe` is a compile cache for all worktrees. It skips every compile whose inputs did not change. `configure.py` uses it when `MWCC_WRAPPER` is set, which `tools/workflow/env.sh` does. `OCACHE_OFF=1` turns it off.
- **Power loss.** The PC lost power on 2026-12-23 at 09:48. Commits were intact, uncommitted files were filled with zeros. Commit after every function. If `.ninja_log` is damaged, ninja downloads its tools again; pass `--dtk`, `--objdiff`, `--sjiswrap` and `--compilers` to `configure.py` to prevent that.

## Goal

Finish the matching decompilation of Wii Sports (US Rev 1): C++ source that compiles back to the original game, byte for byte, while staying in step with upstream [doldecomp/ogws](https://github.com/doldecomp/ogws).

A native port is planned as a separate repository, later. Port work is out of scope here; notes kept for it are in [docs/future_port_notes.md](docs/future_port_notes.md).

## Repository

| Item | Value |
| --- | --- |
| This repo | [EliteDro2003/wii-sports-decompilation](https://github.com/EliteDro2003/wii-sports-decompilation) |
| Forked from | [doldecomp/ogws](https://github.com/doldecomp/ogws) at `61640c9c`, 14 Dec 2026, CC0, full history kept |
| Remotes | `origin` = this repo, `upstream` = doldecomp/ogws (`git fetch upstream` to pull their matches) |
| Default branch | `master` |
| Commit identity | Repo-local: name `EliteDro2003`, no email (`user.email` is empty on purpose; keep it that way) |
| `gh` default repo | Set to this repo (otherwise `gh` targets upstream) |

Changes from upstream so far:

- `0b0b21ae` removed `.github/workflows/build.yml`. It needs doldecomp's `ghcr.io/doldecomp/ogws-build` container, which supplies the game files, so it can't run here. There is no CI.

This is a spin-off for full freedom, not a contribution fork. Upstream's rules still matter if code is ever sent back.
Their LLM policy has allowed AI help on Pack Project game code since 29 Aug 2026, but never on SDK code, and the leads have the final say.

## Environment (Windows 11 dev machine)

| Tool | Version | Location / note |
| --- | --- | --- |
| Python | 3.12.10 (winget, user scope) | `%LOCALAPPDATA%\Programs\Python\Python312\python.exe` of the account that installed it |
| ninja | 1.13.2 (winget) | `...\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe\ninja.exe` |
| decomp-toolkit | v1.7.1 | Downloaded by the build into `build\tools\dtk.exe` |
| git, gh | gh 2.106.1 | gh logged in as EliteDro2003 |

- Shells opened before the install don't have the new PATH, so restart the terminal or use the full paths above.
- Bare `python` may still resolve to the Microsoft Store placeholder. Prefer the full path or `py`.
- winget's `msstore` source fails here with a certificate error (`0x8a15005e`). Pass `--source winget`.
- Another Claude session may also be installing or using Python on this machine. Check before installing anything.
- **Main machine.** Python and ninja are not on PATH. `tools/setup_worktree.ps1` and `tools/daily_sync.py` look for them in the folders of all Windows accounts. For parallel work in a git worktree, run `powershell -ExecutionPolicy Bypass -File tools\setup_worktree.ps1` inside it. It links the disc, copies `build/`, marks the copied outputs current with `ninja -t restat` and builds in about a minute. `orig/RSPE01_01/sys` in a worktree is a junction to the main checkout: to remove a worktree, delete the junction first with `cmd /c rmdir`. This checkout has only `sys/main.dol`, no ISO.
- **Daily sync.** [docs/daily_sync.md](docs/daily_sync.md) and `tools/daily_sync.py` merge upstream and chosen forks into a `sync/daily` branch and write [progress/latest.md](progress/latest.md). Its worktrees live in `.sync/` (git-ignored). CLAUDE.md starts it at the first session of each day; there is also a manual task, "Wii Sports decomp: daily sync", under Scheduled in the Claude app (this machine only).
- **Second machine.** It has no winget. `tools/setup_worktree.ps1` finds its Python and ninja paths too. Python 3.12.10 is installed per-user from python.org, and ninja 1.13.2 is at `C:\Tools\ninja.exe`. The disc is in `orig/RSPE01_01/`. The ISP filter did not block `files.decomp.dev` here on 2026-12-18. A clean build takes only a few minutes on this machine.
  - The per-user Python installer fails with `0x80070003` when Claude Code runs it, because the app sandboxes AppData. Run it from a real terminal instead.

## Build status

- The owner's own dump is in place: `orig/RSPE01_01/RSPE01.iso`, 4.7 GB, ignored by git.
  - The disc header says `RSPE01`, disc version `01`, which is **US Rev 1**.
  - Its `sys/main.dol` SHA-1 is `8bb422971b88b5551a37de98db69557df7b46637`, matching `config/RSPE01_01/config.yml`.
- The disc splits cleanly: dtk found 14,122 functions and wrote 845 objects, with one alignment warning in `RPSports_801E7EB4.cpp` `.rodata`.
- **The full matching build works** (first run on 2026-12-16).
  - `ninja` runs all 633 steps.
  - The rebuilt `build/RSPE01_01/main.dol` hashes to `8bb42297…`, identical to the original.
  - `objdiff.json` and `build/RSPE01_01/report.json` are generated, and the progress figures match the snapshot below.
  - A clean build takes about an hour on this machine.
- The CodeWarrior compilers are cached in `build/compilers`, from `files.decomp.dev/compilers_20250812.zip`.
  - The ISP's filter (Spectrum Security Shield / CUJO) blocks `files.decomp.dev`. Over HTTPS this shows up as `SSL: WRONG_VERSION_NUMBER`.
  - The owner paused the shield to download them. Pause it again if `build/` is deleted or a new tool or compiler tag needs downloading.
- Rev 0 (build date 2006/10/07) has its own config in `config/RSPE01_00`. Put that disc in `orig/RSPE01_00/` and build with `configure.py --version RSPE01_00`. Rev 0 support is newer and partial.
- Don't use downloaded copies of the game. The project is bring-your-own-disc.
- `objdiff.json` appears after the first successful build. Open the project folder in [objdiff](https://github.com/encounter/objdiff).

## Decomp progress snapshot

Local build on 2026-12-24: 100.00% matched overall, 100.00% fully linked (1,181 of 1,181 units, 14,120 of 14,120 functions). Upstream `master` (`c8874439`, built locally by the daily sync) is at 34.90% and 28.88%; see [progress/latest.md](progress/latest.md) for every tracked source.

| Area | Progress | Size |
| --- | --- | --- |
| NW4R | 100.00% matched, 100.00% linked (2,250/2,250 functions, 191/191 units) | 499 KB |
| EGG | 100.00% matched, 100.00% linked (851/851 functions, 84/84 units) | 183 KB |
| RVL SDK | 100.00% matched, 100.00% linked (2,868/2,868 functions, 360/360 units) | 737 KB |
| RVLFaceLib | 100.00% matched, 100.00% linked (204/204 functions, 15/15 units) | 62 KB |
| Home Menu lib | 100.00% matched, 100.00% linked (132/132 functions, 6/6 units) | 45 KB |
| RP Kernel | 100.00% matched, 100.00% linked (498/498 functions, 49/49 units) | 92 KB |
| RP System | 100.00% matched, 100.00% linked (400/400 functions, 24/24 units) | 54 KB |
| RP Graphics | 100.00% matched, 100.00% linked (369/369 functions, 27/27 units) | 55 KB |
| RP Audio | 100.00% matched, 100.00% linked (83/83 functions, 7/7 units) | 13 KB |
| RP Utility | 100.00% matched, 100.00% linked (450/450 functions, 47/47 units) | 76 KB |
| RP Sports Common | 100.00% matched, 100.00% linked (1,193/1,193 functions, 78/78 units) | 286 KB |
| Tennis | 100.00% matched, 100.00% linked (1,045/1,045 functions, 75/75 units) | 231 KB |
| Baseball | 100.00% matched, 100.00% linked (1,271/1,271 functions, 48/48 units) | 255 KB |
| Golf | 100.00% matched, 100.00% linked (994/994 functions, 72/72 units) | 230 KB |
| Boxing | 100.00% matched, 100.00% linked (884/884 functions, 46/46 units) | 301 KB |
| Bowling | 100.00% matched, 100.00% linked (628/628 functions, 52/52 units) | 264 KB |

### What is left

Nothing. Every unit links since 2026-12-24.

## Matched in this repo

This table stops at 2026-12-21, and some rows use older unit names and counts. For the units from 2026-12-22, `build/RSPE01_01/report.json` and `configure.py` are the reference.

| Unit | Branch | Notes |
| --- | --- | --- |
| `Pack/RPUtility/RPUtlAccAnalyzer.cpp` | `master` | 31/31 functions, linked. Accelerometer smoother plus a `RPUtlRingBuffer<T>` template. All names are guesses (no symbols). |
| `Pack/RPUtility/RPUtlRigid.cpp` | `master` | 10/13 functions match; still `NonMatching`. Rigid-body physics (inertia, forces, collision response). `getSpinQuat`, `collide` and `collideVelocity` differ only in register allocation. `getSpinQuat` keeps an original bug: its Y and Z rows read the wrong momentum components. |
| `Pack/RPUtility/RP_DEBUG_STUB_2.cpp` | `master` | 2/2, linked. Release-stubbed debug base class (derives `RP_DEBUG_STUB_1`). |
| `Pack/RPUtility/RPUtlDebugStub3.cpp` | `master` | 1/1, linked. Release-stubbed class with only a virtual destructor; `RP_DEBUG_STUB_3` is a placeholder name. Boxing embeds it. |
| `Pack/RPUtility/RPUtlGameResourceMgr.cpp` | `master` | 5/5, linked. Singleton holding a sport scene's archives. |
| `Pack/RPUtility/RPUtlResourceManager.cpp` | `master` | 8/8, linked. Near twin of the above without the debug base. Baseball uses it. |
| `Pack/RPUtility/RPUtlModelDebug.cpp` | `master` | 8/8, linked. Model wrapper loading through `RPUtlResourceManager`. |
| `Pack/RPUtility/RPUtlDirMath.cpp` | `master` | 13/14; still `NonMatching`. Basis (`RPUtlDir`) and matrix helpers plus constant globals. `Hermite` differs in register allocation. |
| `Pack/RPUtility/RPUtlModel.cpp` | `master` | 6/6, linked. Model with a position, an `RPUtlDir` orientation and a scale. |
| `Pack/RPUtility/RPUtlKokeshi.cpp` | `master` | 7/7, linked. `RPSysKokeshi` subclass with bounding info and reverse-culling helpers. |
| `Pack/RPUtility/RPUtl_801C4828.cpp` | `master` | 7/7, linked. `RP_DEBUG_STUB_4` (stubbed Bowling singleton). `RP_DEBUG_STUB_5` turned out to be `RPUtlBaseSequence` (2026-12-22). |
| `Pack/RPUtility/RPUtlDebugStub1.cpp` | `master` | 11/11, linked. `RP_DEBUG_STUB_6`: stubbed objects kept in an all-objects list and an active list. |
| `Pack/RPUtility/RPUtlDebugStub2.cpp` | `master` | 13/13, linked. `RP_DEBUG_STUB_7`: Boxing debug manager that drives the `RP_DEBUG_STUB_6` lists. |
| `Pack/RPUtility/RPUtlBaseSequence.cpp` | `master` | 11/11, linked. State-driven base class; states call owner member functions through pointers to members. |
| `Pack/RPUtility/RPUtlRand.cpp` | `master` | Data only, linked. LCG and LFSR state that Tennis advances inline. |
| `Pack/RPUtility/RPUtl_801C4704.cpp` | `master` | 5/5, linked. `RPUtlLytAnmSocket`: host I/O socket that rewinds a layout animation. |
| `Pack/RPUtility/RPUtlViewClipper.cpp` | `master` | 4/4, linked. Incremental sphere-versus-frustum test for Baseball. |
| `Pack/RPUtility/RPUtlObject.cpp` | `master` | 21/21, linked. Priority-sorted object list with per-frame hooks, used by Baseball. |
| `Pack/RPUtility/RPUtl_801C0D90.cpp` | `master` | 11/11, linked. `RPUtlRigidCollider`, a rigid body with collision spheres. |
| `Pack/RPUtility/RPUtlMath.cpp` | `master` | 15/21, not linked. Vector, matrix and random helpers. |
| `Pack/RPUtility/RPUtlMapData.cpp` | `master` | 4/4, linked. Relocatable map file with objects, paths and points. |
| `Pack/RPUtility/RPUtlLyt.cpp` | `master` | 30/30, linked. Layout object with an animation table (`RPUtlLytAnm`) and a pane table. |
| `Pack/RPUtility/RPUtl_801C3250.cpp`, `RPUtl_801C3374.cpp`, `RPUtlLytBase.cpp`, `RPUtlLytFrameBase.cpp` | `master` | All matched and linked (2026-12-21). The old `RPUtlLytBase` split was four files: its `.sdata2` constant pool starts over three times. Debug draw, easing, color, frustum and clip helpers with unknown owners, mostly `extern "C"`; `RPUtlLytBase.cpp` keeps an empty static initializer; `RPUtlLytFrameBase` has its own header now. |
| `Pack/RPUtility/RPUtlLytFrameCursor.cpp` | `master` | 12/13, not linked. Cursor that moves between three screen targets. `SetTarget` (was `fn_801C8A08`) is at 91.1%. |
| `Pack/RPUtility/RPUtl_801BFEA8.cpp` | `master` | 5/7, not linked. `RPUtlCollider` with KCL collision. `Collide` is at 97.6% (float colouring), `TestPrism` at 94.6%. |
| `Pack/RPUtility/RPUtlLytFrameCursorCircle.cpp` | `master` | 9/10, not linked. Was `RPUtl_801C9E7C`. One-pane sibling of the frame cursor (`cCursorCircle.arc`). `SetTarget` is at 91.0%, the same difference as the cursor's. |
| `Pack/RPUtility/RPUtlDohGraphSun.cpp` | `master` | 7/9, not linked. Sun billboard and lens flare for Baseball and Golf. `Calc` 99.9% and `Draw` 98.8%, registers only. |
| `Pack/RPUtility/RPUtl_801CB500.cpp` | `master` | 18/18, linked. `RPUtlLytButton` (guessed name): a pane with 8 animations. |
| `Pack/RPUtility/RPUtl_801CBB98.cpp` | `master` | 2/3, not linked. Oriented box helpers; `fn_801CBB98` is at 62.5% (float registers). |
| `Pack/RPUtility/RPUtlLoadSaveDataScene.cpp` | `master` | 40/40, linked. Save-data scene state machine on `RPSysScene`. |
| `Pack/RPUtility/RPUtlCollisionModel.cpp` | `master` | 0/3, not linked. KCL model; `Init` 99.6%, `TestPrism` 98.6%, `CheckSphere` 93.0%. |
| `Pack/RPUtility/RPUtlCollisionChecker.cpp` | `master` | 10/10, linked. KCL shape checker that Tennis creates. |
| `Pack/RPUtility/RPUtl_801C67B8.cpp` | `master` | 3/5, not linked. Accelerometer history for Bowling and Boxing; `fn_801C6B64` scores 100.0% but one register pair is swapped, `fn_801C67B8` 97.1%. |
| `Pack/RPUtility/RPUtl_801C72E8.cpp`, `RPUtl_801C734C.cpp` | `master` | 1/1 and 2/2, linked. Boxing history setup and a value smoother. |
| `Pack/RPUtility/RPUtl_801C73B0.cpp` | `master` | 20/21, not linked. `RPUtlMotionRecorder` for Tennis; `Advance` is at 97.9%. |
| `Pack/RPSports/RPSportsCommon/RPSportsAppMiiManager.cpp`, `RPSysKokeshiHead.cpp`, `RPSportsBodyManager.cpp`, `RPSports_801CE7F8.cpp` (`RPSportsChallengeLyt`), `RPSportsNWC24Manager.cpp`, `RPSportsStaticMem.cpp`, `RPSportsMenuBgModel.cpp`, `RPPartyMenuBgModel.cpp`, `RPSysBootScene.cpp`, `RPSports_801CDD90.cpp` | `master` | All functions match, all linked (2026-12-20). |
| `Pack/RPSports/RPSportsCommon/RPSports_801CCB70.cpp` | `master` | 13/14, not linked. `RPSportsPlayerIntroLyt`; `Calc` 98.8%, registers only. |
| `Pack/RPSports/RPSportsCommon/RPSports_801CD384.cpp` | `master` | 5/5, linked (2026-12-21). `RPSportsRecordLyt`. |
| `Pack/RPSports/RPSportsCommon/RPSportsKokeshiLyt.cpp` | `master` | 7/8, not linked. Bowling and Golf scorecard (`BwgGlfScorecard_00.brlyt`). `Calc` 98.0%, registers. |
| `Pack/RPSports/RPSportsCommon/RPSportsKokeshiLytDebug.cpp` | `master` | 1/1, not linked: the original's vtable is stripped. |
| `Pack/RPSports/RPSportsCommon/RPSportsButtonA.cpp` | `master` | 4 functions match (`Open`, `Close`, `IsWait`, `IsClosed`), not linked. |
| `Pack/RPUtility/RPUtlSimpleShadow.cpp` | `master` | 4/4, linked. Blob shadow drawn as a translucent textured quad. Named `RPGrpRenderer::sViewMtx`, the current view matrix. Tennis uses it. |
| `Pack/RPGraphics/RPGrpTexture.cpp` | `master` | Upstream unit, now 4/4 and linked. The by-name constructor matched once the `ResFile` was a named local: `ResFile file = mgr->GetData<Type_ResFile>(handle);` then `file.GetResTex(pName)`. |
| `Pack/RPGraphics/RPGrpShadowTexture.cpp` | `master` | Upstream unit, now 3/3 and linked. `Replace`'s buffer must not be a multiple of 8 bytes, or MWCC 8-aligns it. 255 is a guess; 257 and 260 also match. |
| `Pack/RPGraphics/RPGrpModelResManager.cpp` | `master` | Upstream unit, now 14/14 and linked. Upstream's source called `GetResAnmShp` in three places where the original calls `GetResAnmScn`, and looped with a `u32` where the original passes `int`. objdiff still scored those functions 100%, but the linker pulled in the wrong `ResFile` overloads. `CreateData`'s free-slot search checks `type == Type_None` in `while (handle > 0 && mpResList[--handle].type != Type_None)`. |
| `Pack/RPSports/RPBowScene/RPBowMotionBlur.cpp` | `master` | Upstream unit, now 6/6 and linked. Needed the `RPBowDebugObject` intermediate base and `extern "C"` on `fn_801C3490`. |
| `Pack/RPSystem/RP_80186D30.cpp` | `master` | 3/3, linked. Was `RP_80186E40.cpp`. Holds `RPSysScene::drawTimeStamp` (moved out of `RPSysLoadScene`), an unreferenced `EGG::Vector3f lbl_804A3DB0[4]`, its static init and array destructor. On its own the array was dropped at link time; with `drawTimeStamp` in the same object it links. |
| `Pack/RPSystem/RPSysLoadScene.cpp` | `master` | Upstream unit, now 11/11 and linked once `drawTimeStamp` moved to the next unit (see below). |
| `Pack/RPSystem/RPSysTagParms.cpp` | `master` | Upstream unit, now linked. `RPSysTagParameters::add` and the `RPSysTagParm` accessors are inline in the header; `RPSysTagParm::read/write/dump` are defined at the end of the `.cpp`. |
| `Pack/RPUtility/RPSportsUtlModel.cpp` | `master` | 21/21, linked. Renamed from `RPSportsUtlModel_unsplit.cpp`. Model with a position, two unknown vectors, an X/Y/Z basis, a uniform scale and an `RPGrpModel*`, behind virtual getters and setters. Bases: `RP_DEBUG_STUB_1`, `IRPSysHostIOSocket`, `IRPGrpDrawObject`. |
| `Pack/RPUtility/RPSportsUtlModelRigid.cpp` | `master` | 98.8%, not linked. Merged with the old `RPUtl_801C4B7C` split, which belongs to the same source file. Left: the `Collide` loop entry (98.2%) and `GetSpinVelocity` (83.0%, scheduling only). The `.sdata2` order is right now. |
| `Pack/RPSystem/RPSysFontManager.cpp` | `master` | Upstream unit, now 5/5 and linked. `LoadResFont` is inline-only (no symbol in the original) and assigns `mpResFontData[idx]` directly from `GetFileFromArchive`. |
| `Pack/RPSports/RPBowScene/RPBowTrajectoryGuide.cpp` | `master` | Upstream unit, now 8/8 and linked. Needed the `RPBowDebugObject` base, the slot 0x14 stub and the split fix. |

### Matching tips learned

- MWCC puts the vtable pointer where the class declares it relative to data members. If the original has it after the members, declare the data members before the first virtual function.
- Weak template function order in `.text` depends on which members are defined inside the class body and which out of line. Try the combinations when only the order is off.
- A small inline helper (like `getIndex`) can fix register allocation differences that no rewrite of the expression fixes.
- This build uses `-inline deferred`, so MWCC emits functions in **reverse** source order. Write the .cpp bottom-up from the DOL order.
- A backward fill loop (`subic.` counter, store, pointer decrement) came from `int i = N - 1; do { a[i] = 0; } while (--i >= 0);`. A plain `for` loop over 5 entries unrolls instead.
- An inline constructor that needs a header which would create an include cycle can be defined `inline` in the .cpp, above its first use.
- A zero-initialized global that sits in `.sdata` (not `.sbss`) needs `#pragma explicit_zero_data on`.
- A "file-local" object can be read by other units. If the link fails with an undefined symbol from an `_unsplit` object, make it a real global.
- MWCC folds a literal `x - 0.0f` away. To keep a real subtraction of zero, put the zero in a local variable or pass it into an inline helper.
- A temporary local (a conjugate quaternion, a `VEC3` built with the 3-argument constructor) can add stack slots or `frsp`. Writing the fields one by one, or inlining the expression, often removes them.
- Order matters: assignment chains (`a = b = 1.0f`), which local is declared first and whether a factor like `step * mInvMass` gets its own variable all change the emitted code.
- Reusing a parameter as a temporary (`restitution = -dot * (1 + restitution)`) can match the original's register choice.
- [kiwi515/ogws_info](https://github.com/kiwi515/ogws_info)'s map has no names for the RPUtility units done so far, only `FUN_` addresses.
- Tools for one unit: `ninja build\RSPE01_01\src\<path>.o`, then `build\tools\dtk.exe elf disasm` on both that object and `build/RSPE01_01/obj/<path>.o`, and `build\tools\objdiff-cli.exe report generate` for per-function scores.
- After renaming symbols in `symbols.txt`, the next `ninja` re-splits (a few seconds). `dtk dol diff config/RSPE01_01/config.yml build/RSPE01_01/main.elf` names the first misplaced symbol when the SHA-1 fails.
- A derived destructor with two `beq` in a row (a second `this` check before the base destructor call) comes from an intermediate base class with an inline destructor.
- To get a template member as a normal global function in source order, declare it in the class without a body, give the generic body out of line in the header, and define an explicit specialization (`template <>`) in the .cpp.
- Float-to-int comparisons: storing the old value as `s32 prev = sFrame;` before `sFrame += step;` matched where an `f32` local did not.
- A `switch` whose compare tree starts at the middle value may need an empty `case 0: break;` to get the same tree.
- A struct copy that stores the first word early with `stwu` matched when the first member was a nested 4-byte struct.
- When only the order of `.sdata2` constants differs, move a subexpression into a local (for example `f32 halfFovy = 0.5f * fovy;` before an inline call).
- Float constants are pooled in the order the functions are generated, which is reverse source order. If a constant must come first but no emitted function uses it first, the original likely had a function the linker stripped. Add one at the end of the file (see `RPUtl_801C0D90.cpp`).
- Out-of-line helpers that the original calls with `bl` but that MWCC would inline (such as `RPUtlMath::Sub`) can be kept out of line with `DECOMP_DONT_INLINE` on the declaration.
- When an inline helper reads a member pointer once and uses it several times (for example rewinding an `RPSysLytAnmObj`), copy the pointer into a local inside the inline. Otherwise MWCC reloads it after every store.
- When a field-by-field copy reloads the base pointer between groups of stores, each group was probably one inline call (see `CopyVec` and `RPUtlCollider::SetPos`).
- Release builds turn unused parameters into errors (`-w err`). Comment out the names of a stubbed function's parameters.
- A `static const` member that the original loads with `lbz`/`lwz` from `.sdata2` was defined after the functions that use it. Defined above them, MWCC folds it into an immediate.
- If the original reloads a member in an `else` branch that the `if` test already loaded, try inline helper functions that take the member by reference.
- objdiff ignores which function a `bl` targets. A unit can score 100% and still fail the SHA-1 check, because the linker keeps a different overload. Compare the called symbols with `grep -o "bl [^ ]*"` on both disassemblies.
- MWCC 8-aligns a local `char` array whose size is a multiple of 8. If the original's buffer sits 4 bytes lower, try a size like 255.
- MWCC appends a class's new virtual functions after **all** base-class vtable groups, not after the primary group. A vtable whose own entries follow the last base's entries is still an ordinary single class.
- Dead stack stores of identity vectors in a constructor (`RPSportsUtlModel`) came from a local array, `VEC3 axes[3] = {VEC3(1, 0, 0), ...}`, copied into the members. Separate temporaries or locals put them in the wrong stack slots.
- A one-load scheduling difference in a clamp matched once the clamp went through an inline helper: `Max(0.001f, mScale)` with `a > b ? a : b`.
- A getter that the original calls with `bl` but that is defined above its caller needs `DECOMP_DONT_INLINE`, even when it is a plain non-inline member.

## Lessons from upstream

- [doldecomp/ogws#182](https://github.com/doldecomp/ogws/pull/182), a whole-Tennis PR at 171/1,045 functions, was closed unmerged on 13 Dec 2026. The review flagged:
  - The scope was too big.
  - Fakematches: raw pointer offsets where a struct belongs.
  - Unsupported names.
  - Heavy `extern`s into the unfinished RPUtility and RPSportsCommon.

  Work bottom-up.
- [doldecomp/ogws#176](https://github.com/doldecomp/ogws/pull/176) (open) touches `RPBowManagerContext`. Check it before working on Bowling.
- **Upstream re-split everything on 2026-12-19** ([doldecomp/ogws#183](https://github.com/doldecomp/ogws/pull/183), "split it all (rev 1)", by kiwi515). Upstream now has 1,115 units against our 854; RP Utility plus RP Sports Common went from 72 units to 124. Bowling was renamed throughout (`RPBowActiveBall` is `RPBowBallModel`, `RPBowTrajectoryGuide` is `RPBowThrowLine`, and so on), `bowling.h` became about 45 per-class headers, and upstream's Bowling code dropped to 0.1% matched. A plain merge conflicts in `splits.txt`, `symbols.txt`, `configure.py`, the Bowling sources and a few RPGraphics, RPKernel and EGG files. Taking upstream's work means porting our matched functions onto its unit layout and names. **Done on 2026-12-21:** `master` is now on upstream's layout and contains `upstream/master` and `kiwi515/master` (see the plan's Progress section). Unit names in older session-log entries and in the unit table may be the old ones; `.sync/port_unit_map.csv` maps old units to new.
- `configure.py` has `Equivalent` objects, which link only with `--non-matching`. They let functionally correct code that doesn't match yet build with `--non-matching`.

## References

- [kiwi515/ogws_info](https://github.com/kiwi515/ogws_info) has RP engine headers and US Rev 1 symbol maps for Ghidra (`.map`) and Dolphin (`.dmap`).
  Frozen since 4 Nov 2022. The archive.org copy of it is identical (same commit `bcf62e22`).

## Open follow-ups

### To review (2026-12-23)

These match, but a person should look at them. None is urgent.

- Guessed stand-ins for functions that the linker stripped: `RPGolWindStripped`, `RPGolMath2Stripped`, `RPUtlDirMathStripped`, `RPBsbBallStripped`, `RPBsbCtrlStripped`, `RPBsbBatterStripped`, `RPBsbCamera::CalcFocus`, four functions in `eggDrawHelper.cpp`, `Projection::getDistance` and `searchString`.
- Guessed names: `RPGrpModel::GetWorldMtxPtr`, `EGG::IScnProcBase`, many names in the GX, VI and Bluetooth sources. The sources mark them.
- `RPBoxStateMgr`: the members are public, because `IsAction` only matches when it reads `mState` directly.
- `RPSportsPlayerSelectScene::StartHandSelect` has overwritten stores. `RPBoxObjManager` has `if (false)` and a warning pragma. `RPBoxBoxer` has two empty `if` statements. `MapRange` in `RPGolClubManager` has a redundant assignment.
- `hidd_conn.c` uses `#pragma dont_inline` for one function.
- `RPBoxBoxer`: `SetBlendRatio` must be inline for `RPBoxLeg`, but then it is in the wrong place in `RPBoxBoxer`.

- Two units of the file system library (`pf_entry_iterator`, `pf_cp932`) match only with compiler GC/3.0a5, their neighbour `pf_path` needs 3.0a5.2.
- `NWC24MsgCommit` has a second `LoopBackEnable` entry and an odd string that are only there for the data.
- `EGG::CoreController::getNthDevType` has no known caller. It gives the original function order.
- Guessed helpers: `IsHideMapView` (`RPGolDrawManager`), `CheckDefeatChampion` (`RPTnsSequenceVs`), two in `RPBoxLifeRing`. Guessed names: `__CNTErrorMap`, `AXFX_BUS_DPL2`.
- `eggFrustum.h`: two agents found the same missing assertion in `SetCanvasMode`. Its line number is unknown.
- `tools/unit_check.py`: unused weak copies keep all references at zero. No link has proved this yet; `RPSportsNunchukCheckScene` or `RPSportsWipeText3D` will.

Accepted by the owner, but guesses. Each has a line that does nothing and is needed for the match:

- `RPSportsPhysicalGraph::MergeMonths` (a zero store), `RPBoxField::Rope::Calc` (a second clear of the last force), `RPBowScene::OnReset` (a store that is overwritten at once), `RPGolCameraPlace::Start` (two copies of a pointer in `IsEndDangerAttr`).
- `WPADHIDParser`: some masks in `__joinMasked` and `__joinMaskedS16` have no effect on the value. Six functions need them.

Waiting for the owner. These match only with a form that is not natural source, so they are not in the source:

- `RPSportsText3DScore::Calc` (links `RPSportsWipeText3D`, 19.7 KB): a dead store in the guessed inline `SetNumbers(i, j)`: `mpDigit[i][j * DIGIT_MAX + 2] = NULL;` right before the real store of `pTens`. Writing the real store twice also works. With it the function matches and `match.py unit` says SAFE.
- `DBInitInterrupts`: accepted on 2026-12-24 with `#pragma optimization_level 0` around the function, and `DebuggerDriver` is linked. No natural form is known.
- `RPTnsMiiManager::LoadResourceTraining`: accepted on 2026-12-24 with the unused local `int player = mpPlayerDatas[i]->GetPlayer();`, and `RPTnsMiiManager` is linked.

Added in round 8 (2026-12-24):

- `RPTnsTarget`: `LoadColorAnm`, `RPTnsTargetModel::GetModelAnm`, `RPTnsTargetBoard::GetModel(EModel)` and three locals in `Load` are guesses. They change no instruction. They only make `LoadResource` too big to inline (513, the limit is 512). The `u16 joint` local is the weakest. The material "mato" is looked up and not used, and nobody knows why.
- `RPTnsMiiManager::CreateVs`: the references to the four entries of a pair and their order come from the match.
- `config.yml`: two `add_relocations` entries for the vtable of `TRPSndAudioHandles<16>` in `RPBoxSound::LoadResource`.

Added in round 7 (2026-12-24). Decided by the session while the owner was away:

- `BlendMgr::Calc`: settled. The owner accepted the cast on 2026-12-24. It matches with `static_cast<BlendMgr*>(this)->mpBoxer->unk3CC`, and the cast does nothing in C++. It has a REVIEW comment. This yes is for this function only.
- `fn_80320EFC`: the swing pointer is passed to a debug `sprintf` as a third argument that the format does not use. The original holds the pointer in the register of that argument. It is read as a leftover of the debug text. To undo it, revert `7a7ff671` and `4764ce16`.
- `RPBoxCtrlCpu::Think` reads the two leans in place instead of through the getters used elsewhere in the unit.
- `RPGolKCol::VisitColumn`: the name of the local `childShift` is a guess.
- `RPBoxPosition::CalcMove` reads the frame step a second time after its loop. The original has no second load. The read is inferred from the order and the registers. It is plain code with a comment.
- `fn_80318EB0`: the three Mii databases are held in a local array, `pDBs[MII_SOURCE_NUM]`. The array is a guess.

Added in round 6 (2026-12-24). The owner was away and told the session to decide by its own recommendations; these are the decisions to check:

- `RPSportsText3DScore::Calc`: the owner accepted the store of NULL before the store of the tens model. It is in the source with a REVIEW comment, and `RPSportsWipeText3D` is linked.
- `RPBowBallModel::Draw`: matches with a table of one point and a loop over it (`VEC3 points[] = {VEC3(0, 0, 0)};`). The table is a guess, but it is plain source, so it was kept and the unit is linked. To undo it, revert "Match RPBowBallModel::Draw" and "Link RPBowBallModel".
- `RPUtlRandom::getRandU32(u32)`: settled. Round 6 added a named local as a guess. Round 7 removed it again, and `fn_80318EB0` matches without it.
- The boxing sides are an enum now: `RPBoxSide` in `RPBoxUtl.h`, returned by `GetMainSide()` and the two `GetSide()`. `RPBoxCombination::Add` and `Clear` still take `int`, to keep their symbol names.
- `RPBowCtrl`: `GetStraightRateAt(int idx, f32 frac)` is a guessed split of `GetStraightRate`. Other splits give the same code. The pair `(f32)std::cos(...)` and `sinf(...)` in one call looks odd, but `cosf` for both does not match.
- `ef_animcurve`: `FindKeySectionF32` is a copy of the key search for the F32 function only, with `lo` declared before `exact`. `GetKeyValues` and `GetKeyHead` are guessed getters. About half of the statement orders of the key block match in F32 and Rotate, so the order is not proven.
- The agents of round 6 read one more outside source: `doldecomp/mweppc`, a decompilation of the compiler itself, for how its scheduler works. Nothing was copied from it.

Added in round 5 (2026-12-23, evening):

- **The rule about other projects.** The brief for agents says "do not search the web for this game's source or for library sources" (`tools/workflow/brief.md`). Round 5 used this rule instead, in `.sync/round5.md` only: public matching-decompilation projects are allowed as a lead, leaked source and game files never. The owner has not confirmed this. The commits that use such a form name the project. If the old rule should hold, revert `b62fd2d0`, `e2a73af8` and `157d4de4`, the `eggModelBoundingInfo` commits `a1c81ca7` and `46083bec`, and the `ef_animcurve` commits `defc2b67` and `10d5f9e0`. If the new rule holds, change the brief.
- `ef_disc` and `ef_cylinder`: the second random draw is written out with a local seed (`GetSeed`, the step, `Srand`, `SeedToFloat`), as in Forecast. No line does nothing, but the original wording is unknown.
- `__strtold` now follows the MSL source form as Forecast has it. `SHRT_MIN` in `include/MSL/limits.h` was -32767 and is -32768 now. Check the other minimum values in that header.
- `Window::DrawFrame`: the top-left corner is written out in the function instead of calling `GetLTTexCoord`, as in Forecast.
- `EGG::ModelBoundingInfo`: `rotateAABB` is a static inline file function now (form from Wii Play's `calcAABB`).
- `RPGrpModelRfl`: `spDrawModel` is a static of `DrawGX`. Its symbol is `lbl_804BF638` with `scope:local`: check the name.
- `RPTnsPole`: `GetRule` and `GetBallPos` are guessed names for getters that return a named local. The originals may be class getters with a stripped assertion.
- `RPBowField`: `RPBowFieldModel` is a guessed struct. The members are `mSlotModels[2][4]`, `mModels[4]` and `mBumperModels[2][2]`, and the `setModels` parameter names are guesses. `bowling.h` still has the old layout.
- `ef_animcurve`: `const u8& interp` in `InterpolateU8` and `const int& rangeSize` in the U8 function come from Wii Play and are marked REVIEW in the source.

Added later on 2026-12-23:

- `RPSportsStrapArchive.cpp`: the file name is a guess. Its data comes from the owner's disc at build time.
- `RPBowCamera`: `SWING(i)` casts the curves to const, one angle is used only for the cosine, and only two of four blends use the `Lerp` inline. The curve sizes are arrays with one element. The unit uses the Boxing compiler flags.
- `RPBoxBoxer`: the helpers `ApproachValue` and `GetStepRate`. A similar line just above does not match through them. `GetSideFlag` and `GetCollider` are guessed names.
- `fn_801C38B8`: x comes before the text. The order of the other parameters is a guess.
- `RPBoxGlove`: `RPBoxGloveStripped` stands for a stripped function. `EHitStrength`, `EKind` and `GetKind` are guessed names.
- `RPBoxMain::CalcMatch` has an unused `GetSound()` call. `RPBoxPosition::CalcMove` does not match yet.
- `scanf` reads the size once through an inline and once directly.
- `RPUtlRigid`: the helper name `AddScaled` is a guess.
- `WPAD.c`: `_wpadUnusedBss` (0x48 bytes) stands for data that nothing uses.
- `ef_animcurve`: `GetFrame` and `GetFrameInt` stand for stripped functions. The order of the locals in the U8 and F32 functions comes from the search.
- Guessed getter names: `GetKokeshi` (four Bowling classes), `GetMiiNum` (`RPSportsPlayerSelectMgr`), `IsFreePunch` (`RPBoxArm`).
- Guessed names from the evening: `GetCondition`, `ScaleSpeed` and `GetPush` (`RPBoxBoxer`), `GetLean` (`RPBoxWeave`), `CalcFade` (`RPBoxLifeRing`), `GetSpeedScale` and `GetReach` without an argument (`RPBoxCtrlCpu`), `calcQuadScale` (`eggDrawPathDOF`), the pointer locals in both reverb callbacks.
- `RPBoxCameraNormal::CalcFollow` multiplies an unused curve by a zero local. The original does the multiplication too.
- `ef_animcurve`: `const f32& ratio` is valid, but the original wording is unknown.
- `RPGrpDrawPathManager`: the members are public for `RPBoxGlove`. `804BF978` is a static member of `RPBoxSandbag`.

### Collected before 2026-12-23

Many of these are solved since. [What is left](#what-is-left) shows which units are still open; use the notes below for what was already tried.

Collected on 2026-12-22. Line counts are differing lines in `match.py diff`.

- Three copies of the state machine template (RPSportsStateMachine.h, RPSportsMgrStateMachine.h, RPSportsFrameStateMachine.h) differ only in member declaration order. Look for the original cause and merge them.
- Near-misses: RPSportsPlayer::SetTrainingMedal (28 lines, saved registers), RPSportsScore::Compare (91 lines).
- RPPartyPackTitleScene.h: UserDraw rename is untested (no source yet).
- RPSportsWipeText3D near-misses (all 96-99.9%): Slide::Reset, Slide::CalcModel, Text3D::GetScale, Score constructor, Score::Calc; then its data sections (.sdata2 order, lbl_804C2044..47 merge, 0x14 bytes after the jump table).
- Habit conflict: does a vptr go first or last when members are declared before the first virtual? The two notes in docs/matching.md disagree.
- Near-misses: RPSportsLytTrainingRanking Load and Item::Update (1 register), RPSportsLytTrainingResult::EnterMedal (r30/r31 swap; last blocker for that unit).
- Fakematch marked in RPSportsTrainingMenuScene CalcSlideIn/CalcSlideOut (dead int-to-float assignment). Find the real source.
- Near-misses: RPSportsRimoconEntryMgr::Calc (99.93%, one register), RPSysNunchukCheckScene::UpdateStart (98.87%, registers), RPSportsKokeshiMgr::CalcMtx (80.6%). Each is the last function in its unit.
- RPSportsPlayerSelectMgr::PlaceMiis (20 lines, r27/r29 swap), RPSysPlayerSelectScene::StartHandSelect (12 lines, MWCC folds equal branches). Each is the last function in its unit.
- RPSportsPTMenuBgModel::LoadResource() most likely takes an unused EGG::Archive*.
- RPSysPauseMenu::createLayout (99.55%): two loops step their pointers in a different order. Last function in its unit.
- RPSndAudioMgr is 47/47 but doesn't link: the getFanfareLength strings must come before the setCameraCount strings.
- Near-misses: RPSysHomeMenuMgr BanIcon::draw (20 lines), RPUtlDohGraphSun::Draw (17-22 lines), RPUtlRigid collideVelocity (36) and collide (155), RPUtlKCol CheckSphere (18) and TestPrism (180), RPUtlModelRigid Collide (21) and GetSpinVelocity (8).
- Every new source for the Tns, Gol, GolCourseSelect, Bsb, Box, PlayerSelect, NunchukCheck and TrainingMenu scenes must define the scene's destructor. NunchukCheck: the symbol is scope:weak in symbols.txt but ours is global; check when flipping it.
- RPSysSceneCreatorStripped() in RPSysSceneCreator.cpp is an invented stand-in for a stripped function (marked in the file).
- Near-misses: RPSportsLytSkillGraph::Open (28 lines, registers; its .data/.sdata2 also differ), RPSportsPhysicalGraph::MergeMonths (4 lines, scheduling) and CalcMonth (70 lines).
- RPSysSystem keeps the string "gameConfig.ini" with DECOMP_FORCEACTIVE; its real source is unknown. isStable and checkPauseStart (RPSysPauseMgr) are guessed names.
- src/Pack/RPGraphics/RPGrpModelMisc.cpp duplicates code that belongs to RPGrpModelManager. It has no split; its configure.py entry can probably go.
- RPUtlMotionKeyBuffer (RPUtlReplay.cpp) has the same shape as RPGrpModelRecorder<T>; they may be one shared template.
- Possible fakematch in RPBowDirector fn_8032F514: a dead `f32 y` computation in the showDebugB branch. A removed debug text call is the guess.
- `RPSportsLytVsPlayer::SetLevel` near-miss (6 instructions, registers).
- Deferred by the owner: `RPBowLytCountNagitaoshi::Calc`, `RPBowField::Draw`, `RPBowBallModel::Draw`, `RPSportsLytBwgGlfScorecard::Calc`.
- Retype needed: RPBowThrowLine::mIsVisible to bool (RPBowSequenceStandard has a cast for it).
- include/Pack/RPSports/RPBowScene/bowling.h is included by no source file, so its edits are never compiled. Consider removing it.
- Still one function short after the Bowling round: RPBowSequenceStandard fn_8032BA7C (7 lines), RPBowSequenceChallenge fn_80344650 (4 lines), RPBowCamera fn_8031A0E0 (110 lines).
- RPBowKCol fn_803349E0: 150 lines, float registers only; about 300 variants tried.
- RPUtlVec: LerpBasis 156 lines, SlerpMtx 18 lines, .sdata2 order differs.
- Quick win: RPUtlKCol CheckSphere matches once CheckSphere and TestPrism in RPUtlCollisionModel.h are const methods (rename both symbols). TestPrism stays unmatched.
- RPBowPlayer 17/18: reset, 18 lines (the original sets r3 and r4 for setAnimation before the branch that picks r5). Link blockers: THROW_FRAMES must fall between -1.0f and 1.0f/180.0f in .sdata2; TRPSndObject (shared header) needs its full virtual list because RPBowSoundObject's vtable is in this unit.
- RPBowObjManager 15/17: fn_80318EB0 34 lines (r16/r17 swapped), fn_80316C7C 300 lines (saved registers in the four Mii loops, data address naming).
- fn_8031F28C's second argument is f32 time; some units still declare it as int.
- RPBowLaneChallenge 9/10: fn_803415D8, 6 lines (the original loads field_74 before field_78; about 85 variants).
- RPBowLane: fn_80323F30 13 lines.
- RPBowScene 42/44: OnReset 10 lines (mode in r0 instead of r3; testing mode 1 in the else branch fixes the register but adds 2 instructions, and scores lower), OnUserDraw 6 lines (scheduling).
- Shared code: AccHistory needs a header (copied in RPUtlAccComplementer, RPUtl_801C72A0, RPBowAccAnalyzer); fn_801C67B8 arguments are probably (history, f32, f32, int); eggAudio3DMgr.h needs a camera count getter (0x850); RPUtlLytAnmSocket (4 bytes) should be split from RPUtlLayoutSimpleAnm; RPGrpDrawPathLightMap needs a texture manager getter.
- RPBowCtrl 7/10: fn_8032212C 50 lines and fn_80320EFC 348 lines (registers only; the inlined GetStraightRate and GetSpeedValue put index and table in the wrong registers), fn_80321FB0 26 lines (the original steps two row pointers). Notes in the source.
- RPBowLane::fn_80324DD0 most likely takes its VEC3 by value (RPBowNPC and RPBowCtrl use local by-value helpers for it).

### Tennis (first round, 2026-12-22)

- RPTnsSequenceVs 8/10: Result::Calc (58 lines) and UpdateSkill (68 lines), registers only.
- RPTnsPole 22/24: CheckGoal (4 lines; the original allocates the stack frame first and stores pos.z last, about 45 variants) and CollideBall (26 lines, registers only, about 60 variants).
- RPTnsMiiManager 16/19: CreateVs (263 lines; only the loop that fills the CPU pairs differs, best form uses `even += 2, num += 2` counters and a local `odd`, 173 lines), GetNextCpu (37 instructions, load and store order), LoadResourceTraining (9 instructions, registers).
- RPTnsAvatarBase::unk8 is an `RPTnsRacket*`. RPTnsAvatar casts it in GetRacket(); retype the member.
- RPSndActor2D in RPBowSequenceActor.h could become TRPSndActor2D<4, 4>. The Baseball copies at 0x80254BD8-0x802564AC have nearly the same sizes, so the template probably matches them too.
- RPTnsLytBase::OnDebugDraw(u32) is really the pause event; OnPause would be a better name. RPTnsLytBase.cpp is a guessed file name.
- RPTnsObjManager.cpp still declares Audience, Wall, Target and DemoCameraCtrl locally, and RPTnsPlayerMoveWalkBase.cpp has a local RPTnsSwingView. Replace them with the real headers.
- RPTnsRuleNeraiuchi 7/8: Calc, 6 instructions (the RPSndAudioMgr instance in the last block is in r29, the original uses r28; about 45 variants).
- RPTnsRuleMatch 10/11: AddPoint, 8 instructions (`setNum` and the loop pointer swap r4 and r5). Not tried yet: a const getter for `RPTnsConfig::unkC` or `mGameNum`; const getters fixed the sequences.
- Names to check: RPTnsBall::EState_Practice (4) looks like "already counted", and in RPTnsLytVsScore the names for score values 4 and 5 look swapped (the match rule shows 5 when a game is won).
- The rule sources have local views of RPTnsWall, RPTnsTarget and RPTnsCtrlCpuTrainer, marked TODO.
- RPTnsPlayer 100/101: RemoveBall has the right size, but the queue pointer and the end/tail pointer swap r5 and r6 (60 instructions, about 45 variants). The code is `RPTnsQueue::Remove`.
- RPTnsPlayerManager (23 functions, 3,944 bytes) is not started.
- RPTnsBall 33/34: CollideBall (13-16 lines; the original keeps `&mpManager->mDiameter` and `&mDiameterSq` in registers, ours folds them), and the `.data` order (`__vt__17RPTnsBallRecorder` must follow `__vt__9RPTnsBall`).
- RPTnsSwing 16/17: IsHit (9 instructions; f1 and f3 swapped, `mAngle` should load last, over 40 variants).
- RPTnsCtrlCpuTrainer 10/11: StateToss (6 instructions). Next idea, not run: `high = toss; high += 0.15f;` with `toss` or `min` declared first.
- To review: `RPTnsCtrlCpu::RandomRare` and `RPTnsCtrlCpuTrainer::RandomRate` are invented stand-ins for stripped functions (they explain unused constants in `.sdata2`). RPTnsCtrlCpu links only with its one.
- RPTnsTarget 25/28: PlaceNext, OnReset and RPTnsTargetBoard::Break, 5 instructions each, all from the inlined RPTnsTargetModel::CalcEffectMtx (r28 and r29 swapped, about 25 variants).
- RPTnsWall 17/26, a first draft with no variants tried yet. Quickest: the block constructor (assign `mpOwner = NULL` in the body) and GetCell (`fmuls` operand order), then the colour blend shared by DrawFixed and DrawFlying. The weak function order is also wrong. It needs a real header for RPUtlCollisionBox (`fn_801CBE70`, `fn_801CBB98`, `fn_801CBE74`).
- RPTnsCameraGameSet 6/7: OnEnter, 24 lines (the mirror block). Not tried: an inline reflect helper.
- RPTnsCameraManager (0/8) and RPTnsDemoCameraCtrl (0/8) have no source yet. Every camera header they need exists. The manager creates Normal, Select, Place, Replay, Intro, Result, Demo, GameSet in that order; 0x40/0x44/0x48 are the slide offset, its target and its speed; CalcView needs a setter for `Frustum::mOffset.x`. DemoCameraCtrl holds four 8-byte objects at 0x8 (`{int channel; parent*}`), flags 0x18 (1 demo, 2 control, 4 active), yaw 0x1C, pitch 0x20 and their speeds.
- RPTnsServerIcon2D 15/18, RPTnsMiss2D 15/18 and RPTnsAudience 20/23: the manager constructor, the pool's FreeAll and the list constructor. The original calls these helpers and ours inlines them. `#pragma inline_max_size(N)` makes them match, but see Open decisions. Next idea: define each manager's destructor inside its class, as RPTnsPole does.
- RPTnsReplay 3/4: ApplyKey, 16 lines (the original copies the effect position one load and store at a time through f0; about 28 forms).

## Open decisions

- [ ] Is there a general rule for lines that do nothing but are needed for a match? So far the owner decides each case.
- [x] May a unit be marked `Matching` with `#pragma inline_max_size(N)`? Not needed any more: no unit uses it since 2026-12-24. `tools/mwcc_trace.py --inline` prints the sizes that decide.
- [x] Which disc revision does the owner have? US Rev 1, confirmed by header and hash on 2026-12-16.
- [ ] Should matches ever go back upstream? If yes, follow upstream's style and LLM rules from the start.
- [x] Where does the native port live? In a separate repository, later (decided 2026-12-21). This one stays the matching decompilation.

## Session log

Newest first. One entry per working session: what changed, what's next.

- **2026-12-24 (round 8: complete)**
  - Matched code went from 99.51% to 100%, linked code from 99.01% to 100%. The owner asked for this round. Every landing passed the hash check and the report gate with no function lost.
  - Matched: `RPTnsMiiManager::CreateVs` and `LoadResourceTraining`, `AnimCurveExecuteU8`, `F32` and `Rotate`, `DBInitInterrupts`, and `RPBoxSound::LoadResource` in the report. Linked: `ef_animcurve`, `RPTnsMiiManager`, `DebuggerDriver`, `RPTnsTarget`.
  - The owner accepted the unused local in `LoadResourceTraining` and the pragma for `DBInitInterrupts`, which replaces the decision of round 7. The pragma for `RPTnsTarget` was also accepted, but was not needed.
  - Outside sources: `revvmp/pokemon-rumble-decomp` (MIT) was read for the curves. No code was copied. `ACreTeam/cf-decomp` and `Cuyler36/suitcase` are excluded because their code may come from original source. One file of the first was fetched, its declaration lines were seen, and it was deleted. Nothing from it was used.
  - `DBInitInterrupts` was compiled with every compiler here. The Wii compilers match it from plain source, but then four other functions of the file differ.
  - The daily sync was not run on 2026-12-24. Nothing was run in the game.
  - Next: the owner reviews the guesses under "Added in round 8" and decides about the push.

- **2026-12-24 (round 7: the tracer)**
  - Matched code went from 99.03% to 99.51%, linked code from 94.87% to 99.01%, open functions from 13 to 6. Every landing passed the hash check and the report gate with no function lost. Pushed.
  - New tools, own code: `tools/mwcc_trace.py` (registers, instruction order with `--sched`, the optimizer's log with `--frontend`) and `tools/mwcc_sim.py` (replay of the colouring with another numbering). They run the compiler under the Windows debug API and need no install. Checked on 844 colouring passes and 44,581 scheduler picks, none unexplained.
  - Matched and linked: `RPGolKCol`, `RPBowCtrl`, `RPBoxCtrlCpu`, `RPBowObjManager`, `RPBoxBoxer`, `WPADHIDParser` and `RPBoxPosition`. The decisions to check are under "Added in round 7" in the review section. Closer: `CreateVs` (195 lines to 8) and the U8 curve (24 to 10).
  - The three curves: the scheduler trace shows that timing decides, not statement order. A batch search reported 8 and then 4 lines for U8. Both were false: they dropped instructions. `tools/permute.py` now charges for a wrong instruction count.
  - The usage limit stopped four agents. Their tasks went on with new agents on Opus, as the owner asked. The what-if tool for the scheduler is finished: `tools/mwcc_sched_sim.py`.
  - The owner set the CPU limit to 85% and chose to keep the cast in `BlendMgr::Calc` and to leave `DBInitInterrupts` open.
  - `CreateVs` and the curves are parked. `.sync/filler.py` (git-ignored) searches them when the PC is idle: it starts searches below 68% CPU load and ends them above 85%. Its best bodies are in `.sync/keep`. Check the instruction count before you trust one.
  - The daily sync was not run on 2026-12-24.
  - Nothing was run in the game.
  - Next: the owner decides about `RPTnsTarget` (all 28 functions match, it links only with the inline pragma).

- **2026-12-24 (round 6: the colouring model)**
  - Matched code went from 98.79% to 99.03%, linked code from 94.12% to 94.87%, open functions from 18 to 13. Every landing passed the hash check and the report gate with no function lost. Pushed with round 7.
  - The owner accepted the dead store in `RPSportsText3DScore::Calc`, then left and told the session to decide by its own recommendations. The decisions are listed under "To review (2026-12-23)", "Added in round 6".
  - Lead of the round: the Wii Play decompilation's notes on register colouring and scheduling. Only its notes were read. Its tools were not run.
  - Matched and linked: `RPSportsWipeText3D`, `RPSportsLytBwgGlfScorecard`, `RPBowLytCountNagitaoshi`, `RPBowBallModel`. Matched, unit still open: `RPBoxArm::Calc`.
  - Closer: `fn_80320EFC` (282 differing lines to 10), `fn_80318EB0` (34 to 16), the F32 curve (56 to 14), the Rotate curve (22 to 20).
  - No gain, with the findings in the source comments and in `.sync/notes.md`: `BlendMgr::Calc`, `RPBoxCtrlCpu::Think`, `RPBoxPosition::CalcMove`, `RPGolKCol::VisitColumn`, `getDevConfig`, `DBInitInterrupts`, `RPTnsMiiManager::CreateVs`, the U8 curve. Four batch searches (`tools/permute_batch.py`) found nothing either.
  - The old worktrees were moved to the new history with `git checkout -B t2/<name> master` and rebuilt. `bowctrl` and `trace` are new.
  - **The tracer.** The Wii Play project traces the allocator with a debugger at fixed addresses of `mwcceppc.exe`. An agent checked that our `GC/3.0a5.2` compiler has the same code at those addresses, and that Python can do the same here through the Windows debug API, with nothing to install. An own tool, `tools/mwcc_trace.py`, was started in the worktree `.sync/trace` (branch `t2/trace`). See its state in `.sync/notes.md`.
  - The daily sync was not run on 2026-12-24.
  - Nothing was run in the game.
  - Next: finish and check the tracer, then trace the functions that are closest: `fn_80320EFC` (one pointer in r4 instead of r5), `BlendMgr::Calc`, `fn_80318EB0`, the three curves (only the block that sets up the two keys), `Think`, `CalcMove`, `VisitColumn`.

- **2026-12-23 (round 5: other decompilations as a lead)**
  - Matched code went from 98.34% to 98.79%, linked code from 93.16% to 94.12%, open functions from 26 to 18. Every landing passed the hash check and the report gate with no function lost. Pushed.
  - New lead: `doldecomp/forecast` and `Nikman800/wiiplay`, both CC0 with the same compiler. The main session ported `ef_disc`, `ef_cylinder`, `__strtold` and `Window::DrawFrame` from Forecast in a few minutes each, after thousands of failed forms.
  - Ten agents then worked the other 22 functions, one worktree each. Matched and linked: `EGG::ModelBoundingInfo::calc` (form from Wii Play), `RPGrpModelRfl::DrawGX`, `RPTnsPole::CollideBall` and `RPBowField::Draw`. Closer: `ef_animcurve` after the Wii Play form (differing lines: U8 558 to 24, Rotate 186 to 22, F32 630 to 56) and `RPSportsText3DScore::Calc` (30 to 18).
  - No gain, with what was tried in the source comments and in `.sync/notes.md`: `RPBoxArm::Calc`, `BlendMgr::Calc`, `RPBoxCtrlCpu::Think`, `RPBoxPosition::CalcMove`, `fn_80318EB0`, `fn_80320EFC`, `RPGolKCol::VisitColumn`, `getDevConfig`, `RPTnsMiiManager::CreateVs`, the scorecard `Calc`, `RPBowLytCountNagitaoshi::Calc` and `RPBowBallModel::Draw`.
  - This checkout is a new clone. `tools/workflow/mkwt.sh`, `integrate.sh` and `land.sh` ran here for the first time and worked.
  - The remote history changed during the session (see the next entry). The 37 commits of this session were replayed on it and pushed without a force push. They carry no `Co-Authored-By` line: the organization's AI policy forbids the session to add one. The owner decides whether to add it.
  - The daily sync was not run: `progress/latest.md` was dated today.
  - Nothing was run in the game.
  - Next: the owner's decisions under "To review (2026-12-23)". Then `ef_animcurve`: only the block that sets up the two keys is left in all three functions. Then look in Wii Play for more: it documents how the compiler's scheduler picks between two ready instructions (`tools/MATCHING.md`, `tools/LEVERS.md`) and has a tracer of the compiler (`tools/mwcc_trace`). Nobody here has run its tools. Ideas not tested yet: `mpArms` as a small wrapper class with an inline accessor (`BlendMgr::Calc`), loop 1 written in place with a walker (`RPBowLytCountNagitaoshi::Calc`), the saved-register table and the callee parameter orders of `fn_80320EFC`.
- **2026-12-23 (AI attribution)**
  - The owner asked for AI attribution on every commit by EliteDro2003. All 3,104 now have a `Co-Authored-By: Claude` line: 3,098 got one, six already had one. Only messages changed; files, authors and dates are the same.
  - The ids of those 3,098 commits changed. The ids in this file, docs/port_upstream_split.md and progress/latest.md are updated. The other authors' commits kept their ids.
  - The rules against attribution lines are removed from the docs and from `tools/workflow/`.
  - The README credits list EliteDro2003 and Claude as the contributors to this fork.
  - Clones and worktrees made before this have the old history. Do not merge or push from them: clone again, or move their unpushed work over first.
- **2026-12-23 (after the push: the last functions)**
  - Matched code went from 95.70% to 98.34%, linked code from 82.99% to 93.16%, functions from 14,030 to 14,093 of 14,120. Every merge passed the hash check and no function was lost.
  - A review of the workflow at 96.60% led to short rounds of one or two functions with a lead, the scripts in `tools/workflow/`, a guide sorted by symptom, and new tools: `match.py triage`, `match.py permute`, `tools/permute_batch.py`, `tools/endgame.py` and `tools/compiler_sweep.py`.
  - No other compiler version or flag helps the library units that are left.
  - RP Utility is complete. The two main controller files, `WPAD` and `KPAD`, link.
  - The history of our own commits was rewritten once, so notes outside the repository can name commit ids that no longer exist. The commits of upstream and the forks kept their ids.
  - The owner accepted five forms that do nothing (see To review).
  - Nothing was run in the game. Next: see Where I left off.

- **2026-12-23 (parallel agents: sports, engine and libraries)**
  - Up to twelve agents worked at once. Matched code went from 71.66% to 95.70%, linked code from 55.71% to 82.99%, functions from 11,402 to 14,030. Every merge passed the hash check and no function was lost.
  - **Sports:** Baseball, Golf and Boxing have source for nearly everything. Baseball 99.17% matched, 92.01% linked (1,268/1,271 functions, 46/48 units). Golf 97.00% matched, 67.33% linked (987/994 functions, 66/72 units). Boxing 84.94% matched, 45.04% linked (856/884 functions, 33/46 units). Tennis 98.57% matched, 91.22% linked (1,042/1,045 functions, 72/75 units).
  - **Engine:** the particle effects, draw paths, post effects, lights and shadow textures. EGG 96.11% matched, 91.30% linked (847/851 functions, 80/84 units). NW4R 96.36% matched, 92.28% linked (2,243/2,250 functions, 186/191 units).
  - **Libraries:** all of GX, VI and the Bluetooth library is linked, and most of the C library, the debugger, the maths and the controller code. The Bluetooth sources were already in the repository (Bluedroid, Apache 2.0) and are adapted to the older version that the game uses; seven files had no source and are written from the assembly. RVL SDK 97.17% matched, 89.23% linked (2,854/2,868 functions, 352/360 units).
  - **Workflow:** compile cache, combined builds, a stricter landing check, and finished worktrees that new agents take over. `match.py unit` rebuilds outdated objects of other units before it says NOT SAFE. `match.py flips` tries `const` changes by itself.
  - Power loss at 09:48, see Where I left off. Nothing was lost except a few uncommitted edits.
  - Nothing was run in the game. Next: see Where I left off.

- **2026-12-22 (parallel agents, all scenes)**
  - Many agents worked at once, one worktree each under `.sync/` (git-ignored). Matched code went from 59.35% to 71.66%, linked code from 47.49% to 55.71%. Every merge passed the hash check with no function lost or worse. Pushed on 2026-12-23.
  - The session stopped at a usage limit with eleven agents unfinished. Their work is on the branches `t2/<name>` and partly uncommitted in `.sync/<name>`: `bsbball`, `bsbjdg`, `bsbcam` (Baseball), `boxsnd`, `boxmain`, `boxleg`, `boxbody`, `boxmove` (Boxing), `golseq`, `golrest` (Golf, `golrest` has no commits), `near` (shared code). It is unreviewed and unmerged. Look at `git status` in each worktree first, and do not remove these worktrees.
  - `.sync/notes.md` has the results, the merge notes marked PENDING, class maps and new MWCC habits. `.sync/brief.md` is the agent brief. `.sync/integrate.sh` merges and checks a branch, `.sync/land.sh` moves `master` after a pass.
  - Not done yet: ROADMAP ticks, the new habits in `docs/matching.md`, the README tracker, the snapshot sections above, and removal of finished worktrees.

- **2026-12-22 (search visibility)**
  - Rewrote the README introduction, added a FAQ, a documentation table and a disclaimer, and gave the guides descriptive titles. The README tracker is filled in by `tools/readme_progress.py`.
  - Set the GitHub description and topics. Fixed six broken links that came from the upstream template.
  - The docs are written as if the repo is public. The owner will publish it later.

- **2026-12-22 (Tennis, first round)**
  - Up to twelve agents worked on Tennis. Three units have no source yet. All branches are merged into `master`.
  - **Tennis: 0 to 87.28% matched and 56.09% linked, 970 of 1,045 functions, 56 of 75 units.** Overall 53.39% to 59.35% matched and 43.66% to 47.49% linked. Hash OK and 0 functions worse in every build.
  - Linked: the scene, main class, object, draw and camera base classes, configuration, player data, all seven player movement classes, the avatar, all layouts and the layout manager, eight cameras, the ball manager and ball prediction, the player and CPU controllers, the sound, field, net and racket, the training rules and sequences, the sequence manager, the position select sequence, two of the 2D icons and the swing analyzers.
  - Split changes: `RPTnsLytBase.cpp` is a new unit, cut from `RPTnsLayoutManager` (guessed file name), so there are 75 Tennis units instead of 74. Small boundary fixes between the scene and the main class, sound and audience, and the two controllers.
  - Shared code: `TRPSndObject`, `TRPSndStopObject` and `TRPSndActor2D` have their full virtual functions, `RPUtlRand.h` has the inline random helpers, `RPUtlReplay.h` and `RPSportsFxSetter.h` are new, and `RPUtlDir` is an aggregate.
  - Most names are guesses. Nothing was run in game.
  - Next: see Where I left off.

- **2026-12-22 (Bowling round)**
  - Six agents worked every Bowling unit that was not linked yet, apart from the three deferred by the owner. All branches are merged into `master`.
  - **Bowling: 44.69% to 86.63% matched, 11.03% to 56.75% linked, 499 to 611 of 628 functions, 19 to 39 of 52 units.** Overall 50.12% to 53.39% matched and 40.10% to 43.66% linked. Hash OK, 0 functions worse. One symbol was removed on purpose: `fn_8034F56C` was the dead return of the function before it.
  - Newly linked: the director, Nagitaoshi sequence, camera data, score calculation, remote, idle animation, audience, pinsetter, NPC move, pin model, challenge data, layout text and manager, lane collision, Nagitaoshi lane, pins, rigid bodies, NPC players, NPCs and the swing analyzer.
  - The other 13 units have 17 functions left between them, most with register or scheduling differences. Each is listed in Open follow-ups.
  - Shared fixes: `calcRand` stores the seed and then returns it (this solved `RandI` and `RandF`), `EGG::Vector3f(const VEC3&)` copies component by component, `PhysicsBody` has its real virtual functions, and the sequences and lanes are real classes. Many names are guesses, marked as such. Nothing was run in game.
  - How agents work now: they no longer run full builds. They check whole units with `match.py`, commit each `Matching` flip on its own and report the hash. The main session merges several branches and runs one full build with the gate. `match.py unit` only judges units set to `Matching`, so the gate is still what catches a worse function in an unfinished unit.
  - Next: the near-misses in Open follow-ups (many units are one function short), or the next sport in ROADMAP.md.

- **2026-12-22 (`match.py unit`)**
  - New command `python tools/match.py unit <unit>` (code in `tools/unit_check.py`). It predicts from single objects whether a unit is safe to mark `Matching`, by simulating the link for that unit and comparing the bytes with the original DOL. See "Checking a unit before marking it Matching" in [docs/matching.md](docs/matching.md).
  - 0 false alarms on the 700 units linked from our source (230 of them under `Pack/`), and the same answer as the real linker in 62 of 62 test links. No source or config was changed.
  - Next: use it before each full build, and run `--matching Pack/` after shared header changes or renames in `symbols.txt`. The full build and hash check stay required before a merge.

- **2026-12-22 (daily sync, Sports Common round 1 merged, round 2: Sports Common, engine and Bowling)**
  - Daily sync: upstream and kiwi515 had nothing new.
  - Round 1: the seven paused Sports Common branches are merged into `master`. The removed pure virtual in `RPUtlLytButton.h` was reviewed and kept: with five slots the vtable ends at 0x1C, so the zero word there is alignment, and the game creates plain `RPUtlLytButton` objects. 39.92% matched, 33.64% linked (was 39.67% / 33.52%).
  - Round 2: 23 agent branches merged into `master`, with every landing gated by a full build: hash OK, 0 functions lost, 0 worse. **50.12% matched, 40.10% linked, 8,263 of 14,122 functions, 687 of 1,116 units.**
  - RP System is complete (400/400 functions, 24/24 units). RP Kernel is at 493/496 functions, and RP Sports Common went from 5.96% to 94.80% matched (59.08% linked, 63 of 77 units).
  - Most of the 14 Sports Common units that don't link yet are one function short, usually over register allocation. See Open follow-ups.
  - Bowling: the three game sequences are at 35/37 functions, and the director and cameras at 20/24. None of those six units link yet.
  - Many class, member and helper names from this round are guesses, marked as such in the headers. Nothing was run in game.
  - About 180 new MWCC notes are in [docs/matching.md](docs/matching.md), grouped by area.
  - How agents work now: one worktree and branch each (`.sync/n-<name>`, `sc/n-<name>`), at most eight agents and one full build at a time so other sessions keep cores and RAM. `.sync/fullbuild.py` queues builds and compares with the master commit the branch contains. `.sync/merge.sh`, `.sync/land.sh` and `.sync/rmwt.sh` merge, check and clean up. These scripts are local and not in the repository.
  - Next: the two Bowling groups that were not started (done in the Bowling round above), then the near-misses in Open follow-ups.

- **2026-12-21 (near-miss round, fork survey, daily sync)**
  - Seven agents worked the near-miss functions in worktrees, one group of units each; all seven branches are merged into `master`, and the full build hashes to `8bb42297…` after each merge. Overall 38.44% to 38.67% matched, 31.44% to 31.62% linked, 586 to 591 units linked. RP Utility 59.79% to 66.59% matched (26.31% to 31.02% linked).
  - Newly linked: `RPSports_801CD384` (`RPSportsRecordLyt`) and the four units the old `RPUtlLytBase` split turned out to be (`RPUtl_801C3250`, `RPUtl_801C3374`, `RPUtlLytBase`, `RPUtlLytFrameBase`; the `.sdata2` constant pool starts over at each boundary). Also matched: `RPUtlLytFrameCursor::UpdateFrame`, `RPSportsUtlModelRigid::CalcContact`, `RPSportsKokeshiLyt::Init`, `RPUtlCollisionChecker::NextSphere`, `RPUtlMath::ClampComponent` and `MakeVectorRotation`, and every `RPUtlLytBase` function including the frustum setup `fn_801C3574` and `beginDrawLine` (its color is a `u32` ARGB; symbol now `beginDrawLine__12RPUtlLytBaseFUliUc`). `RPGrpCamera::GetPosition` is new.
  - About 30 new MWCC habits are in `docs/matching.md` under 2026-12-21. `RandI`/`RandF` match at `#pragma optimization_level 3` except one operand, so their difference is the -O4 optimizer, not the code shape.
  - `tools/match.py` looked functions up by substring (`Collide` resolved to `CollideKcl`); it now prefers the exact or mangled-base name. `tools/setup_worktree.ps1` works on this machine too.
  - Surveyed all 30 forks of doldecomp/ogws. Only kiwi515/ogws `master` is worth taking: 32 commits ahead of upstream (RPSystem units, several linked: `RPSysControllerMgr`, `RPSysKokeshiIcon`, `RPSysCursorDrawMgr`, `RPSysLytBounding`). Alex9303's `Bowling` branch is tracked for progress only.
  - New daily sync (see Environment). Its first runs built every source and passed the hash; both merges (upstream and kiwi515) stop on conflicts because of upstream's re-split (see Lessons from upstream). Nothing from upstream or kiwi515 is merged yet.
  - Nothing is pushed.
  - The port onto upstream's re-split is planned in [docs/port_upstream_split.md](docs/port_upstream_split.md) (not started). 133 of our units, holding about 115 KB of matched code, differ from upstream's layout; 707 are identical.
  - Port step 0 is done: branch `port/upstream-split` (worktree `.sync/port`) merges `upstream/master` with upstream's layout, builds and passes the hash. `tools/compare_reports.py` is the no-lost-matches gate. Details and the step 0 numbers are in the plan's Progress section.
  - Areas A–D are ported and merged into `port/upstream-split` (da2d9e95): 0 functions lost against master, 38.70% matched, 31.50% linked, hash OK. A follow-up linked four more Bowling units (`8bbe7f3a`): linked code is now 31.65%, above master's 31.62%. Only `RPBowLytScore` (master's `RPBowScoreLayout`) is still unlinked; its `Calc` is at 99.65%.
  - Step E: `kiwi515/master` is merged into the port branch (8 conflicting files; kiwi515 renamed `instance()` to `GetInstance()`, enum prefixes from `E` to `c`, and a few accessors, so our code was updated). `master` is fast-forwarded to it (`98f38908`) and builds with the hash OK: 39.21% matched, 32.48% linked, 602 of 1,115 units. Against master before the port, kiwi515 and upstream, no matched function is lost or worse. The one master-linked unit not linked is `RPBowLytScore` (old `RPBowScoreLayout`), whose `Calc` is at 99.65%.
  - `RPBowLytScore::Calc` now matches and the unit links (`21e45776`): 39.30% matched, 32.62% linked. Every unit that master linked before the port is linked again.
  - `master` pushed to `origin` (`aa5190bb`). The port and old agent worktrees are removed, with their disc junctions unlinked first.
  - Scope change: this repository is now the matching decompilation only. A native port (PC, then Quest 3) will be a separate repository later. The goal in CLAUDE.md, this file, ROADMAP.md and README.md says so; the port research, references and phases moved to [docs/future_port_notes.md](docs/future_port_notes.md). The README is rewritten for the fork, with credits to ogws and its contributors and a note that the fork is AI-agent assisted.
  - Daily sync after the port: upstream (`c8874439`) and kiwi515 (`52ebe906`) are already merged, so nothing new came in. Every source builds and passes the hash; `master` is at 39.30% matched and 32.62% linked.
  - Sports Common `Calc` round: `RPSportsLytPlayerChange::Calc` matches and the unit links (`e2696ab1`). `RPSportsLytBwgGlfScorecard::Calc` is at 99.78% (one saved-register swap: `pRows` should be r24, the `mRows[player]` pointer r23); the unit's code and vtable order now match the game. A follow-up (`c43f5f92`) found there is no separate debug class: the game's 0x18-byte "`RPSportsKokeshiLytDebug`" vtable is the second half of the scorecard's own, which derives from `RPSportsLayoutBase` and `IRPSysHostIOSocket` (at 0xC). The unit's data now matches (99.89% overall); only the `Calc` register swap blocks linking, and about 250 more variants didn't fix it. Overall 39.34% matched, 32.68% linked.
  - Single-function round: 7 parallel agents took the 18 game-code units that had one function at 95% or more left. 9 now match and link: `RPGrpProjectionObject`, `RPSysResourceManager`, `RPBowSequenceEditor`, `RPBowNPCManager`, `RPBowLaneManager`, `RPBowPinsetterLane`, `RPBowLytPin`, `RPBowLytPinNagitaoshi` and `RPBowNPCBall`. Two `symbols.txt` changes came with them: the `EGG::Frustum::SetFovy` assert strings are now weak `@STRING@` labels, and `fn_80327858` has the `RPBowLane` signature. The gate on `master` after all merges: 0 lost, 0 worse, 9 gained; 39.51% matched, 33.08% linked (was 39.34% / 32.68%).
  - Near-miss round 2: 7 agents on the 9 functions left from the first round, each told what had already failed. 4 more units match and link: `RPBowSound`, `RPUtlReplay` (`Advance`), `RPBowLytMoveExplain` and `RPUtlKColChecker` (`TestSegment`). `RPBowSound` ends with `RPBowSndStripped`, a stand-in for a stripped function that only places `.sdata2` constants; its name and body are guesses. Gate on `master`: 0 lost, 0 worse, 4 gained; 39.62% matched, 33.45% linked.
  - Near-miss round 3: one agent per function, told to make bigger structural changes. `RPBowLytCount::Calc` (both loops in `Calc`, each with an in-body `&mAnmPanes[i]` pointer) and `RPUtlMapData::Relocate` (header and count read in the caller and passed to the lookup, plus an `int` group parameter) now match and both units link. Gate on `master`: 0 lost, 0 worse, 2 gained; 39.67% matched, 33.52% linked.
  - Still left:
    - `RPBowLytCountNagitaoshi::Calc` 4 lines: the `msgIdx*8` temporary takes r23 (loop 1's `anmVal`) instead of r24 (loop 1's walker). The pane loops are now in a member inline `CalcPanes`. `RPBowLytCount`'s fix does not apply: this original steps a walker.
    - `RPBowField::Draw` 18 lines: loop 2's lane walker and model address swapped (original r30/r28). The model address takes r30 in every variant tried across three rounds; loop 1 and loop 2 values share saved registers in pairs.
    - `RPBowBallModel::Draw` 4 lines: `addi r3`/`addi r4` order before `PSMTXMultVec`. MWCC always schedules them in register order when nothing reads them; three rounds found no source shape that changes it. Untested: another MWCC build or flags for this unit. Recommend parking it.
  - Parked on 2026-12-21: the three above and `RPSportsLytBwgGlfScorecard::Calc`, to revisit later with fresh ideas. Work moves to Sports Common.
  - **Sports Common round 1 (paused here; merged on 2026-12-22).** The per-unit notes below still apply to units not finished yet. 7 agents started on 31 small Sports Common units; the owner paused the session before they reported, and each was asked to commit its progress and stop. The shared brief is `.sync/sc_brief.md` (not committed; `.sync/` is local). Gate baseline: `.sync/baseline_sc_round.json` (master `77f21a25`). Worktrees and branches (all under `.sync/`, branch `sc/<name>`):
    - `sc-util`: RPSportsBuildTimeViewer, RPSportsPadCommand, RPSportsPTUtility, RPSportsLayoutUtility, RPSportsFaceChanger, RPSportsLinerAnimS32, RPSportsLinerAnimVEC2, RPSportsPlayerList, RPSportsCpuData.
    - `sc-player`: RPSportsPlayerMgr, RPSportsScore, RPSportsPlayer.
    - `sc-lytbtn`: finish RPSportsLytAButton (4/10), then RPSportsLytReplay, RPSportsSkipAButton, RPSportsLayoutCursorBase, RPSportsLytButton, RPSportsLytGameStart.
    - `sc-scene`: RPSportsMainScene, RPSportsPhysicalResultScene, RPSportsPhysicalMenuScene, RPSportsPackTitleScene, RPSportsPhysicalExplainScene.
    - `sc-title`: RPSportsTitleBgCamera, RPSportsLogoModel, RPSportsTitleBgModel, RPSportsLytTitle.
    - `sc-phys`: RPSportsPhysicalText, RPSportsLytPhysicalExplain, RPSportsLytTrainingExplain.
    - `sc-tag`: RPSportsLytPlayerTag, RPSportsLytVsPlayer, RPSportsLytPlayAdvice.
  - Reports received at the pause:
    - `sc-lytbtn` (`479d5596`): RPSportsLytAButton 10/10, marked Matching, links (ninja and hash OK; `compare_reports` not run yet; RPBowLytText now calls the real member names and is at 98.74%, check it against the baseline). Renamed four placeholders in symbols.txt to `Draw`/`Calc`/`Reset`/`Init__18RPSportsLytAButton...`. Added a stripped helper `RPSportsLytAButtonStripped` for `.sdata2` order (name and body guessed). Not started: RPSportsLytReplay (layout 0x0, anim 0x4, bool 0x8; RPSportsBaseScene holds it at 0x88), RPSportsSkipAButton (mode 0x0, A button 0x4, state 0x8, bool[4] 0xC; needs a setter for the A button's `mRootVisible`), RPSportsLayoutCursorBase, RPSportsLytButton, RPSportsLytGameStart. Next step it had planned: replace the `RPKernel.h` include with the specific headers to bring the A button `.sdata2` to 100%.
    - `sc-player` (`f667ebb5`, commit message says 6/10 but it is 7/10): RPSportsScore 7/10, NonMatching. Layout: vtable, `s32 mSport` 0x4 (default 5), `mMode` 0x8 (3), `mGame` 0xC (3), `s32 mValues[3]` 0x10, `mRank` 0x1C, `mUnk20` 0x20; size 0x24. Left: `GetString` 93.4% (`IsSingular(x) != 0` cuts it to 6 lines, so `IsSingular` probably returns `BOOL`; not applied), `Compare` 76.5%, `Sort` 68.1%. Renamed the 10 Score functions and `__vt__13RPSportsScore` (was `lbl_803C34D8`) in symbols.txt. Not started, layouts already worked out:
      - RPSportsPlayer (0x3C): sport 0x4 (its own enum: Box 3, Bow 4), `RPSysPlayer*` 0x8, `RPSysKokeshiIcon*` 0xC, player index 0x10, backup player data 0x18, guest data 0x1C, Boxing extra scores 0x20/0x24, flags 0x28/0x29, `u8[10]` 0x2A, `u8[5]` new-medal flags 0x34, first-champion-win flag 0x39. Inline `GetData()` returns the RPSysPlayer's data or the guest data. Vtable: dtor, `CreateIcon` (0x801F8558), `LoadIcon` (0x801F8540). 0x801F72D4 is a static returning message 0x74E0 for skill 1000 or more. `GetName` (0x801F8534) needs a new `GetAdditionalInfo()` accessor in RPSysAvatar.h.
      - RPSportsPlayerMgr (0xC): vtable, player list 0x4, current player 0x8; instance `lbl_804BF740`. A negative index means the current player; an index past RPSysPlayerMgr's count clamps to 0. 0x801F9150 sets a player's score, compares with the best, and sets new-record and medal flags.
      - Callers use `extern "C"` placeholder names (`fn_801F9390`, `fn_801F93FC`, `lbl_804BF740`) in RPBowRemote, RPBowScene, RPBowSequence*, RPSportsLytPlayerChange, RPSportsLytPlayerRecord and RPSportsLytBwgGlfScorecard; renaming them means editing those linked units and rechecking the hash. RPSportsPlayerList (sc-util's): `fn_801F6F2C` returns saved players (0x8), `fn_801F6F1C` current-game records (0xC), `fn_801F704C` is its constructor.
    - `sc-phys` (`6cd4d318`): RPSportsPhysicalText 11/11 at 100% but not flipped to Matching yet (no vtable, size 0x98: `mpGraphTexts[15]` 0x0, `mpInfoTexts[2][5]` 0x3C, `mpResultTexts[10]` 0x64, `mpMessage` 0x8C, public `mpGraphLayout` 0x90 and `mpResultLayout` 0x94). RPSportsLytPhysicalExplain: all 10 functions drafted but not diffed, because its symbols still have `fn_` names (standalone polymorphic class, size 0x78, not an RPSportsLayoutBase; vtable Create, Load, Reset, Calc, Draw, empty `VF_0x1C`). RPSportsLytTrainingExplain not started. Shared changes to review before merging: **removed** `virtual void VF_0x1C() = 0;` from RPUtlLytButton.h (the explain layout does `new RPUtlLytButton()`; the agent says the word at vtable+0x1C is padding; RPUtlLytButton still matches and the hash is OK) and added setters `SetDefaultAnm`, `SetBringToFront`, `SetForceBind`; renamed 0x8020B340–0x8020B900 in symbols.txt to guessed `RPSportsPhysicalText` names. Resume: rename the explain layout's `fn_` symbols and diff it (check string-pool order, `SetEvent` store order, VEC2 temporaries in `UpdateButton`, the `CoreStatus` copy in `Calc`), flip PhysicalText, then write TrainingExplain from the explain layout's shape.
    - `sc-util` (`0fa20f98`): RPSportsBuildTimeViewer 4/4, RPSportsPadCommand 3/3 and RPSportsPTUtility 2/2 all marked Matching and link (ninja and hash OK, gate not run). RPSportsLayoutUtility 1/2: `GetPaneCenter` at 82% (the original loads the four matrix values before the first branch, tests position 0 with `clrlwi.` and 1 with `cmplwi`, and reloads `size.height` from the stack copy). Not started: RPSportsFaceChanger (layout worked out: `RPGrpModel*` 0x0, forced `RFLExpression` 0x4, state 0x8, `f32` timer 0xC, `f32` speed 0x10; `Calc` is a blink state machine with a local `int[10]` interval table {10, 10, 120, 180, 250, 260, 270, 280, 290, 300} and `RPUtlRandom % 10`, ending in `RPSysKokeshiManager::ChangeExpression`; init at `fn_801FFE98`), RPSportsLinerAnimS32, RPSportsLinerAnimVEC2, RPSportsPlayerList, RPSportsCpuData. Renamed in symbols.txt: `fn_801D2580`–`fn_801D2684` (PadCommand, BuildTimeViewer), `lbl_803841B8` to `scCommand`, `lbl_803C1D68` to `__vt__23RPSportsBuildTimeViewer` (size 0x10 to 0xC), `fn_801D017C`/`fn_801D01F0` to the LayoutUtility names.
    - `sc-title` (`b075a1ab`, gate run: 0 lost, 0 worse, 11 gained; 39.73% matched, 33.55% linked): RPSportsLogoModel 6/6, marked Matching and links (derives `RP_DEBUG_STUB_1`; `u8 mViewNo` 0x4, `u8 mDrawScene` 0x5, `RPGrpModel*` 0x8, `RPGrpCamera*` 0xC, `VEC3 mPos` 0x10, `VEC3 mScale` 0x1C; size 0x28). RPSportsTitleBgModel 5/7 (derives `RPUtlModel`, `s32 mState` 0x44, size 0x48): `loadResource` 3 lines (try putting the `GetFile` result in a local first); the destructor 4 lines would need `~RPUtlModel` inline in RPUtlModel.h, which risks the linked RPUtlModel unit, so not tried. Not started: RPSportsTitleBgCamera (derives `RP_DEBUG_STUB_2`, `RPGrpCamera*` 0x4, `RPGrpScreen*` 0x8, size 0xC; its draw function reads the title scene at `lbl_804BF718`+0x94 and calls the LytTitle draw `fn_8020B120`) and RPSportsLytTitle. The pack title scene holds TitleBgModel at 0x8C, TitleBgCamera 0x90, LytTitle 0x94. Shared additions: `RPGrpView::EnableFillBufferTexture()`, `RPUtlModel::GetModel()`. Renamed the LogoModel and TitleBgModel functions and their vtables (`lbl_803C2650`, `lbl_803C34F8`) in symbols.txt. Tip: `match.py diff` matches names by substring, so pass the full mangled destructor name.
    - `sc-scene` (`f327b52d`): RPSportsMainScene 9/9, marked Matching and links (ninja and hash OK, gate not run). Layout 0x58 on `RPSysScene`: `RPGrpScreen*` 0x44, `RPSportsMenuBgModel*` 0x48, logo model 0x4C, background `RPSysLayout*` 0x50, menu frame 0x54. It declares the logo model, RPSportsLytTopMenu and RPSportsLytMenuFrame as stubs with `extern "C"` names. **Merge conflict to expect:** sc-title wrote the real RPSportsLogoModel, so after merging both, switch MainScene to the real class and recheck the hash. Renamed MainScene's functions and the two `@36@` thunks (scope:weak) in symbols.txt. Not started, with notes: RPSportsPhysicalResultScene (layout: `RPSportsLytPhysicalResult*` 0x44, a 0x348-byte class with vtable `lbl_803C36C8`, 6 slots Init, LoadResource, Reset, Calc, Draw, Exit, and an `RPUtlLytFrameCursor` at 0xA4; `RPGrpScreen*` 0x48, `RPSysLytResAccessor*` 0x4C, `RPSportsMenuBgModel*` 0x50, `RPSysLayout*` 0x54; static scene pointer `lbl_804BF728`; needs an additions-only `RPGrpView::SetProjType`), RPSportsPhysicalMenuScene, RPSportsPackTitleScene (base `RPUtlLoadSaveDataScene`) and the Explain unit, whose class is really `RPSportsPhysicalPreviewScene` (its vtable is `__vt__28RPSportsPhysicalPreviewScene`; a header exists).
    - `sc-tag` (`92610741`): RPSportsLytPlayerTag 16/17, NonMatching (derives `RPUtlLytFrameBase`, size 0x34: state machine pointer 0x8, `EGG::Vector2f mPos` 0xC, `int mPlayer` 0x14, layout 0x18, four lamp animations 0x1C, name pane 0x2C, 3D pane 0x30; vtable Load, Reset, Calc, Draw). Left: `SetShow(bool)` (0x801E74FC), 26 lines, not looked at yet. New shared header `RPSportsStateMachine.h`: a template state machine (size 0x28; Regist, Init, Change, Calc, IsState, Exit, CalcState, Enter) whose instances are weak; PlayAdvice, PlayerNumSelect, MenuFrame, PlayerNumSelectMgr and TrainingResult use it too, so watch for a duplicate under another name. Renamed `fn_801E74FC`–`fn_801E7E80` and `lbl_803C25F8` (`__vt__20RPSportsLytPlayerTag`) in symbols.txt. Singleton `lbl_804BF710` is RPSportsPlayerNumSelectMgr (int 0x4; a struct at 0x8 with count, four Mii pointers whose names are at +0x68, four controller indices; `RPSysMessage*` 0x74), used through a local stand-in. Not started: RPSportsLytVsPlayer, RPSportsLytPlayAdvice.
  - Pause summary: 6 units complete and marked Matching on their branches (RPSportsLytAButton, RPSportsBuildTimeViewer, RPSportsPadCommand, RPSportsPTUtility, RPSportsLogoModel, RPSportsMainScene), plus RPSportsPhysicalText at 11/11 not yet flipped, and partial source for Score, LayoutUtility, TitleBgModel, LytPhysicalExplain and LytPlayerTag. Only sc-title has run `compare_reports`. All seven branches edit `symbols.txt` and `configure.py`, so expect merge conflicts there; resolve them, then rebuild and check the hash after each merge. MWCC habits from the reports are collected in `.sync/sc_habits.md` (local) for docs/matching.md.
  - Next: finish and merge the Sports Common round. Then the next daily sync, and later `RPSportsLytBwgGlfScorecard::Calc`, both `SetTarget`s (91%, inline `Target::Set` load order), `RPSportsUtlModelRigid` (`Collide`, `GetSpinVelocity`) and `RPUtlCollisionModel` (0/3, all above 93%).

- **2026-12-20 (RP Utility and RP Sports Common, parallel agents)**
  - New `tools/setup_worktree.ps1` (see Environment). Twelve agents worked in worktrees, one or two units each; every branch is merged into `master`, and the full build hashes to `8bb42297…` after each merge. Overall 37.60% to 38.44% matched, 30.97% to 31.44% linked. RP Utility 40.65% to 59.79% matched; RP Sports Common 0.1% to 5.03%.
  - Newly linked: `RPUtlLoadSaveDataScene` (40), `RPUtl_801CB500` (`RPUtlLytButton`, 18), `RPUtl_801C72E8`, `RPUtl_801C734C`, `RPSportsAppMiiManager`, `RPSysKokeshiHead`, `RPSportsBodyManager`, `RPSports_801CE7F8` (`RPSportsChallengeLyt`), `RPSportsNWC24Manager`, `RPSportsStaticMem`, `RPSportsMenuBgModel`, `RPPartyMenuBgModel`, `RPSysBootScene` and `RPSports_801CDD90` (`RPSportsLytButtonList` and `RPSportsLytFader`). See the table for the units that are close but not linked.
  - Split changes: the old `RPUtlLoadSaveDataScene` range was three units (`RPUtl_801CB500`, `RPUtl_801CBB98`, `RPUtlLoadSaveDataScene`), each with its own `.sdata2` constants. `RPUtl_801C67B8` was four (`RPUtl_801C72E8`, `RPUtl_801C734C`, `RPUtl_801C73B0` split off). `RPSports_801CE7F8` lost `RPSportsNWC24Manager`, `RPSportsStaticMem` lost `RPSports_801E74FC`, and the `RPSportsKokeshiLytDebug`/`RPSportsButtonA` boundary moved to 0x801CFCC4. `RPUtl_801C9E7C` is now `RPUtlLytFrameCursorCircle`.
  - Classes found (names are guesses unless a string gave them):
    - `RPUtlLoadSaveDataScene`: a save-data scene on `RPSysScene`. `mState` at 0x44, a window argument at 0x48, `RPSysSaveDataMgr*` at 0x4C, `RPSysSystemWinMgr*` at 0x50, size 0x54. Virtuals 0x60-0xA0 enter states 0-16, 0xA4-0xE4 update them; slots 0x5C and 0xB4 are defined only by the derived title scenes.
    - `RPUtlLytButton` (0xBC): a bounding pane, a pane and 8 animations; animations 2 and 6 play backwards. `RPUtlLytButtonFrameTable` holds its loop and start frames. `RPSportsLytButtonList` holds 100 of them.
    - `RPUtlCollisionModel` (a KCL file pointer and a copy of its header; Baseball) and `RPUtlCollisionChecker` (0x180; Tennis; shapes 0 sphere, 1 point, 2 segment, 3 box). The KCL structs now live in `RPUtlKcl.h` and `RPUtl_801BFEA8` uses them.
    - `RPUtlDohGraphSun` (0x54, `IRPGrpModelCallback`): the sun and lens flare of Baseball and Golf (`G3D/sun.brres`, `G3D/lensfx.brres`).
    - `RPUtl_801C67B8`: an accelerometer history ring buffer for Bowling and Boxing that replaces saturated spikes with a Hermite curve. `RPUtl_801C73B0`: `RPUtlMotionRecorder`, Tennis's key-frame recorder (quaternion as `s8`, translation as `s16`, both scaled by 64).
    - `RPUtlLytFrameCursor::Target` is now fully typed (name, size, scale, translation, alignment), and the cursor's `unk1C4` block is `Target mCurrent`. `SetTarget` fills a target from a pane. Both cursor classes' `SetTarget` are at 91%; only scheduling inside the inlined `Target::Set` differs.
    - `RPSportsLayoutBase`: base of the small RP Sports Common layouts (`RPSportsPlayerIntroLyt`, `RPSportsRecordLyt`, `RPSportsChallengeLyt`, `RPSportsKokeshiLyt`). `Calc` takes `const RPSportsLayoutArg*`. Its weak virtuals at 0x801CD368-0x801CD37C must keep these names: a second name for the same weak function makes the DOL 0x20 bytes bigger. The same vtable layout appears in `RPBowSceneObjectManager` and `RPGolScene`.
    - `RPSportsStaticMem` (0xD0 singleton): the game mode at 0x8 (Bowling reads it) and the fitness test's three events. `RPBow_80313028` now uses it, which took `fn_80313F60` from 16 to 10 differing lines. `RPSportsNWC24Manager` posts message-board mail with a daily limit.
    - `RPSysBootScene`: the Wii Remote strap warning. It picks one of nine `strap_00_*` layouts by region and language, then waits for a button or 1200 frames.
    - `RPSportsKokeshiLyt`: the Bowling and Golf scorecard. `lbl_804BF6E8` is the game mode (0 Bowling, 1 Golf). `RPSportsKokeshiLytDebug`'s text and vtable follow it directly, so the debug class is probably that file's weak tail.
  - Shared changes: `RPGrpModelAnm::Regist` and `RegistFromResFile` take a trailing `u32 = 0`. `EGG::Frustum::SetFovy` now computes from `mFovY`, which also made Bowling's `fn_80319C98` match. `RPGrpRenderer::CreateView3D` and `RPGrpModelManager::GetLightManager` are named (guesses).
  - About 40 new MWCC habits are in `docs/matching.md` under 2026-12-20.
  - Nothing is pushed.
  - Next: the near-misses listed in the table (most are register allocation only); `RPSports_801E74FC` (player lamp layout, not started); `RPSportsButtonA`; the `RegistFromResFile(...PCc)` symbol in `RPGrpModelAnmImplement`, which should be renamed `...PCcUl`; `spInstance__18RPPartyMenuBgModel` (0x804BF6F8), which sits in `RPSysPlayerSelectScene`'s `.sbss` range; and the large untouched RP Sports Common units (`RPSysLytPlayerSelect`, `RPSports_801DF984`, `RPSysLytMenuFrame`, `RPSysPlayerSelectScene`).
- **2026-12-18 (RP Utility, parallel sessions)**
  - `RPUtlLytBase.cpp` (on `master`): 23 of 28 functions match; the unit stays NonMatching. It is a grab bag of helpers with unknown owners, so most keep their address names as `extern "C"` functions over local structs: an easing curve (`fn_801C32BC`), a 3x3 rotate, GX position writers, debug line, quad, strip and text helpers that take a 0xAARRGGBB color, two animation-start helpers, a color-slot loop and a four-plane sphere test. Left: `fn_801C3D40` (rectangle outline, register allocation only), `fn_801C3574` (frustum setup, 0x278 bytes), `fn_801C32B4` (calls `EGG::Vector3f::operator+` out of line), the constructor `fn_801C4074` and the static initializer.
  - Three sessions worked in worktrees. Their branches are now merged into `master`, and the full build still hashes to `8bb42297…`. On merge, the four empty `extern "C"` stubs that the `RPUtlLytFrameBase` vtable points to became its `Reset`, `Calc`, `Draw` and `VF_0x18`, and its constructor (`fn_801C4074`) matched.
    - `refs/heads/claude/rputl-model-rigid-37c544`: `RPSportsUtlModelRigid` matched and linked (0x108-byte rigid model that Bowling's ball uses), and `RPUtlMath::GetColumn` matches. It then merged the `RPUtl_801C4B7C` split into the same unit, because the constructor reads that split's floats. 5 of its 8 functions match, `CalcContact` and `GetSpinVelocity` are close, and `fn_801C5240` (0xBF8, contact against several planes) is not written. The merged unit is NonMatching for now, so it no longer counts as linked. It reads the floats through `extern` declarations until every function matches. `EGG::Plane3f` gained a `(normal, point)` constructor and a `const` `project`. Notes for `fn_801C5240` are in `rputl-model-rigid.md` in the app's shared notes folder.
    - `refs/heads/claude/rputl-collider-489e48`: `RPUtl_801BFEA8.cpp` (`RPUtlCollider`). `CollideKcl` and three virtuals match, `Collide` is at 97.5% and `TestPrism` at 94.6%. The collision model is the KCL format. The collider field at 0x4 is a shape type (`mType`: sphere, KCL, plane), not an enable flag. A plane keeps its normal at 0x44, where a sphere keeps its radius. Bowling's `RPBow_803349E0.cpp` has its own copy of the KCL structs.
    - `refs/heads/claude/rputl-lyt-frame-cursor-b7389e`: `RPUtlLytFrameCursor.cpp`, 10 of 13 functions match and `UpdateFrame` is at 91%. `CalcAlpha` (0x314) and `fn_801C8A08` (0xD04) are not written. Its base class `RPUtlLytFrameBase` lives in `RPUtlLytBase.cpp`, and the branch renames `fn_801C4074` and `fn_801C348C` to that class's constructor and `VF_0x18`. `master` still defines `fn_801C348C` as an `extern "C"` function, so merging needs a small fix in `RPUtlLytBase.cpp`.
    - Later round (all three stopped at 96% weekly usage): the model rigid branch decompiled `fn_801C5240` (a contact-plane loop with bounce, friction and spin damping; 21 lines differ, only at the loop entry) and switched the merged unit to literals, so the extern floats are gone. It is at 98.8%; left are that loop entry, `GetSpinVelocity`, `CalcContact` and the `.sdata2` order (EPS, 1.0, 0.0, -0.4, 0.4). The collider branch matched the static initializer and has `Collide` at 97.8% (unit 97.1%). The frame cursor branch matched `CalcAlpha` (11 of 13) and has `UpdateFrame` at 92.7%; `fn_801C8A08` (0xD04) is not started.
  - New MWCC habits from all four are in `docs/matching.md`. The frame cursor's notes on where string literals are pooled are on its branch.
  - Next: finish `fn_801C5240`, `Collide`, `TestPrism` and `UpdateFrame`.
- **2026-12-18 (second machine, later: parallel sessions)**
  - Overall 37.34% matched, 30.97% linked; Bowling 22.80% matched. None of the new units link yet.
  - New `RPBow_80330FE8.cpp`: `CalculateNpcThrowVelocity` at 98.8%. Only float register numbers differ in the random-velocity part.
  - New `RPBowCameraController.cpp`: 6 of 7 methods at 99.5% or better; `CalculateCameraPose` is at 63.8%. Its symbols in symbols.txt are now mangled method names. Findings:
    - The string pool at 0x803931C0 is shared with `RPBow_80348858` (the 14 KB camera table setup), so the two are one source file. Neither can link until that function is done.
    - `InitCameraAnimations` must be defined before `ResetCameraController` in the source, or MWCC inlines it. That breaks the reverse-order rule for these two, so the real source order is still unknown.
    - `UpdateCameraAnimation` matches only when it reads `timeState.linearTime` directly instead of through a local.
    - In `CalculateCameraPose`, the start/end positions are copied into locals with the three-float constructor, and the `up` vector is a temporary. The original loads `posOffset` once and reuses it after storing to the state; ours reloads it.
  - New `RPBow_80347574.cpp`: a Wii Remote wrapper (`extern "C"` functions over `EGG::CoreController`). 20 of 23 match; the other three differ by one load's scheduling. The float table at 0x80393180 is only used by `RPBowPlayerLaneNpc`, so its .rodata split moved there.
  - New `RPBowSceneDirector.cpp`: `fn_8034C1AC`, `fn_8034C6AC`, `fn_8034C6B0` and `fn_8034C8D4` match (symbols now mangled). Left: `fn_8034C230` (0x47C bytes), and the destructor `fn_8034C8F8` and its thunk `fn_8034C954`. The destructor destroys an `IRPSysHostIOSocket` at offset 0x4, so the class has another base at 0x0 that `bowling.h` does not model.
  - New `RPBowPlayerLaneNpc.cpp`: `Init` and `HideActiveBowler` match; `SetSeatPosition` is close (the x coordinate goes through a double negation; float register numbers differ). Left: `UpdateModels` (`fn_80346E60`, 0x48C bytes); the destructor, which destroys `IRPSysHostIOSocket` bases at 0x4 and 0x30; and the static initializer `fn_80347574`, which fills a 4-element VEC3 table at `lbl_804BD270` in .bss that is not in this unit's split.
  - New `RPBow_8034C95C.cpp`: the background NPC idle state machine. `fn_8034CFC4` (reset) and `fn_8034D094` (fills the tuning table) match; `fn_8034C95C` (the per-frame update, 4 states) is at 91.3%. Random checks are `RPUtlRandom::getU32(n) == 0`. The update must reach fields through `pIdleState->sub` directly, not a reference. What is left: inside an `if`, the original reuses the random seed it just stored across the `__cvt_fp2unsigned` call, while ours reloads it. The tuning table `lbl_804BD2A0` is in .bss outside this unit's split, and `fn_8034D094` is really its static initializer.
  - New `RPBow_8034656C.cpp`: four `RPBowNpcMovementState` methods match (`fn_80346E5C`, `CalculateLaneSeatCenter`, `InitNpcMovementState`, `SetNpcReturnStartPos`). `CalculateLaneSeatCenter` divides by 3.0f; multiplying by a third gives other registers. `SetNpcReturnStartPos` copies the whole vector, then subtracts the lane offset from x. Left: `fn_8034656C`, `fn_803466E4` and `fn_803468FC`, plus the static initializer `fn_80346C18`, which fills the seat table `lbl_804BD150` in .bss outside this unit's split.
  - New `RPBow_8034F710.cpp`: a manager for 18 bowling layouts (each entry holds a layout pointer, a visible flag, an active flag and a timer). The class is not in `bowling.h`, so the file models it locally and uses `extern "C"` functions. `fn_8034FA68` (reset), `fn_8034F984` (update), `fn_8034F6A0` (show/hide) and `fn_8034F56C` match; `fn_8034F53C` differs only by an extra `blr` after its tail call. `fn_8034F570` also matches: its local `{2, 13, 14, 15}` array at .rodata `lbl_80393350` moved in splits.txt from `RPBowRegularPinManager` (which never uses it) to this unit. Left: the capture/draw function `fn_8034F710`; `fn_8034FAF4`; the create function `fn_8034FBE8`; and the singleton functions `fn_80350058`, `fn_80350098` and `fn_803500DC`, which need the class's vtable `lbl_803CAA20`.
  - New `RPBow_803501D8.cpp`: three `RPBowScoreLayout` draw helpers match as `extern "C"` functions (`fn_80350120`, `fn_80350130`, `fn_803501D8`). The counters `unkBA0`, `unkBA4` and `unkBA8` in `bowling.h` are now signed, as the compares need. The icon color takes the pane's global alpha (0xB5). `fn_801CEFC4` is an out-of-line getter for `RPGrpRenderer::spCurrentScreen` in `RPSportsKokeshiLyt`. Left: the 0xD00-byte update `fn_80350278`.
  - New `RPBow_8033A558.cpp`: three small lane-context virtuals match (`fn_8033A558`, `fn_8033B668`, `fn_8033B66C`). Their vtable `lbl_803CA770` is in `RPBow_80313028`. `bowling.h` has two clashing layouts for this object (`LaneContext` at 0x2080 bytes and `UnkBowlingObj1` at 0x29DC), so the file uses a local struct. Left: the pin physics functions `fn_8033A564` and `fn_8033AC68`, and the destructor `fn_8033B5D8`, which stores no vtable.
  - New `RPBowGameModeState.cpp`: five small setters match as `extern "C"` functions (`fn_8032F6A4`, `fn_8032F6C0`, `fn_8032F6DC` pick a mode slot; `fn_80330824` stores the startup mode; `fn_8033082C` is empty). Left: the debug overlay draw `fn_8032F514` (sprintf into `fn_801C38B8`), the large update `fn_8032F6F8`, `fn_803305D8` and the unit's .bss.
  - New `RPBowNpcContext.cpp`: six small methods match (`InitNpcContext`, `InitNpcBoundingBoxes`, `ResetNpcState`, `fn_80332C60` (model visibility), `fn_80332C2C` (draw group) and `fn_80332C24`). Added an inline `RPGrpModel::SetVisible(bool)` and declared `RPBowNpcMovementState::fn_80346568`; their symbols got mangled names. Left: the large update `fn_80332D14`, `CalculateNpcBallTransform`, `fn_80334270`, `InitNpcInstance` (`fn_803344BC`), the two destructors, and `UpdateNpcLane`, whose symbol name has a `u8*` parameter although the code returns a VEC3 by value.
  - New `RPBow_80329658.cpp`: three `PinPhysicsBody` helpers match as `extern "C"` functions (`fn_8032A3C0` reads a pin vector pair, `fn_8032A7E4` sets start parameters, `fn_8032A9E4` is empty). Left: eight functions, including the constructor `fn_8032A9C8` and `fn_80329E04`, which builds identity matrices.
  - New `RPBow_80327F0C.cpp`: the two box-growing helpers `fn_80328918` and `fn_8032889C` match, using a local struct for the unknown owner (two boxes at 0x28 and 0x40). The other eight functions are left.
  - New `RPBowLaneDataHolder.cpp`: six small functions match as `extern "C"` functions: three `RPBowLaneDataHolder` setters (`fn_8031FDA8`, `fn_80320930`, `fn_80320944`) and three from a small archive holder at the end of the unit (`fn_80320D9C`, `fn_80320E00`, `fn_80320EF8`), modeled locally as `RPBowExcelData`. Its "BowExcelGlobal.bin" string at .rodata 0x803929C8 moved in splits.txt from `RPBowAlleyModelManager` (which never uses it) to this unit. Left: the large lane NPC functions, two thunks, and the archive holder's destructor and singleton functions.
  - New `RPBowSwing.cpp`: five small functions match as `extern "C"` functions with local structs (`fn_8031C388`, `fn_8031C3C0`, the two identical resets `fn_8031EB18` and `fn_8031EB70`, and `fn_8031ECB0`). The swing classes are not in `bowling.h`. The two large swing functions are left.
  - New `RPBowCameraTransform.cpp`: `ResetCameraTransform` and the two blend-scale getters `fn_8031B388` and `fn_8031B3C0` match; their symbols got mangled names.
  - New `RPBowSceneObjectManager.cpp`: seven small methods match: `UpdateAllEntities` (was `fn_803165D8`; it walks the 120 entity pointers through an overlay struct so the compiler indexes from `this`), `ProcessCamera`, and five empty methods. `RPBowSceneDirector.cpp` now calls `objectManager->UpdateAllEntities()` instead of the old `extern "C"` name; its functions still match.
  - New small files, all functions matching as `extern "C"` with local structs: `RPBow_80340C34.cpp` (7 lane-variant helpers), `RPBow_803381DC.cpp` (3), `RPBow_803363D0.cpp` (2; `lbl_804BCE80` is a second `BowlingPhysicsData`) and `RPBow_80320EFC.cpp` (2). Each unit's large functions are left. Note: `nd.sh` prints 0 when the object failed to build, so check the build output first.
  - New `RPBow_80313028.cpp`: 17 tiny virtual getters and `fn_80315990` (sets the pause flag `lbl_804BF9A4`) match as `extern "C"` functions over local overlay structs. The scene class itself and the destructors are left.
  - New `RPBow_80323790.cpp`: 58 small lane, pin and ball functions match, including `LaneContext::fn_80327218` (it calls `::fn_803256C4`, since the member of the same name hides the global one); `fn_80324548` differs by float register numbers, among them the work-buffer allocator `fn_80327E24` and `PhysicsBody`'s copy assignment `fn_80326D1C` (the explicit `pad_F9` member was removed from `PhysicsBody` in `bowling.h` because the copy skips those bytes) (including `LaneContext::fn_80324B10` and several tail-call wrappers, which need `#pragma dont_inline on` so their callees stay calls) as `extern "C"` functions, mostly on `PinPhysicsBody` or local overlay structs. A VEC3 copy done with lwz/stw is a by-value return (`return *pSrc;`); assigning through pointers gives lfs/stfs. Left: the VEC3-returning helpers that branch to the global out-of-line constructor `__ct__Q34nw4r4math4VEC3Ffff` at 0x800263CC instead of inlining it (`fn_80325098`, `fn_803250D8`, `fn_80325108` and others; `fn_80324B18` likewise calls the out-of-line `VEC3::operator=`), the static initializer, and every large function.
  - New `RPBowGameManager.cpp`, `RPBow_80315998.cpp` and `RPBow_803433E4.cpp` hold only empty functions so far, plus, in the game manager, the 30-flags-per-word bit counters `fn_8032E4B4` (matches) and `fn_8032E43C` (written as `count - fn_8032E4B4()`; two instructions are scheduled differently).
  - After commit `1216636c`: `RPBowSceneObjectManager::SetAlternateMode` (was `fn_80316C04`) and `ResetAllEntities` (was `fn_80316A7C`; calls each entity's virtual at 0xC) match. In `RPBow_80323790.cpp`, the pin counter `fn_803248F8` and the 12-word copy `fn_80326860` match; `PinPhysicsBody::unkFlag_0x250` and `isActive` are now `bool`, as the callers' compares need. In `RPBow_80320EFC.cpp`, the throw-state setup `fn_803231A4` and the angle-to-range mapping `fn_80321F0C` match. In `RPBow_80340C34.cpp`, the tuning setup `fn_80342D60` matches. The two scene debug handlers `fn_8033758C` (`RPBow_803363D0.cpp`) and `fn_803449B8` (`RPBow_803433E4.cpp`) match; they differ only in the lane call and the offset of the mode field. A third copy, `fn_8032EA58` in `RPBowGameManager.cpp`, also matches. `fn_80324994` (pin status refresh) matches only when its zero test is written as a `switch`. It takes a `u8` and tests the stored member, not the parameter. `RPBowSceneDirector.cpp` now calls it as a member function. `RPBowLaneDataHolder::SetDrawGroup` and `SetVisibility` (were `fn_8031F114` and `fn_8031F180`; both were already declared in the header) differ only in the `add` operand order for `mGroups[mCurrentGroup]`. Inline getters, pointer math and flat indexing did not change it. `fn_8031FDC4` (lane NPC reset) is written but differs in register choice: the original keeps `r3`/`r4` for the `fn_80320830` call set up early and puts the zero in `r6`. Its caller `fn_80320B18` (the holder's tuning setup) matches. In `RPBow_80323790.cpp`, the body motion save and restore (`fn_80327054`, `fn_80326970`) and the 16-slot recorder ring `fn_8032725C` match. `fn_80326A34` and `fn_80326A64` are 3x4 matrix copies and now take a source argument. `fn_80326A64` (copies 12 floats through the two index helpers) and `fn_80323A00` (normalize into a destination) match; the empty-looking `fn_80323A58` and `fn_80323A5C` are `return p;` helpers. The throw sample copy `fn_80326FE8` matches. The seven 88-byte vtable destructors in `RPBow_80313028` (`fn_8031557C` and others) need real derived classes: calling `IRPSysHostIOSocket::~IRPSysHostIOSocket()` explicitly passes -1 instead of 0. `LaneContext::fn_80323DD0` (copies physics tuning into the throw state and the pins) matches when it reads the data through a local pointer. `LaneContext::fn_80323D0C` (interpolates two 10-entry tables in `BowlingPhysicsData::floats`) matches with a non-const local for -192 and two row pointers. New file `RPBow_803349E0.cpp` holds the resource relocation helper `fn_80335CE4`; it differs only by a swap of `r5` and `r6`. The scene reset `fn_80313E68` in `RPBow_80313028.cpp` matches. The layout archive loader `fn_8034FAF4` in `RPBow_8034F710.cpp` matches; the layout virtual at 0xC is `Load(void* pArc, void* pArg)`. The swing setup `fn_8031EBC8` in `RPBowSwing.cpp` matches; it builds the history with `fn_801C71F4` after `operator new(0x1B8)`.
  - Looked at and left: `RPBow_80315998` (9 sound helpers). They take an object whose vtable is at offset 0x78 (virtual 0x5C returns a bool) and whose first member points to an object with a virtual at 0x38 that takes a volume. The class is probably in `RPAudio`, but it is not identified yet.
  - Next, after the weekly usage reset: the large `fn_8032C39C` and `fn_8032F6F8` in `RPBowGameManager`, `fn_80344A6C` (jump table), the large functions in `RPBow_80327F0C` and `RPBow_80329658`, and the string-pool and constructor blockers listed above. Many near-misses differ only in register or stack-slot order. The parallel sessions' hand-over notes sit in the app's shared notes folder (`bow-gamemanager.md`, `bow-pinunits-handover.md`, `bow-gm-large.md`, `bow-throw-large.md`); everything that matters from them is copied here.
- **2026-12-18 (tooling)**
  - New `tools/match.py` replaces the temporary helper scripts. Commands: `todo`, `twins`, `asm`, `consts`, `diff` and `try`. The `diff` command stops with the compiler error when a build fails; the old script reported 0 differences instead.
  - `twins` finds unmatched functions whose instruction sequence equals a matched one. There are 610 such functions in the whole game, 21 of them in Bowling and 12 of 30 or more instructions. Start there.
  - New `docs/matching.md`: the matching loop, the MWCC habits found in Bowling, what is still blocked, and tools to try next (m2c, decomp-permuter, decomp.me, the objdiff GUI). m2c is now installed for the user's Python and runs through `match.py m2c`. decomp-permuter parses C only and its distributed mode needs WSL (no distro installed), so it is not set up.
  - Twins matched so far: the 12-word copy `fn_80325638` (its callers `fn_80325608` and `fn_8032680C` now pass a source pointer), the empty destructors of `ThrowPosState_A`, `LaneContextSubClassA` and `LaneContextSubClassB` (in `RPBow_80313028`), the destructor `fn_80320DA8`, and the plain delete helpers `fn_80315790` and `fn_80350058`. The other destructor twins belong to vtables of unnamed classes (`lbl_803CA3B0`, `lbl_803CA3C4`, `lbl_803CA700`, `lbl_803CA910`).
  - Also matched: `fn_803255E4` (vector length) and `fn_80327E20` (tail call to `fabsf`). `fn_803248CC` scales a vector with paired singles, but the inline `VEC3Scale` asm block has a different instruction order, so it is left.
  - After commit `cc4ceb37`: `fn_803274D0` (identity matrix) and `fn_803271D4` (matrix times vector) match; `fn_8032685C` is a `return p;` helper for a 3x4 matrix pointer. The VEC3 getters `fn_803250D8`/`E8`/`F8` and `fn_80325144` tail-call the out-of-line VEC3 constructor and stay blocked.
  - `lbl_803CA570` is the vtable of a 0x10-byte singleton, not the lane holder. `RPBowExcelData` in `RPBowLaneDataHolder.cpp` is now a real class with `CreateInstance` (was `fn_80320EA4`), `DestroyInstance` (was `fn_80320E60`), its destructor (was `fn_80320DA8`), `sInstance` (was `lbl_804BF9A8`) and `__vt__14RPBowExcelData`. All match.
  - The layout set in `RPBow_8034F710` is now a class `RPBowLayoutSet` with a virtual destructor (was `fn_80350058`; vtable `__vt__14RPBowLayoutSet`, was `lbl_803CAA20`), `CreateInstance` (was `fn_803500DC`) and `DestroyInstance` (was `fn_80350098`). Its instance stays `lbl_804BFA00`. `RPBowExcelData` and the layout types now live in `bowling.h`. The scene teardown `fn_803140B4` in `RPBow_80313028` uses both and matches.
  - `fn_80324548` (line test) and `RPBowPlayerLaneNpc::SetSeatPosition` now match; see the new float habits in docs/matching.md. Left as near-misses: `fn_8034F53C` (an extra `blr` after the tail call), `fn_803476EC`, `fn_80347638` and `fn_803478E0` (the controller channel loads before `sInstance` in the original), `fn_8032E43C` (one `subi` scheduled earlier).
  - `RPBowNpcContext` now derives from `RPBowDebugObject`, not `IRPSysHostIOSocket`: its vtable (`__vt__15RPBowNpcContext`, was `lbl_803CA714`) has `ResetNpcState` at 0xC. Its destructor (was `fn_8033457C`), `InitNpcInstance` (was `fn_803344BC`) and `RPBowNpcMovementState::~RPBowNpcMovementState` (was `fn_80334524`, vtable was `lbl_803CA700`) match.
  - `RPBowPlayerLaneNpc` now derives from `RPBowDebugObject` and `IRPSysHostIOSocket` (at 0x4), like `RPBowBallReturnRack`. Its destructor (was `fn_803474F4`) and thunk `@4@__dt__18RPBowPlayerLaneNpcFv` (was `fn_803475DC`) match; the vtable is `__vt__18RPBowPlayerLaneNpc` (was `lbl_803CA8B0`).
  - `RPBowSceneDirector` now derives from a pure interface `IRPBowSceneDirector` (vtable `__vt__19IRPBowSceneDirector`, was `lbl_803CA398`) and `IRPSysHostIOSocket` at 0x4. Its four methods are virtual. The destructor (was `fn_8034C8F8`) and thunk (was `fn_8034C954`) match, so every function in the unit matches. It still cannot link as `Matching`: its vtable is in the `RPBow_80313028` split and `fn_8034C230` is in another unit.
  - The scene's create function `fn_803144E0` news each subsystem, calls the `IRPSysHostIOSocket` constructor and stores its vtable. That showed `RPBowCameraController` (0x17D4 bytes), `RPBowManagerContext` (0x24 bytes, though the header lists fields to 0x34), `RPBowGlobalLaneManager` and `RPBowSceneObjectManager` all derive from `IRPSysHostIOSocket`. Their destructors (were `fn_8031557C`, `fn_803155D4`, `fn_8031562C`, `fn_80315738`) are defined in `RPBow_80313028.cpp` and match; the vtables are renamed too.
  - `fn_80319C40` is `NpcIdleState`'s implicit destructor (`__dt__12NpcIdleStateFv`, vtable `__vt__12NpcIdleState`). It will only appear once the object manager's create function, which builds an `NpcIdleState`, is decompiled. `lbl_803CA3C4` is the vtable of a shared base of many Bowling classes (its slots hold the `RPBowSceneObjectManager::fn_80316xxx` defaults), with destructor `fn_80318E58`; it is not modelled yet. The objects at scene offsets 0xA0 (vtable `lbl_803CA260`, 0x538 bytes) still needs a class name.
  - `RPBowSwingTrack` (scene offset 0xE4, 0x14C bytes) moved from `RPBowSwing.cpp` into `bowling.h` with a socket base; its destructor (was `fn_803157D0`) matches. In `RPBow_80313028.cpp`, the local `RPBowGetterA` (0xD84 bytes) is now a class with a pure interface `IRPBowGetterA` (the five getters fill its slots) and a socket at 0x4; its destructor and thunk (were `fn_803156DC`, `fn_80315988`) match. `RPBowFxSetter` (was vtable `lbl_803CA1B8`) derives from an `EGG::Disposer` base shared with Tennis (`lbl_803C3860`); its destructor (was `fn_8031591C`) matches and `fn_803153C0` is now `Apply__13RPBowFxSetterFi`.
  - `RPBowScene::~RPBowScene` (was `fn_80315828`) and its thunks `@36@` and `@156@` (were `fn_80315978`, `fn_80315980`) match. The headers give `RPSysScene` and `RPSportsBaseScene` implicit destructors, which fits the original calling `EGG::Scene`'s destructor directly.
  - `RPBowSoundManager` (a guessed name for the 0x538-byte object at scene offset 0xA0) has a socket base; its destructor (was `fn_80315684`) matches. `RPBowLaneDataHolder` now derives from `RPBowDebugObject` and `IRPSysHostIOSocket` at 0x4 (the unused `VF_0x08`, `VF_0x0C` and `unkPtr_0x04` are gone). Its real destructor is `fn_80320C0C`, now `__dt__19RPBowLaneDataHolderFv`, with thunk `@4@` (was `fn_80320D8C`) and vtable `__vt__19RPBowLaneDataHolder` (was `lbl_803CA538`). `lbl_803CA3C4` is `RPBowDebugObject`'s own vtable; `fn_80318E58` is a copy of its inline destructor.
  - The constructors of `LaneContextSubClassA`, `LaneContextSubClassB` (both set two `FLT_EPSILON` limits) and `ThrowPosState_A` (empty, in `RPBow_803381DC`) match.
  - `LaneContext::~LaneContext` (was `fn_803152F4`) matches. Note for later: the destructors defined in `RPBow_80313028.cpp` are most likely implicit destructors that the compiler emitted there because the scene's create function `fn_803144E0` constructs those objects. The derived lane classes' destructors `fn_80342E0C` and `fn_8033B5D8` inline `LaneContext`'s destructor, so they need it inline in the header. Once `fn_803144E0` is decompiled, drop the explicit definitions and make the destructors implicit.
  - `LaneContext::fn_803277B4` (resets the throw state) and `fn_8032781C` (resets the pins to a full rack; a C function, not the member `bowling.h` declares) match, drafted with `match.py m2c`.
  - `fn_80316B08` (sets reverse culling on a lane NPC's Mii models) matches. `RPBowLaneDataHolder::SetVisibility` (99.4%) and `SetDrawGroup` (98.5%) both differ only in the operand order of the `add` that indexes `mGroups`. (An earlier note here said `SetVisibility` matched; it does not.)
  - `RPBowNpcContext::fn_80334270` (resets the action state and picks a random heading) matches on the first try from the m2c draft. Still near-misses after variant tries: `LinkNpcLanes` (two loop registers swapped), `Reset` in `RPBowBackgroundNpcManager` (same), `SetDrawGroup` (index add order), `fn_8032E43C` (one `subi`).
  - `LaneContext::fn_803394C0` (a limit check around `fn_8033C3B0`) matches; both now use their mangled member names in `symbols.txt`. Not started because they build templated sound actors: `fn_803380DC`, `fn_80346440`, `fn_80327AF0`.
  - `fn_80313CCC` (ends the current Bowling game mode and starts another) matches. The scene root holds five `IRPBowGameMode` pointers at 0xB4 and the active one at 0x120. Its caller `fn_80313F60` (new-game setup) is in, but one register still differs: the original keeps the constant 1 in `r0` and loads the mode into `r3`.
  - `fn_8032E2C4` in the game manager (a throw-order check on the score card) matches. The score state holds `RPBowFrame frames[players][11]` at 0x5C; each frame is 0x4C bytes with two `RPBowFlagSet`s at 0x18. Skipped for now: the `RPBow_80315998` sound helpers, which call sound-actor virtuals at 0x5C and 0x80 that are not modeled yet.
  - `fn_8032B558` (shows or hides the lane and background NPCs) matches on the first try. The game manager holds the scene object manager at 0x8 and a turn source at 0x14 whose slot 0xC returns the current player.
  - The static initializer of `RPBowPlayerLaneNpc.cpp` (was `fn_80347574`) matches: it fills a global `VEC3[4]` seat table. The table keeps its `lbl_804BD270` name because its `.bss` is not in the split yet. `UpdateNpcLane` is still open: its caller passes a 0x4C-byte buffer, but the callee returns a `VEC3`.
  - The static initializer of `RPBow_8034656C.cpp` (was `fn_80346C18`) matches. It fills two tables: `lbl_804BD150` (six lanes by three seats) and `lbl_804BD228` (one more position per lane). The third Bowling initializer, `fn_80327E70`, builds four 0x58-byte objects through `fn_80327E90`, which needs the out-of-line `VEC3` constructor.
  - `RPBowNpcMovementState::CalcReturnPos` (was `fn_8034656C`) is in at 83.7%. The original keeps a few dead `VEC3` stores on a larger stack frame (0x70 against our 0x40). Its neighbors `fn_803466E4` and `fn_803468FC` have the same pattern, including a full dead `VEC3(0, 0, k)` at 0x5C.
  - `fn_80320830` in the lane holder (starts two body animations on both Miis of the current NPC) matches. It calls `RPGrpModelAnm::Start`, whose vtable sits at 0x68 in the animation object.
  - `fn_80329E04` (stands a pin upright at its rest height) matches. `PinPhysicsBody` now has an `MTX34 restMtx` at 0x108 in place of four unknown vectors, and `fn_803268E4` returns it. The trick was three constant axis locals declared in X, Y, Z order; see the new guide entry on dead stack stores. The same trick may finish `CalcReturnPos`.
  - `LaneContext::fn_80325154` (steps the pins, then draws a debug outline of the lane) matches. It needs `#pragma dont_inline on`, because the original calls `fn_803248F0` rather than inlining it. `fn_80323D08` and `fn_80323D04` are now typed as the float line-vertex and line-end wrappers they are, and `fn_80323A60` uses its member name.
  - `LaneContext::fn_80327330` (sets the pins up from a `PinStatus` and clears the throw state) matches on the first try, in the same `dont_inline` block. The `RPSysEffect` calls are `forceKill` (slot 0x18).
  - `fn_80321FB0` (reads a Bowling Excel table at a fractional column and row) is in at 96.6%. The original keeps two separate row pointers in the loop, one per column index; ours shares one. Also looked at and skipped: `fn_80326AF4` and `fn_80326D54` (member-wise copy assignments with array members), `fn_80327558` (out-of-line `VEC3` constructor), `fn_8032F514` (Shift-JIS debug strings), and `RPBow_8033B690`, which has no source file yet.
  - `RPBowNpcMovementState::CalcWalkPos` (was `fn_803466E4`; walks the NPC to its spot, waits, then walks it to the lane front) matches. It needed an inline helper for the seat position and named `f32` ratio locals; see the new guide entry on stack slots. The same changes did not help `CalcReturnPos`.
  - `RPBowNpcMovementState::CalcWalkOutPos` (was `fn_803468FC`; the walk from the seat out to the lane front) is in at 93.7%. Only the scheduling of the `laneIdx`/`npcIdx` loads and index multiplies at the start differs. It reads a per-lane start-frame table, `lbl_803CA898`, in `.data`.
  - `CalculateNpcBallTransform` (the ball matrix in an NPC's right hand) matches; declaring the translation before the rotation vector fixed the stack slots. Its twin in the lane holder, `fn_8031EFE4`, is in at 92.1%: only where the `mCurrentGroup` load is scheduled differs.
  - `fn_80319C98` in RPBowCameraTransform (three preset camera views of the lane, offset by the lane's X, with a 45-degree field of view) is in at 96.6%. It needed new inline setters on `RPGrpCamera` (`SetPosition`, `SetTarget`, `SetUp`) and uses `EGG::Frustum::SetFovy` on the projection. Only register choice in the final stores differs.
  - `RPBowSceneEntityBase::~RPBowSceneEntityBase` (was `fn_80318E58`, the destructor in the entity vtable at `lbl_803CA3C4`) matches. The class must derive from `RP_DEBUG_STUB_1` directly: going through `RPBowDebugObject` adds a second null check from its inline destructor.
  - The two LaneContext subclass destructors (`fn_8033B5D8`, `fn_80342E0C`) match only when `~LaneContext` is inline in the header (`virtual ~LaneContext() {}`). That removes the out-of-line `__dt__11LaneContextFv` from RPBow_80313028, which matches today, because no decompiled code there emits the LaneContext vtable. Left as is until the LaneContext constructor is found.
  - `fn_8031FCB4` in RPBowLaneDataHolder (a point on an aim circle: `(0,0,depth) + (sin a, 0, -cos a) * radius * depth`, then shifted by an X offset) matches. Its argument type, `RPBowAimCircle`, is new and only the fields at 0x40-0x4C are known.
  - `PhysicsBody::fn_80329088` (clears the body state, sets radius and damping, resets the basis) matches. The constant axis locals must be declared after the damping stores to get the original order of the dead stack stores.
  - `fn_80328C00` (one physics body step: damp the velocities, add this frame's deltas) matches. Writing `position += min + max` inline, not through named delta locals, took it from 94 differing lines to 0.
  - `fn_80329184` (zeroes every body state vector through `VEC3(0,0,0)` temporaries) matches.
  - `fn_80328994` (re-orthonormalizes the body basis: each axis moves halfway toward the cross product of the other two until the three lengths sum to 2.8) is in at 94.3%. An EGG-style cross helper with named `fx`/`fy`/`fz` brought it from 68 to 52 differing lines; the rest is float register allocation.
  - `fn_80319E94` in RPBowCameraTransform (follows the ball down the lane; the field of view comes from an Excel curve at the ball's progress) is in at 67.8%. The logic is complete; the float scheduling and register use differ throughout.
  - `fn_80337EA4` in RPBow_803363D0 (a game mode's `Start`: resets the score state, pins, camera and lane flags) matches. The score reset must be an inline function taking the score pointer and the player entry as arguments, so the player lookup runs before the score pointer load. New local types `RPBowModeScore` and `RPBowGameModeA` model the parts it touches; `ThrowContext` gained `flag_0xFB`.
  - `RPBowCameraTransform::InitCameraTransformConstants` (was `fn_8031C0D4`; sets about 50 tuning constants) matches. With more constants than float registers, MWCC spills the ones used last through stack doubles, so statement order decides which fields show the `stfd`/`lfd` pattern. Move fields around until the spilled ones match.
  - `fn_80329F18` in RPBow_80329658 (decides whether a pin has come to rest) matches. `PinPhysicsBody::field_0x2A8` is now `bool isSettled`.
  - Two parallel sessions worked in their own worktrees and were merged in:
    - RPBowGameManager: `fn_8032C144` (intro step), `fn_8032EFFC` (new-game reset), `fn_8032E71C` (outro step), `fn_8032B6B4` (results step), `fn_8032EB10` (per-frame update), `fn_8032E528` (next-turn setup) and `fn_8032B3D8` (final score step) match. `fn_8032BA7C` (roll step) is at 97.7%. `RPSndAudioMgr.h` changed: `startSystemSe`/`startWaveSound` take `unsigned int`, and four inline helpers were added. `fn_803231A4` and `fn_8031663C` are declared differently here than in other units; reconcile them when one is decompiled. Left: `fn_8032F2B8` (sound actors), `fn_8032F514` (Shift-JIS), `fn_803305D8` (memberwise copy), and the large `fn_8032C39C` and `fn_8032F6F8`.
    - RPBow_80340C34 and RPBow_803433E4: `fn_80344400`, `fn_80340C48`, `fn_80340FEC`, `fn_803460FC` and `fn_80345D88` match; `fn_80344650` (98.9%), `fn_8034588C` (98.4%) and `fn_803415D8` (99.5%) are near-misses. `fn_80342E9C` reads strings placed in RPBow_803433E4's `.rodata`, so the two units are probably one source file. `fn_80343F84` also needs `RPSndAudioMgr::startFanfare(const char*)` inline in the header.
  - After the second merge:
    - `fn_8031641C` (scene fade draw switch, `RPBowSceneObjectManager.cpp`) matches. Callers in `RPBowSceneDirector.cpp` still declare it with two arguments.
    - `fn_80352ED8` (guidance layout update, `RPBowLayoutManager.cpp`) matches; the guidance flag at scene context 0xC64 is a `bool`.
    - `fn_8034F710` (layout capture and draw pass, `RPBow_8034F710.cpp`) matches. Its white `GXColor` was four 1-byte symbols in `symbols.txt`; they are now one 4-byte `lbl_804C6930`. `RPBowLayoutSet` now names `pCapture` at 0xFC.
    - `RPBowSceneDirector::fn_8034C230` (per-frame camera and pin update; symbol renamed, returns `int`) is at 99.9%: one register pair is swapped.
    - `fn_8031663C` (scene render pass) is at 100.0% by bytes, but three VEC3 temporaries sit in other stack slots. `fn_801C3574` takes the projection and camera too.
    - `RPBowPlayerLaneNpc::UpdateModels` (was `fn_80346E60`) matches.
    - A third round of parallel sessions stopped near the weekly cap. The throw session's branch was merged: `fn_80320EFC` (throw debug view, `RPBow_80320EFC.cpp`) went from 0% to 98.8%; only float register numbers differ. Its debug-draw helpers take colors as packed `u32`. It also added five MWCC habits to `docs/matching.md`. The game manager session made no commits; `fn_8032C39C` and `fn_8032F6F8` are still untouched.
    - Worktree builds: link `orig/RSPE01_01` (junction for `sys`, hard link for the ISO), but copy `build/compilers` instead of linking it. A linked folder makes the worktree build re-extract the compilers into the main checkout.
    - A second round of both sessions was merged in:
      - RPBow_80315998: `fn_80315998`, `fn_80315A88`, `fn_80315C58`, `fn_80315F14`, `fn_80316070`, `fn_8031617C` and `fn_8031630C` (sound volume helpers) match; `fn_80315DB0` is at 99.8%. They were thought to be blocked by sound actors, but they only call three virtuals at vtable offset 0x78, so a local struct is enough.
      - RPBow_803349E0: `fn_8033554C` (92.9%), `fn_803358B4` (94.0%), `fn_80335DB0` (99.9%), `fn_80334EFC` (98.9%) and `fn_803349E0` (89.6%) are near-misses. The collision searches differ only in instruction order at the start.
      - `fn_80322B68` (aim step) matches. `fn_803433E4` is at 99.8% and `fn_8032212C` at 93.5%.
      - Still left: `fn_8032C39C` and `fn_8032F6F8` in RPBowGameManager (large), `fn_80320EFC` (4 KB), and `fn_80344A6C` (jump table m2c can't read). `fn_80341390`/`fn_80341504` need a real `ObstacleInstance` constructor in `bowling.h`. `fn_80341CD8` shares the string-pool blocker with `fn_80342E9C`.
- **2026-12-18 (second machine)**
  - Linked `d_vf_sys` and `nand_drv` (both already 100% code). `d_vf_sys`: `l_dev_nandflash_init_info` is initialized data (`{VFi_nanddrv_init_drv_tbl, 0}` in .sdata), not .bss. `nand_drv`: `VFi_NandOpen`, `VFi_NandWrite` and `VFi_NandSeek` are inlined in the original (now `static inline`), `VFi_NandSetNANDFuncNormal` stores `VFi_NANDPrivateOpen` as the open function, and `VF_nand_sleep_msec` is declared before `VF_nand_retry_max` (.sbss order is reversed). Later also linked `pf_entry` and `pf_path`. `pf_entry`: `dir_fb_free` in `VFiPFENT_RemoveEntry` is a local initializer, `u8 dir_fb_free[1] = {0xE5};`; MWCC copies it from .sdata2 (the `FAT_DELETED` global was a guess and folds to an immediate even when `const volatile`). `pf_path`: objdiff scored it 100% with wrong string literals, because it does not compare what a relocation points to. The fixes were `""` (end of string) in place of `"\\"` in three checks, `"*."` in place of `"*.*"`, `"?"`/`"*"` wildcards in `VFiPFPATH_CheckExtShortName`, swapped `" "`/`""` pairs, and the short-name signature is `s8 sig[2] = {1, 2};` (not `"~"`/`"1"`). Lesson: for a 100% unit that won't link, compare the literal each relocation points to, in order.
  - `eggModelEx` is now 100% code: the assert in `drawShapeDirectly` is `!( drawFlag & cDrawShape_None )` with inner spaces (EGG_ASSERT stringizes it). The .sdata strings `pMtx`, `pAABB` and `pSphere` (0x804BD4C0–0x804BD4D8) moved from `eggModelEx` to `eggModelBoundingInfo` in splits.txt. It still won't link: `eggShadowTexture` (not decompiled) references the `"eggG3DUtility.h"` string in `eggModelEx`'s .data, the same cross-object sharing as `eggController`.
  - `TRK_fill_mem` (98.2%): two registers swapped. The MSL `__fill_mem` shape and compilers GC/2.5 to 3.0a5.2 gave the same or worse.
  - Tried and left: `NETVersion` (the linker strips its version string, which nothing references; the original keeps it, and a `force_active` tag in symbols.txt does not reach the linker script), `eggDrawPathBase` (our object emits dozens of header inlines such as `GXSetTexCoordGen` and the MEM heap helpers as standalone functions, so look at its compile flags), and `eggCpuTexture::setColor` (99.6%, one register swap in the I8 case).
  - `RPGrpModelAnmImplement` (100% code) no longer has undefined symbols: the template does not override `StartNoBlend`/`StartBlend` (no symbols exist; the vtable uses the base versions), so the overrides were removed from the header. It still won't link: our .text is 0x2794 bytes against 0x21A4, with extra functions such as `RegistAnmShp` and an .sdata the original lacks.
  - New source for `RPBowScoreManager.cpp` (NonMatching, 2 of 4). The skill update `fn_8032AFE4` showed the real frame layout: each 0x4C-byte `BowlingRoundData` starts with `PinStatus pins[3]`, then `throws[3]` at 0x3C and `roundScore` at 0x40, and `playerFrames` starts at 0x74 (the old `prevBonuses2` was the first frame's pins). `bowling.h` is updated; no other source used these fields. The four functions are `extern "C"` (unmangled symbols). `fn_8032AE54` and `fn_8032AE9C` take a separate per-player record (`RPBowSkillRecord`, a guess). `fn_8032AFE4` (98.0%) and `fn_8032AE9C` (97.8%) differ only in register allocation.
  - New unit `RPBow_80329350.cpp`, matched and linked: lane collision queries. `fn_803295D0` builds a lane's two BVH trees; `fn_80329354` and `fn_80329480` query them into a 64-entry stack buffer (`BvhHit`, 0x24 bytes) and copy hits out (`LaneHit`, 0x20 bytes). `fn_80329480` must return the count, or the register copy before the unrolled loop changes. The hit type must be signed (`cmpwi`).
  - Linked `RPBowPowerThrowsPinManager`. Its trailing 4-byte stub `fn_80340304` is the last-defined function of `RPBowObstacleManager.cpp` (emitted first there), so that boundary moved to 0x80340304 and the stub is now `extern "C" fn_80340304` at the end of `RPBowObstacleManager.cpp`.
  - Matched and linked `NWC24DateParser`. The clamp in `NWC24iEpochSecondsToDate` must be `-(s64)EPOCH_BASE`; plain `-EPOCH_BASE` wraps to a positive 32-bit value, a real bug. `WPADiRetrieveChannel` (99.5%) and `NWC24MBoxCtrl`'s `DuplicationCheck` (99.8%) each differ by one swapped register pair; several local-variable orders were tried. Note: symbols.txt marks every symbol global unless it says `scope:local`, so a global symbol there is not evidence that a function was non-`static`.
  - Later the same day (after commit `70798bd2`): overall now 36.17% matched, 30.97% linked (572 of 845 files). Newly linked: `RPBowTrajectoryGuide`, `RPSysFontManager`, `RPSysLoadScene`, `RP_80186D30`, `RPSysTagParms`, `NWC24DateParser`, `RPBowPowerThrowsPinManager`, `RPBow_80329350`, `d_vf_sys`, `nand_drv`, `pf_entry` and `pf_path`. The full build still hashes to `8bb42297…`.
  - Linked `RPSysTagParms`. Linking it used to change `RPSysGameConfig`, because our object defined `add`, `getTag`, `getNext` and `setNext` as global functions (the original inlines them; they have no symbols) and made `RPSysTagParm::read/write/dump` weak inlines (the original defines them in the `.cpp`, last, so they're emitted first). Tip: when a fully matched unit breaks another unit on linking, compare the symbol list of our object against `build/RSPE01_01/obj/...` with `dtk elf disasm`. To find what moved, link the one unit, then compare `build/RSPE01_01/main.dol` with the original section by section and look up the first differing address in `symbols.txt`.
  - `revolution/CNT/cnt` fails to link because the `errorMap` initializer template (0x278 bytes, copied to the stack in `contentReadNAND`) is in `.data` in the original but `.rodata` in ours, with or without `const`. Compilers 3.0a3, 3.0a3.2, 3.0a3.4, 3.0a5 and 3.0a5.2 all put it in `.rodata`, so it isn't the version. Maybe a flag, or the table is a file-scope array copied by struct assignment.
  - `RPSysSceneCreator` fails to link because our object inlines every scene constructor and emits the scenes' vtables as weak data (`.text` 0x1A6C vs 0xF18, `.data` 0x6F8 vs 0x48). The original calls out-of-line constructors, so each scene class needs its constructor defined in its own `.cpp` first.
  - `RPSysSaveDataMgr::initBanner` (99.5%): only the icon-speed update differs; the original hoists `3` into r29 before `2`. Eight expanded forms of the macro failed.
  - Split fix: `RPSysScene::drawTimeStamp` (0x80186D30) belongs to the unit after `RPSysLoadScene`. Its format string starts a second 4-aligned string pool, and all three `.sdata2` floats are its own, which means a separate object file. Moved it into `RP_80186E40.cpp`, renamed `RP_80186D30.cpp`. Both units now link. Tip: when one function's string sits alone after a padding byte, suspect a file boundary; RP code uses `-str pool`, and dead literals are dropped, so padding can't come from an unused `""`.
  - `RPSysParticleManager::Calc` now matches. It modifies only particles that are ACTIVE or WAIT (the `IsAlive` test), read before the `mTick` check; the old source skipped WAIT and CLOSING instead. Five more `SetParticleSize` shapes failed, so the unit stays unlinked.
  - Matched and linked `RPSysFontManager`. `LoadResFont` is inline-only in the original (no symbol), and assigns `mpResFontData[idx]` straight from `GetFileFromArchive`, then rereads it. `RPGrpProjectionObject::LoadScnCamera` (99.9%) only swaps two stack slots made inside the `GetData` template; left alone.
  - `RPBowPowerThrowsPinLayout::Update`: 84.7% → 99.8%; only stack-slot offsets and one register swap are left. The stage lines are visible for `i <= field_0xC38` (the old source used `<`, hiding one line too many). `lbl_803CABF0` is `VEC2[2][2]`.
  - `RPBowAimGuideLayout::Calc`: 82.9% → 99.6% (register allocation left in two loops). The "on" and "off" animation arrays are one `mpOnOffAnm[2][2]` indexed by `mUnk70`, so the show animation plays the "off" set (the old source always used "on"). Both help-text `setMessage` calls pass `mUnk38` (the old source passed 0 to the first). `lbl_803CAE40` is `VEC2[2][2]`, read as flat floats. `mState`, `mUnk44` and `mUnk70` are signed.
  - Matched and linked `RPBowTrajectoryGuide` (8 functions). `UpdateControllerState` is a dead `downTrigger(0x100)` check whose body was compiled out; an `if (...) { return; }` keeps the test. In `Draw`, the matrix is built from `vecBase` (so `vecBase.y + 0.03f` is a real add), and the loop reads `mLimitWidth` into a local.
  - Stashed local `CLAUDE.md` and `HANDOFF.md` edits (`stash@{0}`, not reapplied) and pulled `master` to `0082959f`.
  - Set up the build on the second machine (see Environment). The first full build hashed to `8bb42297…`.
  - Tried nine more source shapes for `RPUtlMath::RandI` and `RandF`. None matched. The original computes the whole `RandU16` value (shift, mask, `clrlwi`) before calling `rand()` and keeps it in r31. Ours keeps the raw seed and finishes the math after the call.
  - Matched `RPUtlSimpleShadow` (4) and `RPSportsUtlModel` (21). Both link, and the full build still hashes to `8bb42297…`. Overall: 36.01% matched, 29.34% linked.
  - Looked at `RPSportsUtlModelRigid` (derives from `RPSportsUtlModel`). Its 0x2D8-byte constructor builds a rigid body inline (inertia 0.4·m·r², three `new`'d pairs of zero vectors) and reads float constants from `RPUtl_801C4B7C`'s `.sdata2`. Check that split boundary first. Its destructor has the double-`beq` pattern, so there is an intermediate base with an inline destructor.
  - `RPUtl_801BFEA8` (`RPUtlCollider`) is mostly two float-heavy functions of about 0x600 bytes each. Expect register-allocation work.
  - Decompiled `RP_80186E40` (2 functions match but don't link; see the table). Ranked the unfinished RP units by remaining size. Five upstream units lack just one small function each: `RPGrpTexture`, `RPGrpProjectionObject`, `RPGrpModelResManager`, `RPSysFontManager` and `RPGrpShadowTexture`. Try those next.
  - Matched the missing functions in `RPGrpTexture` and `RPGrpShadowTexture`, so both upstream units now link. Overall: 36.02% matched, 29.36% linked.
  - Still open in that group: `RPGrpProjectionObject::LoadScnCamera` (the `ResAnmScn` local sits at `0xc`, not `0x8`; six shapes tried), `RPSysFontManager::LoadResFonts` (now matches; see below) and `RPGrpModelResManager::CreateData`, which now matches (see the table).
  - `RPGrpModelImplement`: declaring `pScnObj` and `size` first fixed the `idx` and `pName` `RPGrpModelG3D` constructors. The handle-only constructor still puts `size` at `0x10` instead of `0x8` after nine shapes, so the unit stays `NonMatching`.
  - `RPSysSaveDataMgr::existNandMemorySync` now matches: its inlined size counts 16 KB clusters, unlike `getUserBlockSize`'s 128 KB blocks (maybe an original bug). `initBanner` differs only in string label names. `update` (92.6%) is the unit's last real difference.
  - `RPSysSaveDataMgr::update` inlines `isErrorOccured` with one result register in the original and two in ours. Three rewrites of `isErrorOccured` didn't help.
  - `RPSysKokeshiManager::Reset` and its constructor now match: `DEFAULT_OUTPUT_ALPHA` is defined at the end of the .cpp, so MWCC loads it from `.sdata2` instead of folding it. Named the symbol. `SetMatColor` (87%) and `GetModelBaseScaleInvalidatedMtx` (57%) remain.
  - `RPSysParticleManager::SetParticleSize` (32 bytes): the original sets the flag, then loads `y` before `x`. Four copy shapes didn't match.
  - `RPSysResourceManager::LoadCompressed`: ours keeps `this + 0x10` in a saved register; the original recomputes it in the inlined `FindFile` loop. Three shapes didn't help.
  - Bowling: the destructors of `RPBowActiveBall`, `RPBowPinSetterModel`, `RPBowMotionBlur` and `RPBowAlleyModelManager` test `this` twice before calling `~RP_DEBUG_STUB_1`. That is an inline-destructor class in between. `bowling.h` now has `RPBowDebugObject` (placeholder name) for it, which fixed all four. `RPBowMotionBlur` is now 6/6 and linked; its `fn_801C3490` declaration needed `extern "C"`.
  - `RPBowActiveBall::RenderModelSet` (97.6%): the color bytes are r = bits 24-31 down to b = bits 8-15, then a. The helpers are `extern "C"`. Instruction scheduling still differs.
  - `RPBowManagerContext::LinkNpcLanes` and `UpdateNpcs` differ only in register allocation.
  - `RPGrpModelRfl::CalcBeforeDraw` now matches. The original reloads the flags in the `else` branch, which happens when the bit test and the reset go through inline helpers that take the flags by reference (`OnBit`, `SetBit`, `ResetBit` in an anonymous namespace). Only `DrawGX` (2300 bytes, 94.1%) is left in that unit.
  - `RPSysKokeshiIcon::Construct` differs only in register allocation. `EGG::CpuTexture::setColor` (I8 case) adds block + pixel in the other order; seven shapes didn't match.
  - `RPBowPowerThrowsRoundsLayout::Init` now matches with `PowerThrowsRoundPane* pPane = &mAnmPanes[i];` inside the loop and indexed `anmObjs[j]`. `Update` (98.3%) uses one more saved register than ours; the same loop change and three tail rewrites didn't help.
  - Linked seven units whose functions already all matched: `RPBowBallHistoryEntry`, `RPBowPerfectGameUI`, `runtime/global_destructor_chain`, `revolution/OS/__ppc_eabi_init`, `revolution/NWC24/NWC24StdApi`, `revolution/NWC24/NWC24Mime` and `revolution/VF/d_hash`. The US Rev 1 hash passes. These flags also apply to `RSPE01_00` (Rev 0), which I can't build here; if Rev 0 breaks, upstream may have left them `NonMatching` on purpose.
  - Fully matched but still failing the hash when linked (data or ordering differences): `RPGrpModelMisc`, `eggDrawPathBase`, `RPSysSceneCreator`, `revolution/CNT/cnt`, `NETVersion`, and the VF units `pf_entry`, `pf_path`, `d_vf_sys` and `nand_drv` (all four linked later on 2026-12-18). `RPGrpModelAnmImplement` and `eggController` hit undefined symbols (`eggController` needs `lbl_803982D8` and `lbl_803982FC`: the `TBuffer::checkRange` message and `"eggBuffer.h"`. `RPSysControllerMgr`'s inlined `checkRange` calls reference those strings inside `eggController`'s `.data`, so the original shares them between objects, while our object keeps them in a local pool. Linking `RPSysControllerMgr` from source at the same time might resolve it, but that unit isn't matched yet).
  - `NETVersion`: when linked, its 0x39-byte version string vanishes from `.data` (the section is 0x40 bytes short), though the object contains it.
  - `RPGrpModelMisc`: our object emits `__vt__14RPGrpModelMisc` as a global and `spExtension` in `.sdata`. In the original the vtable is a weak symbol in `RPGrpModelManager`'s `.data` (0x803BA3F8), and the unit has no `.data` or `.sdata` of its own.
  - Helper script for this: it flips one unit to `Matching`, builds, keeps the flip only if ninja succeeds and the SHA-1 passes. Check ninja's exit code, not only the hash: a failed link leaves the old DOL in place, which still passes.
  - `RPBowScoreLayout` is now matched and linked: `fn_80351424` was its destructor thunk, renamed `@12@__dt__16RPBowScoreLayoutFv` (scope weak). Many other 8-byte `fn_` symbols are probably thunks (`subi r3, r3, N; b X`, named `@N@X`), most in units that have no source yet.
  - Bowling pin managers. The original vtables at 0x803CA7C0 (`RPBowPowerThrowsPinManager`) and 0x803CA9D8 (`RPBowRegularPinManager`) show:
    - Both derive from `RPBowDebugObject` and `IRPGrpModelCallback`.
    - `RPBowDebugObject` has six virtuals at 0xC-0x20. The pin managers override 0xC-0x14; 0x18-0x20 are `fn_80316418`, `fn_803165D4` and `fn_803165D0`.
    - The old `CopyMatrices`/`CopyMatricesToModel` are the `EditWorldMtx` overrides (renamed in source and `symbols.txt`, thunks too).
    - `IRPGrpModelCallback`'s destructor is inline (the original has no symbol for it), so the header now defines it as `{}`.
    - `RPBowPowerThrowsPinManager::EditWorldMtx` copies `realMtx` to model 0 and `reflectionMtx` to model 1. Our old code always copied `realMtx`, a real behavior bug, now fixed.
    - That unit is now 10/10 and linked (later the same day): the stub `fn_80340304` moved to `RPBowObstacleManager.cpp`.
  - Bowling layout fixes from the vtables:
    - `RPBowBackgroundNpcManager` derives from `RPBowDebugObject` and `IRPSysHostIOSocket` (the old `unkPtr_0x04` was that vtable pointer). `NpcIdleState` derives from `IRPSysHostIOSocket` (the old `vtable` field). Its destructor and thunk now match.
    - `RPBowBallReturnRack` derives from the same two bases. `mModels` really starts at 0x8, so the old `mModels[index + 1]` and `pModelPair[1]` workarounds are gone. `fn_8034DC98` is its destructor.
  - Split boundary fix. In these bowling classes the 4-byte override for vtable slot 0x14 is the first function of its own unit, so these splits started 4 bytes late. Now `RPBowMotionBlur` starts at 0x8034D124 (`fn_8034D124` is its slot 0x14 stub; still linked) and `RPBowBallReturnRack` at 0x8034D4F0. `RPBowPowerThrowsPinManager`'s trailing `fn_80340304` is not explained by this: `RPBowObstacleManager` has no vtable, and the only caller (0x803415C0) is in a later unit.
  - 0x8034DD08 is `__sinit_\RPBowBackgroundNpcManager_cpp` (the `.ctors` entry points there). `@4@__dt__19RPBowBallReturnRackFv` at 0x8034DD0C sits in the `RPBowBackgroundNpcManager` range, so that unit seems to emit the rack's thunk.
  - Renamed four more `@12@__dt__` thunks (`RPBowNormalPinLayout`, `RPBowPowerThrowsPinLayout`, `RPBowTrainingLivesLayout`, `RPBowAimGuideLayout`). Moved the `RPBowAimGuideLayout`/`RPBowTrajectoryGuide` boundary to 0x803543A4: `fn_803543A4` is the trajectory guide's slot 0x14 stub, and that class also derives from `RPBowDebugObject`. Its destructor now matches.
  - Tip: to find a class's vtable, search the DOL for a word equal to its destructor's address. Slot 0x14 entries that point 4 bytes before a split start mean the boundary is off.
  - `RPBowTrainingLivesLayout::Init` now matches with the same per-iteration `&mAnmPanes[i]` pointer as the rounds layout. Its `Update` didn't respond to that change.
  - Overall now: 36.09% matched, 29.80% linked (560 of 845 files). The full build still hashes to `8bb42297…`.
  - Nothing committed yet. Weekly usage was 76% at this point.
  - Reviewed [Hottuck71/SportsRecomp](https://github.com/Hottuck71/SportsRecomp) (see References).
  - Nothing committed yet.

- **2026-12-18**
  - Set up the build in another Windows account. The working build and disc live in the checkout of the first account. Copied its `build/`, `.ninja_log`, `.ninja_deps` and `orig/RSPE01_01/sys/main.dol` here (all git-ignored). Python and ninja run from the folders of the first account.
  - After copying, run `touch build/tools/* build/compilers` and `ninja -t restat` on them. Otherwise ninja tries to re-download the tools and hits the ISP filter.
  - Matched `RP_DEBUG_STUB_2`, `RPUtlDebugStub3`, `RPUtlGameResourceMgr` and `RPUtlResourceManager` (16 functions), all linked. The full build still hashes to `8bb42297…`. Overall: 35.59% matched, 29.04% linked.
  - Tried more source shapes for `RPUtlRigid`'s three register-allocation holdouts. None matched. A local `f32 half = 0.5f` gets `getSpinQuat` closest.
  - Matched `RPUtlModelDebug` (8 functions, linked). Added `RPGrpModel::GetBoundingInfo` and `EGG::ModelBoundingInfo::setScale` (the field upstream calls `unk4`).
  - Decompiled `RPUtlDirMath`: 13 of 14 functions match, so it stays `NonMatching`. It holds the `RPUtlDir` basis type (three axis vectors), constant vectors and matrices, and basis/matrix helpers. Tennis uses it heavily. Only `Hermite` differs: the original keeps more values live and spills into f29–f31.
  - Matched `RPUtlModel` (6 functions). It stores a position, an `RPUtlDir` and a scale. Added `RPGrpModel::SetDrawScene` and `SetDrawGroup`. The ctor sets the position and scale one component at a time, and `Construct` takes the view number as an `s32`.
  - Matched `RPUtlKokeshi` (7), `RPUtl_801C4828` (7), `RPUtlDebugStub1` (11), `RPUtlDebugStub2` (13), `RPUtlBaseSequence` (11), `RPUtlRand` (data only) and `RPUtl_801C4704` (5). All link, and the full build still hashes to `8bb42297…`. Overall: 35.77% matched, 29.15% linked.
  - Several of these are release-stubbed debug classes with placeholder names (`RP_DEBUG_STUB_4` to `RP_DEBUG_STUB_7`). Their callers are in the Bowling, Boxing and Baseball scenes.
  - Matched `RPUtlViewClipper` (4) and `RPUtlObject` (21). Overall: 35.84% matched, 29.21% linked.
  - Matched `RPUtl_801C0D90` (11, now `RPUtlRigidCollider`: a rigid body with collision spheres). Decompiled `RPUtlMath` (15 of 21 match; still NonMatching).
  - Decompiled `RPUtlMapData` (3 of 4 match; `Relocate` differs in register allocation). Matched `RPUtlLyt` (30, linked): an `RPUtlObject` that wraps an `RPSysLayout` with animation and pane tables. Added two `RPGrpRenderer` statics it reads, `sCurrentViewID` and `sDrawPass` (names guessed). Overall: 35.97% matched, 29.31% linked.
  - Next: finish `RPUtlMath` (LerpBasis, SlerpMtx, RandF, RandI, ClampComponent, MakeVectorRotation), `RPUtlMapData::Relocate` and `Hermite`. Then `RPUtl_801BFEA8` (the `RPUtlCollider` class) and `RPUtlSimpleShadow`, which the new `RPGrpRenderer` statics may unblock. `RPSportsUtlModelRigid` needs the unsplit `RPSportsUtlModel` base first. All work is on branch `rputl-rigid-finish`, not yet merged or pushed.

- **2026-12-17**
  - Added the caveman skill ([juliusbrussee/caveman](https://github.com/juliusbrussee/caveman) v5.1.0, Apache-2.0) as project skills in `.claude/skills/caveman` and `.claude/skills/ultracave`.
  - CLAUDE.md now turns caveman on by default for chat replies. Files, commits and docs stay in plain prose.
  - Not installed: the upstream plugin, hooks, statusline and proxy. Those change user-level settings, not this repo.

- **2026-12-16 (evening)**
  - Checked ogws_info for RPUtility names: none for `RPUtlAccAnalyzer` or `RPUtlRigid`, so the guessed names stay.
  - Decompiled `RPUtlRigid.cpp` on branch `rputl-rigid`: header, 14 symbol names, 10 of 13 functions byte-matching. The unit stays `NonMatching` until `getSpinQuat` (89%), `collide` (96.8%) and `collideVelocity` (96.4%) match; they differ only in register allocation.
  - The full build still hashes to `8bb42297…`. Progress: RPUtility 9.2% (48/446 functions); overall 35.56% matched.
  - Next: finish those three functions (or ask for help on decomp.me). Both branches are merged into `master` and pushed.

- **2026-12-16 (later)**
  - Matched `RPUtlAccAnalyzer.cpp` (31 functions) on branch `rputl-acc-analyzer` and marked it `Matching`. The full build still hashes to `8bb42297…`.
  - Named its 37 symbols in `symbols.txt`. Its rest-acceleration vector is a global that Boxing also reads, so it is `RPUtlAccAnalyzer::sRestAcc`.
  - Progress: RPUtility 2.3% to 5.7% (38/446 functions); overall 35.48% matched, 29.01% linked.
  - Next: merge the branch, then another small RPUtility unit (`RPUtlRigid` is next to it in the DOL).

- **2026-12-16**
  - Identified the owner's dump as US Rev 1 from the header and the `main.dol` hash, and copied it into `orig/RSPE01_01/`.
  - The ISP filter blocked the compiler download until the owner paused it. After that, the full build matched the original SHA-1.
  - Next: phase 0's tool setup (objdiff GUI, Ghidra and its loader), then phase 1, the first matches.
- **2026-12-15**
  - Researched decomp and porting routes and chose the source-port route to Quest 3.
  - Cloned ogws with full history, created this private repo and pushed it.
  - Removed upstream CI.
  - Installed Python and ninja and verified that configure and dtk work.
  - Started HANDOFF.md and ROADMAP.md.
  - Next: the owner dumps the disc and runs the first full `ninja` build.
