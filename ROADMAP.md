# Wii Sports decompilation roadmap

The plan for the matching decompilation of Wii Sports (US Rev 1). A native port will be a separate repository; its phases are kept in [docs/future_port_notes.md](docs/future_port_notes.md).
Current state and blockers live in [HANDOFF.md](HANDOFF.md). Tick items here as they land, and add a dated line to the handoff log.

_Last updated: 2026-12-23_

The phases run in order. Decompile bottom-up: shared libraries before sports.

## Phase 0: Environment

- [x] Fork ogws with full history into its own repo, keeping the `upstream` remote
- [x] Remove the upstream CI that can't run here
- [x] Install Python 3.12 and ninja; confirm `configure.py` and the dtk download work
- [x] Dump your own disc (US Rev 1) into `orig/RSPE01_01/`
- [x] First full `ninja` build passes the SHA-1 check, and `objdiff.json` is generated
- [ ] Set up objdiff, plus Ghidra with the GameCube loader and the ogws_info `.map`
- [ ] Decide whether to add CI to this repo. It would need a self-hosted runner or a private build image that holds the game files.

**Exit:** a clean matching build on this machine.

## Phase 1: Learn the workflow

- [x] Match 5–10 small functions in already-split RP units with objdiff (`RPUtlAccAnalyzer`, 31 functions, 2026-12-16)
- [x] Learn the `splits.txt` / `symbols.txt` workflow (dtk-template docs) by splitting one new unit
- [ ] Write up the project's conventions (headers, naming, `Matching` / `NonMatching` / `Equivalent`) for later sessions

**Exit:** a unit split, matched and linked without help.

## Phase 2: Shared foundations

- [ ] **RP Utility**: 93.25% matched, 80.53% linked (446/450 functions, 44/47 units), 76 KB (2026-12-23)
  - [x] `RPUtlLytBase` (split into four units, all linked), `RPUtlLytFrameCursor::UpdateFrame`, `RPUtlMath::ClampComponent`/`MakeVectorRotation`, `RPUtlCollisionChecker::NextSphere` (2026-12-21)
  - [x] `RPUtlAccAnalyzer`
  - [ ] `RPUtlRigid` (11/13 functions)
  - [x] `RPUtlObject`, `RPUtlViewClipper`, `RPUtlModel`, `RPUtlKokeshi`, `RPUtlBaseSequence`, `RPUtlLyt`, `RPUtlRigidCollider` (`RPUtl_801C0D90`) and the debug stubs
  - [x] `RPUtlSimpleShadow`, `RPSportsUtlModel`
  - [ ] `RPSportsUtlModelRigid`, `RPUtl_801BFEA8` (`RPUtlCollider`)
  - [ ] `RPUtlMath` (17/21), `RPUtlDirMath` (13/14), `RPUtlLytFrameCursor` (12/13), `RPUtl_801BFEA8` (5/7), `RPSportsUtlModelRigid` (98.8%)
  - [x] `RPUtlLoadSaveDataScene`, `RPUtlLytButton` (`RPUtl_801CB500`), `RPUtl_801C72E8`, `RPUtl_801C734C` (2026-12-20)
  - [ ] `RPUtlCollisionModel` (0/3, all above 93%), `RPUtlCollisionChecker` (8/10), `RPUtlDohGraphSun` (7/9), `RPUtlLytFrameCursorCircle` (9/10), `RPUtl_801C67B8` (3/5), `RPUtl_801C73B0` (20/21), `RPUtl_801CBB98` (2/3)
- [ ] **RP Sports Common**: 97.03% matched, 77.00% linked (1,183/1,193 functions, 70/77 units), 286 KB (2026-12-23); players, Miis, shared sports logic
  - [x] `RPSportsAppMiiManager`, `RPSysKokeshiHead`, `RPSportsBodyManager`, `RPSportsChallengeLyt`, `RPSportsNWC24Manager`, `RPSportsStaticMem`, `RPSportsMenuBgModel`, `RPPartyMenuBgModel`, `RPSysBootScene`, `RPSports_801CDD90` (2026-12-20)
  - [x] `RPSportsRecordLyt` linked; `RPSportsKokeshiLyt::Init` (2026-12-21)
  - [x] `RPSportsLytPlayerChange` (was `RPSportsPlayerIntroLyt`) matched and linked (2026-12-21)
  - [ ] `RPSportsLytBwgGlfScorecard` (was `RPSportsKokeshiLyt` plus its debug class): `Calc` at 99.78% (one saved-register swap); data and vtable match
  - [x] `RPSportsLytAButton` (was `RPSportsButtonA`), `RPSports_801E74FC`
  - [x] Round 2 wrote source for all the large units; 63 of 77 units link (2026-12-22)
  - [ ] The last 14 units, most of them one function short. See Open follow-ups in [HANDOFF.md](HANDOFF.md)
  - [x] The large units, by their old names: `RPSysLytPlayerSelect`, `RPSports_801DF984`, `RPSysLytMenuFrame`, `RPSysPlayerSelectScene`, `RPSports_801E7EB4`, `RPSports_801E51B4`, `RPSysMenuKokeshiMgr`, `RPSysNunchukCheckScene`, `RPSysLytRimoconEntry`, and `RPSportsCommon_unsplit` (172 KB)
- [ ] Finish the RP Kernel / System / Graphics gaps the sports depend on
  - [x] RP System: 24 of 24 units linked (2026-12-22)
  - [x] RP Kernel: 49 of 49 units linked (2026-12-23)
  - [ ] RP Graphics: `RPGrpModelRfl` (38/39); the other 26 units are linked (2026-12-23)
  - [x] RP Audio: 7 of 7 units linked (2026-12-23)
  - [x] `RPGrpTexture`, `RPGrpShadowTexture`, `RPGrpModelResManager` (2026-12-18)
  - [x] `RPSysFontManager` (2026-12-18)
  - [x] `RPGrpProjectionObject` matched and linked (2026-12-21)
  - [x] `RPGrpModelImplement` (2026-12-23)
- [x] Daily sync that fetches upstream and chosen forks, merges what applies cleanly and reports progress for each (`tools/daily_sync.py`, 2026-12-21)
- [ ] Adopt upstream's full re-split (#183): port our matched functions onto its units and names, so upstream and kiwi515 merge cleanly again. Plan: [docs/port_upstream_split.md](docs/port_upstream_split.md)
  - [x] Step 0: merge commit on `port/upstream-split` and `tools/compare_reports.py` (2026-12-21)
  - [x] Areas A–D (Kernel/System/Graphics, Utility, Sports Common, Bowling), merged into `port/upstream-split` (2026-12-21)
  - [x] Link the Bowling units left unlinked: `RPBowDebugObject` vtable; PinModelNagitaoshi, Gate, ThrowLine and WaitPlayer link (2026-12-21)
  - [x] `RPBowLytScore::Calc` from 99.65% to 100%, then link `RPBowLytScore` (2026-12-21)
  - [x] E: merge kiwi515, then fast-forward `master` to the port (2026-12-21)

**Exit:** both libraries complete enough that a sport scene compiles without guessed `extern`s.

## Phase 3: First sport — Bowling

Bowling comes first because it was furthest along when this fork started.

- [ ] Review upstream PR #176 (`RPBowManagerContext`) and the split refinements from #170
- [ ] Camera classes: `RPBowDirector` and `RPBowCameraData` linked; `RPBowCamera` is one function short (2026-12-22)
- [ ] Game sequences: real classes; Nagitaoshi and Editor linked, Standard and Challenge one function short each (2026-12-22)
- [ ] Input and swing handling: the swing analyzer `RPBowAccAnalyzer` and `RPBowRemote` linked, `RPBowCtrl` at 7 of 10 functions (2026-12-22)
- [ ] The rest of `RPBowScene`, to 100% `Matching`, or `Equivalent` where matching stalls
  - [x] Class bases from the vtables (`RPBowDebugObject`, `IRPSysHostIOSocket`), destructor thunk names and four split boundaries; linked `RPBowMotionBlur`, `RPBowScoreLayout`, `RPBowBallHistoryEntry` and `RPBowPerfectGameUI` (2026-12-18)
  - [x] Linked `RPBowTrajectoryGuide`; `RPBowAimGuideLayout::Calc` and `RPBowPowerThrowsPinLayout::Update` above 99.5% (2026-12-18)
  - [x] Linked `RPBowPowerThrowsPinManager` and the new `RPBow_80329350` (lane BVH queries); new `RPBowScoreManager` source at 2 of 4, with the real frame layout (2026-12-18)
  - [x] New source for `RPBowCameraController` (6 of 7 methods), the Wii Remote wrapper `RPBow_80347574` (20 of 23), `RPBowSceneDirector` (4 of 7), `RPBowPlayerLaneNpc` (3 of 7), the NPC idle state machine `RPBow_8034C95C` (2 of 3), `RPBow_8034656C` (4 of 8), the layout manager `RPBow_8034F710` (5 of 12), the score layout draw helpers `RPBow_803501D8` (3 of 4), `RPBow_8033A558` (3 of 6), `RPBowGameModeState` (5 of 8), `RPBowNpcContext` (6 of 13), `RPBow_80329658` (3 of 11), `RPBow_80327F0C` (2 of 10), `RPBowLaneDataHolder` (6 of 23), `RPBowSwing` (5 of 7), `RPBowCameraTransform` (3 of 8), `RPBowSceneObjectManager` (7 of 16), small helpers in `RPBow_80340C34`, `RPBow_803381DC`, `RPBow_803363D0`, `RPBow_80320EFC`, `RPBow_80313028`, `RPBow_80323790`, `RPBowGameManager` and `RPBow_803433E4`, the relocation helper in the new `RPBow_803349E0`, and `CalculateNpcThrowVelocity` (98.8%); not linked yet (2026-12-18)
  - [x] Bowling at 22.8% matched (464 of 629 functions) after three rounds of parallel sessions: game manager steps, scene director, render and fade passes, layout capture, sound volume helpers, collision searches and pin unit functions; still 7 of 55 files linked (2026-12-18)
  - [x] Single-function round: linked `RPBowSequenceEditor`, `RPBowNPCManager`, `RPBowLaneManager`, `RPBowPinsetterLane`, `RPBowLytPin`, `RPBowLytPinNagitaoshi` and `RPBowNPCBall`; six more Bowling functions above 99.6% (2026-12-21)
  - [x] Near-miss round 2: linked `RPBowSound` and `RPBowLytMoveExplain`; `RPBowLytCount`, `RPBowLytCountNagitaoshi`, `RPBowField` and `RPBowBallModel` remain, each one register or scheduling swap away (2026-12-21)
  - [x] Near-miss round 3: linked `RPBowLytCount`; `RPBowLytCountNagitaoshi`, `RPBowField` and `RPBowBallModel` remain (2026-12-21)
  - Now: 87.84% matched, 67.12% linked (615/628 functions, 42/52 units) (2026-12-23)
  - [x] Bowling round: 86.63% matched and 56.75% linked, 39 of 52 units; 17 functions left in 13 units (2026-12-22)

**Exit:** all of Bowling builds from source (with `--non-matching` allowed).

## Phase 4: Remaining sports and shared scenes

- [ ] Sports Common (shared by every sport): 70 of 77 units linked (2026-12-23)
- [ ] Tennis
  - [x] First round: 87.28% matched and 56.09% linked, 56 of 75 units, 970 of 1,045 functions (2026-12-22)
  - [x] Write the units without a source: camera manager, demo camera control, player manager (2026-12-23)
  - [ ] Finish the remaining units (listed in HANDOFF.md)
  - Now: 97.39% matched, 77.63% linked (1,037/1,045 functions, 69/75 units) (2026-12-23)
- [ ] Baseball: 97.96% matched, 67.02% linked (1,261/1,271 functions, 41/48 units) (2026-12-23)
- [ ] Golf: 95.62% matched, 62.82% linked (982/994 functions, 63/72 units) (2026-12-23)
- [ ] Boxing: 79.86% matched, 36.75% linked (841/884 functions, 30/46 units) (2026-12-23)
- [ ] Training modes, menus, Mii channel data, saves
- [ ] Keep the project bring-your-own-disc: never commit game code or assets

## Libraries

Not part of the original order, but needed for a complete match.

- [ ] NW4R: 95.32% matched, 89.89% linked (2,240/2,250 functions, 185/191 units) (2026-12-23)
- [ ] EGG: 95.13% matched, 87.41% linked (845/851 functions, 79/84 units) (2026-12-23)
- [ ] RVL SDK: 82.03% matched, 74.97% linked (2,525/2,870 functions, 284/359 units) (2026-12-23)
  - [x] GX and VI (2026-12-23)
  - [ ] Bluetooth (`revolution/BTE`): split into its original files, 65 of 66 linked; `uusb_ppc` is left (2026-12-23)

## Risks to watch

- **The last few percent.** The near misses differ by a few registers or instructions, and one of them keeps a whole unit from linking. Some have resisted more than a hundred source forms.
- **Upstream divergence.** The longer the spin-off goes without merging upstream, the more expensive each merge gets.
- **Legal.** The source repo and bring-your-own-disc pattern is the norm, but untested in court. Never commit game files.
