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

- [ ] **RP Utility**: 99.48% matched, 94.58% linked (449/450 functions, 46/47 units), 76 KB (2026-12-23)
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
  - Now: 88.41% matched, 67.12% linked (616/628 functions, 42/52 units) (2026-12-23)
  - [x] Bowling round: 86.63% matched and 56.75% linked, 39 of 52 units; 17 functions left in 13 units (2026-12-22)

**Exit:** all of Bowling builds from source (with `--non-matching` allowed).

## Phase 4: Remaining sports and shared scenes

- [ ] Sports Common (shared by every sport): 70 of 77 units linked (2026-12-23)
- [ ] Tennis
  - [x] First round: 87.28% matched and 56.09% linked, 56 of 75 units, 970 of 1,045 functions (2026-12-22)
  - [x] Write the units without a source: camera manager, demo camera control, player manager (2026-12-23)
  - [ ] Finish the remaining units (listed in HANDOFF.md)
  - Now: 98.57% matched, 91.22% linked (1,042/1,045 functions, 72/75 units) (2026-12-23)
- [ ] Baseball: 99.17% matched, 92.01% linked (1,268/1,271 functions, 46/48 units) (2026-12-23)
- [ ] Golf: 97.00% matched, 67.33% linked (987/994 functions, 66/72 units) (2026-12-23)
- [ ] Boxing: 84.94% matched, 45.04% linked (856/884 functions, 33/46 units) (2026-12-23)
- [ ] Training modes, menus, Mii channel data, saves
- [ ] Keep the project bring-your-own-disc: never commit game code or assets

## Libraries

Not part of the original order, but needed for a complete match.

- [ ] NW4R: 96.36% matched, 92.28% linked (2,243/2,250 functions, 186/191 units) (2026-12-23)
- [ ] EGG: 96.11% matched, 91.30% linked (847/851 functions, 80/84 units) (2026-12-23)
- [ ] RVL SDK: 97.17% matched, 89.23% linked (2,854/2,868 functions, 352/360 units) (2026-12-23)
  - [x] GX and VI (2026-12-23)
  - [x] Bluetooth (`revolution/BTE`): split into its original files, all 66 linked (2026-12-23)

<!-- endgame:start (written by tools/endgame.py) -->
## Endgame: what is left

45 units do not link yet, and 65 of their functions do not match (2026-12-23). What differs in them: registers only 32, order only 25, other instructions 3, size differs 5. The units where one match links the most code come first. For the number of lines that differ in each function, run `python tools/match.py triage`.

| Unit | Code | Open functions |
| --- | ---: | --- |
| `revolution/WPAD/WPAD` | 30,284 | `WPADiRetrieveChannel` (registers only) |
| `Pack/RPSports/RPSportsCommon/RPSportsWipeText3D` | 19,700 | `Calc__19RPSportsText3DScoreFv` (registers only) |
| `Pack/RPSports/RPGolScene/RPGolBall` | 17,000 | `DrawShadow__9RPGolBallFv` (other instructions) |
| `Pack/RPSports/RPSportsCommon/RPSportsPhysicalGraph` | 15,892 | `MergeMonths__21RPSportsPhysicalGraphFv` (order only) |
| `Pack/RPSports/RPBsbScene/RPBsbJudge` | 14,568 | `IsFoulEnd__10RPBsbJudgeFi` (registers only) |
| `Pack/RPSports/RPGolScene/RPGolKCol` | 13,920 | `VisitColumn__9RPGolKColFPUcUlUlUlUl` (registers only) |
| `Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectMgr` | 13,064 | `PlaceMiis__23RPSportsPlayerSelectMgrFi` (registers only) |
| `revolution/KPAD/KPAD` | 12,452 | `read_kpad_dpd` (registers only) |
| `Pack/RPSports/RPBoxScene/RPBoxGlove` | 12,328 | `CalcMotion__10RPBoxGloveFv` (registers only) |
| `Pack/RPSports/RPBoxScene/RPBoxBoxer` | 60,672 | `Calc__Q210RPBoxBoxer3ArmFv` (registers only)<br>`Calc__Q210RPBoxBoxer8BlendMgrFv` (registers only)<br>`VF_0x18__10RPBoxBoxerFv` (registers only)<br>`CollideBoxer__10RPBoxBoxerFP10RPBoxBoxeri` (registers only)<br>`TouchArm__Q210RPBoxBoxer3ArmFPQ210RPBoxBoxer3Arm` (order only) |
| `Pack/RPSports/RPBoxScene/RPBoxField` | 10,136 | `Calc__Q210RPBoxField4RopeFv` (order only) |
| `Pack/RPSports/RPBowScene/RPBowCamera` | 9,968 | `fn_8031A0E0` (size differs) |
| `nw4r/lyt/lyt_window` | 9,784 | `DrawFrame__Q34nw4r3lyt6WindowFRCQ34nw4r4math4VEC2RCQ44nw4r3lyt6Window5FrameRCQ34nw4r3lyt15WindowFrameSizeUc` (registers only) |
| `Pack/RPSports/RPBoxScene/RPBoxCameraNormal` | 8,384 | `CalcFollow__17RPBoxCameraNormalFv` (order only) |
| `Pack/RPSports/RPGolScene/RPGolPlayer` | 15,332 | `SetStance__11RPGolPlayerFRC9RPGolVec3i` (order only)<br>`FindStance__11RPGolPlayerCFP9RPGolVec3` (order only) |
| `Pack/RPSports/RPBoxScene/RPBoxLifeRing` | 7,628 | `Calc__13RPBoxLifeRingFi` (registers only) |
| `Pack/RPSports/RPBowScene/RPBowObjManager` | 14,464 | `fn_80316C7C` (other instructions)<br>`fn_80318EB0` (registers only) |
| `Pack/RPSports/RPBoxScene/RPBoxCtrlCpu` | 21,064 | `StateWatch__12RPBoxCtrlCpuFiff` (order only)<br>`StateAttack__12RPBoxCtrlCpuFiff` (order only)<br>`Think__12RPBoxCtrlCpuFv` (registers only) |
| `nw4r/ef/ef_animcurve` | 18,308 | `AnimCurveExecuteU8__Q24nw4r2efFPUcPUcUlUsUl` (order only)<br>`AnimCurveExecuteRotate__Q24nw4r2efFPUcPfUlUsUl` (order only)<br>`AnimCurveExecuteF32__Q24nw4r2efFPUcPfUlUsUl` (order only) |
| `Pack/RPSports/RPTnsScene/RPTnsPole` | 5,708 | `CollideBall__9RPTnsPoleFP9RPTnsBalli` (registers only) |
| `Pack/RPSports/RPSportsCommon/RPSportsPlayer` | 5,624 | `SetTrainingMedal__14RPSportsPlayerFUcii` (registers only) |
| `Pack/RPSports/RPGolScene/RPGolCameraPlace` | 5,304 | `Start__16RPGolCameraPlaceFv` (registers only) |
| `Pack/RPSports/RPBowScene/RPBowScene` | 10,600 | `OnUserDraw__10RPBowSceneFv` (order only)<br>`OnReset__10RPBowSceneFv` (registers only) |
| `MSL/strtold` | 5,240 | `__strtold` (size differs) |
| `Pack/RPSports/RPBowScene/RPBowCtrl` | 10,300 | `fn_80320EFC` (registers only)<br>`fn_8032212C` (registers only) |
| `Pack/RPSports/RPBowScene/RPBowKCol` | 5,072 | `fn_803349E0` (registers only) |
| `Pack/RPSports/RPBoxScene/RPBoxCtrl` | 4,716 | `CalcRumble__9RPBoxCtrlFv` (registers only) |
| `Pack/RPGraphics/RPGrpModelRfl` | 4,428 | `DrawGX__13RPGrpModelRflFPC12RFLCharModelUlUl8_GXColorbb` (order only) |
| `Pack/RPUtility/RPUtlRigid` | 4,256 | `collideVelocity__10RPUtlRigidFRCQ34nw4r4math4VEC3fff` (order only) |
| `Pack/RPSports/RPBoxScene/RPBoxPosition` | 4,216 | `CalcMove__13RPBoxPositionFv` (order only) |
| `revolution/AXFX/AXFXReverbHiExpDpl2` | 4,092 | `AXFXReverbHiExpCallbackDpl2` (registers only) |
| `egg/gfxe/eggModelBoundingInfo` | 4,032 | `calc__Q23EGG17ModelBoundingInfoFv` (order only) |
| `Pack/RPSports/RPSportsCommon/RPSportsLytBwgGlfScorecard` | 4,020 | `Calc__26RPSportsLytBwgGlfScorecardFPC17RPSportsLayoutArg` (order only) |
| `revolution/AXFX/AXFXReverbHiExp` | 3,888 | `AXFXReverbHiExpCallback` (registers only) |
| `egg/gfxe/eggDrawPathDOF` | 6,620 | `internalDrawStandard__Q23EGG11DrawPathDOFFUs` (order only)<br>`internalDrawLite__Q23EGG11DrawPathDOFFUs` (registers only) |
| `Pack/RPSports/RPTnsScene/RPTnsMiiManager` | 6,436 | `CreateVs__15RPTnsMiiManagerFv` (size differs)<br>`LoadResourceTraining__15RPTnsMiiManagerFv` (other instructions) |
| `Pack/RPSports/RPBsbScene/RPBsbDrawManager` | 6,288 | `CalcState2__16RPBsbDrawManagerFv` (registers only)<br>`CalcState1__16RPBsbDrawManagerFv` (registers only) |
| `revolution/WPAD/WPADHIDParser` | 19,124 | `__a1_37_data_type` (registers only)<br>`getDevConfig` (order only)<br>`__a1_3f_data_type` (order only)<br>`__a1_3e_data_type` (order only)<br>`__parse_dpd_data` (order only)<br>`__a1_33_data_type` (registers only)<br>`__a1_36_data_type` (order only) |
| `nw4r/ef/emform/ef_cylinder` | 1,972 | `EmissionSub__Q34nw4r2ef19EmitterFormCylinderFPQ34nw4r2ef7EmitterPQ34nw4r2ef15ParticleManageriUlPfUsfPCQ34nw4r4math5MTX34fffffff` (size differs) |
| `Pack/RPSports/RPBowScene/RPBowLytCountNagitaoshi` | 1,472 | `Calc__23RPBowLytCountNagitaoshiFPC17RPSportsLayoutArg` (registers only) |
| `nw4r/ef/emform/ef_disc` | 1,320 | `Emission__Q34nw4r2ef15EmitterFormDiscFPQ34nw4r2ef7EmitterPQ34nw4r2ef15ParticleManageriUlPfUsfPCQ34nw4r4math5MTX34` (size differs) |
| `Pack/RPSports/RPBowScene/RPBowBallModel` | 1,136 | `Draw__14RPBowBallModelFPQ34nw4r4math5MTX34` (order only) |
| `revolution/NdevExi2AD/DebuggerDriver` | 820 | `DBInitInterrupts` (order only) |
| `Pack/RPSports/RPBowScene/RPBowField` | 816 | `Draw__10RPBowFieldFPQ34nw4r4math5MTX34` (registers only) |
| `Pack/RPSports/RPTnsScene/RPTnsTarget` | 8,680 | none: its data or the order of its functions differs |
<!-- endgame:end -->

## Risks to watch

- **The last few percent.** The near misses differ by a few registers or instructions, and one of them keeps a whole unit from linking. Some have resisted more than a hundred source forms.
- **Upstream divergence.** The longer the spin-off goes without merging upstream, the more expensive each merge gets.
- **Legal.** The source repo and bring-your-own-disc pattern is the norm, but untested in court. Never commit game files.
