# Roadmap

The path from the ogws matching decompilation to native Wii Sports on Meta Quest 3.
Current state and blockers live in [HANDOFF.md](HANDOFF.md). Tick items here as they land, and add a dated line to the handoff log.

_Last updated: 2026-12-21_

The phases run in order, except that phases 4 and 5 can start once phase 3 has one sport playable.
Ordering principle: decompile bottom-up (shared libraries before sports), and within each sport do **camera and input code first**, because the VR layer hooks them.

## Phase 0: Environment

- [x] Fork ogws with full history into a private repo, keeping the `upstream` remote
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

- [ ] **RP Utility**: 66.6% matched, 31.0% linked, 77 KB
  - [x] `RPUtlLytBase` (split into four units, all linked), `RPUtlLytFrameCursor::UpdateFrame`, `RPUtlMath::ClampComponent`/`MakeVectorRotation`, `RPUtlCollisionChecker::NextSphere` (2026-12-21)
  - [x] `RPUtlAccAnalyzer`
  - [ ] `RPUtlRigid` (10/13 functions)
  - [x] `RPUtlObject`, `RPUtlViewClipper`, `RPUtlModel`, `RPUtlKokeshi`, `RPUtlBaseSequence`, `RPUtlLyt`, `RPUtlRigidCollider` (`RPUtl_801C0D90`) and the debug stubs
  - [x] `RPUtlSimpleShadow`, `RPSportsUtlModel`
  - [ ] `RPSportsUtlModelRigid`, `RPUtl_801BFEA8` (`RPUtlCollider`)
  - [ ] `RPUtlMath` (17/21), `RPUtlDirMath` (13/14), `RPUtlMapData` (3/4), `RPUtlLytFrameCursor` (12/13), `RPUtl_801BFEA8` (5/7), `RPSportsUtlModelRigid` (98.8%)
  - [x] `RPUtlLoadSaveDataScene`, `RPUtlLytButton` (`RPUtl_801CB500`), `RPUtl_801C72E8`, `RPUtl_801C734C` (2026-12-20)
  - [ ] `RPUtlCollisionModel` (0/3, all above 93%), `RPUtlCollisionChecker` (8/10), `RPUtlDohGraphSun` (7/9), `RPUtlLytFrameCursorCircle` (9/10), `RPUtl_801C67B8` (3/5), `RPUtl_801C73B0` (20/21), `RPUtl_801CBB98` (2/3)
- [ ] **RP Sports Common**: 5.0% matched, 4.0% linked, 286 KB; players, Miis, shared sports logic
  - [x] `RPSportsAppMiiManager`, `RPSysKokeshiHead`, `RPSportsBodyManager`, `RPSportsChallengeLyt`, `RPSportsNWC24Manager`, `RPSportsStaticMem`, `RPSportsMenuBgModel`, `RPPartyMenuBgModel`, `RPSysBootScene`, `RPSports_801CDD90` (2026-12-20)
  - [x] `RPSportsRecordLyt` linked; `RPSportsKokeshiLyt::Init` (2026-12-21)
  - [ ] `RPSportsPlayerIntroLyt` (13/14), `RPSportsKokeshiLyt` (7/8), `RPSportsKokeshiLytDebug` (vtable), `RPSportsButtonA`, `RPSports_801E74FC`
  - [ ] The large units: `RPSysLytPlayerSelect`, `RPSports_801DF984`, `RPSysLytMenuFrame`, `RPSysPlayerSelectScene`, `RPSports_801E7EB4`, `RPSports_801E51B4`, `RPSysMenuKokeshiMgr`, `RPSysNunchukCheckScene`, `RPSysLytRimoconEntry`, and `RPSportsCommon_unsplit` (172 KB)
- [ ] Finish the RP Kernel / System / Graphics gaps the sports depend on
  - [x] `RPGrpTexture`, `RPGrpShadowTexture`, `RPGrpModelResManager` (2026-12-18)
  - [x] `RPSysFontManager` (2026-12-18)
  - [ ] `RPGrpProjectionObject` (one function, stack order only), `RPGrpModelImplement` (one constructor)
- [x] Daily sync that fetches upstream and chosen forks, merges what applies cleanly and reports progress for each (`tools/daily_sync.py`, 2026-12-21)
- [ ] Adopt upstream's full re-split (#183): port our matched functions onto its units and names, so upstream and kiwi515 merge cleanly again. Plan: [docs/port_upstream_split.md](docs/port_upstream_split.md)
  - [x] Step 0: merge commit on `port/upstream-split` and `tools/compare_reports.py` (2026-12-21)
  - [x] Areas A–D (Kernel/System/Graphics, Utility, Sports Common, Bowling), merged into `port/upstream-split` (2026-12-21)
  - [x] Link the Bowling units left unlinked: `RPBowDebugObject` vtable; PinModelNagitaoshi, Gate, ThrowLine and WaitPlayer link (2026-12-21)
  - [x] `RPBowLytScore::Calc` from 99.65% to 100%, then link `RPBowLytScore` (2026-12-21)
  - [x] E: merge kiwi515, then fast-forward `master` to the port (2026-12-21)

**Exit:** both libraries complete enough that a sport scene compiles without guessed `extern`s.

## Phase 3: First sport — Bowling

Bowling is chosen because it is furthest along (6.6%) and its VR camera is simple: you stand at the lane.

- [ ] Review upstream PR #176 (`RPBowManagerContext`) and the split refinements from #170
- [ ] Camera classes
- [ ] Input and swing handling
- [ ] The rest of `RPBowScene`, to 100% `Matching`, or `Equivalent` where matching stalls
  - [x] Class bases from the vtables (`RPBowDebugObject`, `IRPSysHostIOSocket`), destructor thunk names and four split boundaries; linked `RPBowMotionBlur`, `RPBowScoreLayout`, `RPBowBallHistoryEntry` and `RPBowPerfectGameUI` (2026-12-18)
  - [x] Linked `RPBowTrajectoryGuide`; `RPBowAimGuideLayout::Calc` and `RPBowPowerThrowsPinLayout::Update` above 99.5% (2026-12-18)
  - [x] Linked `RPBowPowerThrowsPinManager` and the new `RPBow_80329350` (lane BVH queries); new `RPBowScoreManager` source at 2 of 4, with the real frame layout (2026-12-18)
  - [x] New source for `RPBowCameraController` (6 of 7 methods), the Wii Remote wrapper `RPBow_80347574` (20 of 23), `RPBowSceneDirector` (4 of 7), `RPBowPlayerLaneNpc` (3 of 7), the NPC idle state machine `RPBow_8034C95C` (2 of 3), `RPBow_8034656C` (4 of 8), the layout manager `RPBow_8034F710` (5 of 12), the score layout draw helpers `RPBow_803501D8` (3 of 4), `RPBow_8033A558` (3 of 6), `RPBowGameModeState` (5 of 8), `RPBowNpcContext` (6 of 13), `RPBow_80329658` (3 of 11), `RPBow_80327F0C` (2 of 10), `RPBowLaneDataHolder` (6 of 23), `RPBowSwing` (5 of 7), `RPBowCameraTransform` (3 of 8), `RPBowSceneObjectManager` (7 of 16), small helpers in `RPBow_80340C34`, `RPBow_803381DC`, `RPBow_803363D0`, `RPBow_80320EFC`, `RPBow_80313028`, `RPBow_80323790`, `RPBowGameManager` and `RPBow_803433E4`, the relocation helper in the new `RPBow_803349E0`, and `CalculateNpcThrowVelocity` (98.8%); not linked yet (2026-12-18)
  - [x] Bowling at 22.8% matched (464 of 629 functions) after three rounds of parallel sessions: game manager steps, scene director, render and fade passes, layout capture, sound volume helpers, collision searches and pin unit functions; still 7 of 55 files linked (2026-12-18)

**Exit:** all of Bowling builds from source (with `--non-matching` allowed).

## Phase 4: PC source port, flat screen

- [ ] Decide where the port lives: a `port/` directory in this repo, a branch, or a separate repo
- [ ] Build ogws game code with Clang/MSVC outside CodeWarrior. Remove MWCC pragmas, inline asm and paired-single intrinsics.
- [ ] Integrate Aurora for GX, DVD (disc image via nod) and CARD/NAND saves
- [ ] Shim the RVL SDK surface the game calls: OS, VI, AX audio, WPAD/KPAD
- [ ] Endianness: byte-swap asset and file loads (big-endian to little-endian)
- [ ] 64-bit: fix 4-byte pointer assumptions in structs and file formats
- [ ] Stub or fill code that isn't decompiled yet, so the game boots to Bowling
- [ ] Check behavior against Dolphin, frame by frame

**Exit:** Bowling playable on PC from source, with mouse or gamepad as the Wii Remote.

## Phase 5: Quest 3

- [ ] Android NDK build and APK, sideloaded via SideQuest/adb; on-device disc import
- [ ] OpenXR session and swapchains in the GX layer (Vulkan or GLES, multiview stereo)
- [ ] Split the fixed 60 Hz game tick from the 72–120 Hz display. Render the latest state with fresh head poses each frame.
- [ ] WPAD/KPAD shim fed by the Touch controllers' poses: accelerometer from motion, IR pointer from aim
- [ ] Bowling VR camera: a head-tracked first-person view at the lane
- [ ] Profile on the XR2 Gen 2: draw calls doubled for stereo, frame-time budget
- [ ] Optional baseline: compare the feel against DolphinXR

**Exit:** Bowling playable in VR, standalone on Quest 3.

## Phase 6: Remaining sports and polish

- [ ] Tennis, Golf, Baseball, Boxing: each repeats phase 3 (decomp), then its VR camera and controls
- [ ] Training modes, menus, Mii channel data, saves
- [ ] Comfort options: seated/standing, snap turn, vignette; passthrough for setup
- [ ] Distribution: bring-your-own-disc only; never ship game code or assets

## Risks to watch

- **Scale.** Each sport is 230–300 KB of code, and Tennis alone is about 1,045 functions. Expect months per sport.
- **Wii-specific input and audio.** Aurora's README doesn't list WPAD, IR pointer or AX support, so expect to write it.
- **Upstream divergence.** The longer the spin-off goes without merging upstream, the more expensive each merge gets.
- **Legal.** The source repo and bring-your-own-disc pattern is the norm, but untested in court. Keep the repo private and never commit game files.
