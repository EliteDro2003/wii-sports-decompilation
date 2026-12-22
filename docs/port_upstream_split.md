# Plan: port our work onto upstream's re-split

Status: done on 2026-12-21. `master` is on upstream's layout and contains upstream and kiwi515. `RPBowLytScore::Calc` was matched afterwards (`2dff6053`), so every unit master linked before the port links again.

## Progress

- **Step 0 (done, 2026-12-21).** Branch `port/upstream-split`, worktree `.sync/port`. Merge commit `a1d622fa` has `upstream/master` as a parent, builds, and passes the SHA-1 check.
  - Resolution: upstream's `splits.txt`, `configure.py` and Bowling files. `symbols.txt` was merged by `tools/port_merge_symbols.py`: upstream's names win; ours fill in where upstream still has automatic names, except inside Bowling. It also drops upstream's automatic symbols that one of our larger symbols covers (dtk refuses overlaps). Our Bowling-only files and `bowling.h` are kept, unbuilt.
  - Hand merges: `RPGrpRenderer.h` (our `sDrawPass` is upstream's `sRenderPass`; upstream's `CreateView3D` returns `RPGrpViewRender3D*`), `eggLightManager.h` (`m_pAmbColor0`), `RPGrpModel.h` and `RPGrpCamera.h` (upstream added `SetDrawScene` and a by-value `SetPosition`; ours were removed), `RPSportsNWC24Manager` (base class is now `RPSysNwc24Manager`).
  - **Windows trap:** upstream's unit `RPSportsNwc24Manager` and our file `RPSportsNWC24Manager.cpp` differ only in case, so the build compiles our file for upstream's unit. Rename our files to upstream's spelling in area C.
  - `tools/compare_reports.py <master report> <port report>`: 831 functions lost (461 Bowling; the rest in units upstream renamed or re-split), 81 worse, 9 gained, 65 linked units unlinked. 17 of those unlinked units keep their name upstream and only need their `Matching` flag back (RVL VF, NWC24, OS, runtime, `RPSysTagParms`, `RPSysLoadScene`, `RPSysFontManager`, `RPGrpTexture`, `RPGrpShadowTexture`, `RPGrpModelResManager`).
  - Baseline for the gate: `master`'s `build/RSPE01_01/report.json` at `02edee19`.
- **Areas A–D (done, 2026-12-21).** Six agents worked in `.sync/port-<area>` on branches `port/area-A`, `-B`, `-C`, `-D1`, `-D2`, `-D3`, each with an address range. All are merged into `port/upstream-split` (head after D3: `ffa369a3`).
  - Result against `master`: 0 functions lost, 0 worse, 16 gained. Matched code 38.70% (master 38.67%), linked code 31.50% (master 31.62%), 591 of 1,115 units linked. Hash OK.
  - Four Bowling units that were linked on master are not linked yet; all their functions match:
    - `RPBowPinModelNagitaoshi` (master `RPBowPowerThrowsPinManager`), `RPBowGate` (master `RPBowMotionBlur`) and `RPBowThrowLine` (master `RPBowTrajectoryGuide`): upstream's split gives each unit its vtable, and our classes don't produce it yet. They need `RPBowDebugObject` to declare its full virtual interface (slots 0xC reset-like, 0x10 `draw(void*)`, 0x14 debug stub, 0x18–0x20 the base bodies `fn_80316418`, `fn_803165D4`, `fn_803165D0`). This changes every derived class's vtable, so it is one coordinated change.
    - `RPBowLytScore` (master `RPBowScoreLayout`): upstream's unit also holds `Calc` at 0x80350278, which is not decompiled.
  - Fixes made while merging: `RPGrpCamera::SetPosition` takes `const VEC3&` again (step 0 had kept upstream's by-value copy, which lost 4 functions); `RPBowCtrl.cpp` calls `beginDrawLine` by our symbol; the RPBowScene destructors of `RPBowCameraData`, `RPBowNPCManager` and `RPBowLaneManager` are back.
  - Decisions where we kept our version against upstream, worth sending upstream: `RPGrpModelAnmImplement<1>::Regist` takes four arguments (callers set r7); `RPUtlLytBase::beginDrawLine` takes `(u32, int, u8)` (100% against 67%); 0x803400A0 is the `EditWorldMtx` override, not `copyMatrices`; `RPBowScoreManager` and `BowlingRoundData` layouts.
  - RP Utility class names are still ours; upstream only has unit file names there. Renaming the classes is a separate pass.
  - **Linking follow-up (2026-12-21, branch `port/link-bowling`, fast-forwarded into `port/upstream-split` at `292c9e02`).** `RPBowDebugObject` now declares its full vtable (at 0x803CA3C4: dtor, `Reset`, `Draw(MTX34*)`, `Update`, `fn_80316418`, `SetVisible(bool)`, `SetDrawGroup(u8)`); 51 derived symbols were renamed to match. `RPBowPinModelNagitaoshi`, `RPBowGate`, `RPBowThrowLine` and `RPBowWaitPlayer` now link. `RPBowLytScore::Calc` is written but at 99.65% (register numbering in the animation and throw loops), so that unit, master's `RPBowScoreLayout`, is the one master-linked unit still unlinked. Against master: 0 lost, 0 worse, 38.70% matched, 31.65% linked (master 31.62%).
- **Step E (done, 2026-12-21).** `kiwi515/master` merged into `port/upstream-split` at `10e1f945`; `master` fast-forwarded to it. Eight files conflicted; kiwi515's versions were taken and our extra accessors added back. kiwi515 renamed APIs across RPKernel and RPSystem (`X::instance()` to `X::GetInstance()`, enumerators from `EFoo_Bar` to `cFoo_Bar`, `GetNigaoeModel` to `GetHeadModel`, `reverseAnmHDirection` to `reverseDynAnmHDirection`, GenInfo's `SetIcon*` setters, `MatTevColor`), and our code follows. `RegistFromResFile` at 0x801AC6F4 keeps our five-argument symbol, like `Regist`. Result: 39.21% matched, 32.48% linked, hash OK; no matched function lost or worse against master before the port, kiwi515 or upstream.
  - Case-only renames for Windows: `RPSportsNwc24Manager` and `RPBowNPCManager` now use upstream's exact file names.

## Why

On 2026-12-19 upstream merged [doldecomp/ogws#183](https://github.com/doldecomp/ogws/pull/183), "split it all (rev 1)". It re-split the whole DOL and renamed many units and classes. kiwi515/ogws builds on it. Our fork still uses the old layout, so every daily sync stops on conflicts, and upstream's and kiwi515's work can't come in. Each week we wait, the gap grows.

## What differs (measured 2026-12-21, against kiwi515/master)

Units, compared by `.text` address range ([map script](#tools)):

| How our unit relates to upstream's | Units | Our matched code |
| --- | --- | --- |
| Same name and range | 707 | 1,228 KB |
| Same range, new name | 73 | 69 KB |
| Inside one larger upstream unit | 25 | 18 KB |
| Spread over several upstream units | 35 | 27 KB |

So 133 units, holding about 115 KB of our matched code, need work. By area:

- **Bowling:** 51 units, 62 KB, 465 functions. Upstream renamed every class (`RPBowActiveBall` is `RPBowBallModel`, `RPBowGlobalLaneManager` is `RPBowLaneManager`, `RPBowTrajectoryGuide` is `RPBowThrowLine`) and replaced `bowling.h` with about 45 per-class headers. Those headers are the old `bowling.h` layouts, cut up and renamed; our `bowling.h` is the same file plus 2,500 lines of our additions. Upstream's own Bowling code is at 0.1% matched.
- **RP Utility:** about 30 units. Mostly renames to what look like real file names (`RPUtl_801C0D90` is `RPUtlDohRigidBody`, `RPUtlLytBase` is `RPUtlDraw`, `RPUtlCollisionChecker` is `RPUtlKColChecker`). A few boundaries differ: our `RPUtlMath` is upstream's `RPUtlMtx` plus `RPUtlVec`, and upstream's `RPUtlMath` is our `RPUtlDirMath`.
- **RP Sports Common:** 11 units, 14 KB. Renames plus a few different boundaries (`RPSportsKokeshiLyt` and `RPSportsKokeshiLytDebug` are one unit upstream, `RPSportsLytBwgGlfScorecard`).
- **RP Kernel / System / Graphics:** 8 units, renames (`RPSysKokeshiCtrlMgr` is `RPSysConKokeStoreManager`, `RPSysQueuedScene` is `RPSysGameOption`). Upstream also changed several shared headers.

Symbols, compared address by address: 27,219 agree. We named 675 that upstream leaves as `fn_`/`lbl_`, upstream named 25 that we left, and 80 names differ on both sides (mostly RP Kernel and RP System names that upstream revised). 46 addresses have a symbol on one side only.

## Approach

Take upstream's layout and names as the base, and move our matched code into it. Don't fight upstream's structure: it is canonical, and every later merge depends on matching it.

1. **Base on `upstream/master`, not kiwi515.** Upstream merges PRs by squashing, so kiwi515's commits will reach upstream under new hashes. Porting onto `upstream/master` first, then merging kiwi515 as a second, small step, keeps both merges simple.
2. **One merge commit, then port commits.** On a branch `port/upstream-split`, merge `upstream/master` and resolve every conflict in upstream's favor: their `splits.txt`, `symbols.txt`, `configure.py` and headers. Our source files that upstream doesn't have stay in the tree but out of `configure.py` for now. This commit must build and pass the hash. It makes upstream an ancestor, so later syncs merge normally.
3. **Then port area by area,** one commit (or a few) per area. Each step moves our function bodies into upstream's units, moves our class and field knowledge into upstream's headers under upstream's class names, and reapplies our symbol names where upstream still has `fn_`/`lbl_`.
4. **Names, when both sides named something:** take upstream's. Where only we named something, keep ours. Where our split findings contradict upstream's boundaries (for example the four-file `RPUtlLytBase` split, or `RPSportsUtlModelRigid` absorbing `RPUtl_801C4B7C`), check the data. If ours is right, keep it as a small, separate commit that could go back upstream later.
5. **`master` doesn't move until the whole port passes the gates below.** Then fast-forward `master` to the port branch.

## Order and parallel work

Areas are independent once step 2 is done, so they can run as parallel agents, each in its own worktree branched from the merge commit:

| Step | Area | Size | Notes |
| --- | --- | --- | --- |
| 0 | Tooling | small | `tools/compare_reports.py` (below) and the merge commit. Done first, by one session. |
| A | RP Kernel / System / Graphics | small | Mostly renames. Includes the 80 conflicting names. |
| B | RP Utility | medium | About 30 units; check the `RPUtlMath`/`RPUtlDirMath` swap carefully. |
| C | RP Sports Common | small | 11 units. |
| D1–D3 | Bowling | large | Split three ways by address: scene, sequences and layouts (`RPBowScene` to `RPBowCamera`); lanes, physics and pins; NPCs, challenge mode and layouts. Each agent ports our `bowling.h` additions into the upstream headers it owns. |
| E | Merge the area branches | small | Then `kiwi515/master`. |

Bowling's three agents share headers (`RPBowPhysics.h`, `RPBowLane.h`), so give each header one owner and have the others only read it.

## Gates

A step is done only when all of these hold:

- `ninja` exits 0 and `dtk shasum -c config/RSPE01_01/build.sha1` says OK.
- **No lost matches:** every function that is 100% on `master` is 100% on the branch, compared by address (`report.json` gives each function's `virtual_address`). `tools/compare_reports.py <old report> <new report>` prints any function that lost its match or got worse, and any linked unit that is no longer linked.
- Overall matched and linked percentages are at least `master`'s, plus whatever upstream adds.
- Commits have no AI attribution lines. Nothing is pushed until the owner says so.

## Effort and risk

- Step 0 and areas A–C: a few hours of agent time in total.
- Bowling: the bulk. 465 functions and our `bowling.h` additions need moving into upstream's per-class headers under new names. Expect a day of parallel agent work, and some functions that drift a few percent while their types settle.
- **Risk: header changes upstream made in shared code** (`RPGrpRenderer.h`, `eggLightManager.h`, `RPBowScene.h`). These can change code generation in units that match today. The no-lost-matches gate catches it.
- **Risk: kiwi515's later PRs.** kiwi515 is actively splitting and renaming (32 commits in two days). Porting soon is cheaper than porting later.
- **Rollback:** `master` isn't touched until every gate passes. Abandoning the port means deleting the branch.

## After the port

- The daily sync merges upstream and kiwi515 normally again.
- Our names and matches upstream lacks become candidates to send back as PRs, if that decision is made (see Open decisions in HANDOFF.md).

## Tools

The numbers above come from two scripts. Both take an optional ref (default `kiwi515/master`):

- `python tools/port_map_splits.py . <out.csv> [ref]`: maps our units onto the ref's by `.text` range, sums our matched code per case, and writes one row per unit to the CSV.
- `python tools/port_map_symbols.py . [ref]`: compares `symbols.txt` address by address.

Against `upstream/master` the unit layout is identical to kiwi515's, and names differ on both sides at 58 addresses instead of 80.

Still to write in step 0: `tools/compare_reports.py`.
