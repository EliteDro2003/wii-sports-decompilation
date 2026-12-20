# Handoff

Current state of this repo, for whoever picks it up next: a person or a Claude session.
Update it at the end of every working session. The plan lives in [ROADMAP.md](ROADMAP.md).

_Last updated: 2026-12-20_

## Goal

Run Wii Sports (US) natively on Meta Quest 3, as a source port built from a decompilation.
This is "option 3" from the research doc: a decomp source port on [Aurora](https://github.com/encounter/aurora), plus OpenXR.
Static recompilation and emulation (DolphinXR) were considered and set aside as the main route.

Background research: "Decompiling Wii Sports to run outside the Wii" (private notes).

## Repository

| Item | Value |
| --- | --- |
| This repo | [EliteDro2003/wii-sports-decompilation](https://github.com/EliteDro2003/wii-sports-decompilation), private |
| Forked from | [doldecomp/ogws](https://github.com/doldecomp/ogws) at `61640c9c`, 14 Dec 2026, CC0, full history kept |
| Remotes | `origin` = this repo, `upstream` = doldecomp/ogws (`git fetch upstream` to pull their matches) |
| Default branch | `master` |
| Commit identity | Repo-local: `EliteDro2003` / no email |
| `gh` default repo | Set to this repo (otherwise `gh` targets upstream) |

Changes from upstream so far:

- `9aa8d606` removed `.github/workflows/build.yml`. It needs doldecomp's `ghcr.io/doldecomp/ogws-build` container, which supplies the game files, so it can't run here. There is no CI.

This is a spin-off for full freedom, not a contribution fork. Upstream's rules still matter if code is ever sent back.
Their LLM policy has allowed AI help on Pack Project game code since 29 Aug 2026, but never on SDK code, and the leads have the final say.

## Environment (Windows 11 dev machine)

| Tool | Version | Location / note |
| --- | --- | --- |
| Python | 3.12.10 (winget, user scope) | `C:\Users\<user>\AppData\Local\Programs\Python\Python312\python.exe` |
| ninja | 1.13.2 (winget) | `...\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe\ninja.exe` |
| decomp-toolkit | v1.7.1 | Downloaded by the build into `build\tools\dtk.exe` |
| git, gh | gh 2.106.1 | gh logged in as EliteDro2003 |

- Shells opened before the install don't have the new PATH, so restart the terminal or use the full paths above.
- Bare `python` may still resolve to the Microsoft Store placeholder. Prefer the full path or `py`.
- winget's `msstore` source fails here with a certificate error (`0x8a15005e`). Pass `--source winget`.
- Another Claude session may also be installing or using Python on this machine. Check before installing anything.
- **main account.** Python and ninja are not on PATH here; use the `Development` paths above. For parallel work in a git worktree, run `powershell -ExecutionPolicy Bypass -File tools\setup_worktree.ps1` inside it. It links the disc, copies `build/`, marks the copied outputs current with `ninja -t restat` and builds in about a minute. `orig/RSPE01_01/sys` in a worktree is a junction to the main checkout: to remove a worktree, delete the junction first with `cmd /c rmdir`. This checkout has only `sys/main.dol`, no ISO.
- **Second machine (second account, checkout in `C:\Users\<user>\Desktop\personal-projects\wii-sports-decomp`).** It has no winget. Python 3.12.10 is installed per-user from python.org at `C:\Users\<user>\AppData\Local\Programs\Python\Python312\python.exe`, and ninja 1.13.2 is at `C:\Tools\ninja.exe`. The disc is in `orig/RSPE01_01/`. The ISP filter did not block `files.decomp.dev` here on 2026-12-18. A clean build takes only a few minutes on this machine.
  - The per-user Python installer fails with `0x80070003` when Claude Code runs it, because the app sandboxes AppData. Run it from a real terminal instead.

## Build status

- The owner's own dump is in place: `orig/RSPE01_01/RSPE01.iso`, 4.7 GB, ignored by git.
  - The disc header says `RSPE01`, disc version `01`, which is **US Rev 1**.
  - Its `sys/main.dol` SHA-1 is `8bb422971b88b5551a37de98db69557df7b46637`, matching `config/RSPE01_01/config.yml`.
  - The original is still at its old place, outside the repository.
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

Local build on 2026-12-20 (`ninja progress`): 38.44% matched overall, 31.44% fully linked (586 of 851 files). The upstream figure on [decomp.dev](https://decomp.dev/doldecomp/ogws) at `61640c9` (14 Dec 2026) was 35.4% and 28.9%.

| Area | Matched | Size |
| --- | --- | --- |
| NW4R | 84.9% | 499 KB |
| EGG | 67.1% | 184 KB |
| RVL SDK | 51.9% | 738 KB (mostly replaced by Aurora/shims in a port) |
| RVLFaceLib / Home Menu lib | 100% | 62 / 46 KB |
| RP Kernel / System / Graphics / Audio | 60.5 / 86.9 / 56.4 / 83.0% | 97 / 50 / 56 / 14 KB |
| RP Utility | 59.79% matched, 26.31% linked (412/446 functions, 2026-12-20) | 77 KB |
| RP Sports Common | 5.03% matched, 4.04% linked (113/1197 functions, 2026-12-20) | 286 KB |
| Tennis / Baseball / Golf / Boxing | 0.0 / 0.0 / 0.1 / 0.0% | 232 / 255 / 230 / 302 KB |
| Bowling | 22.98% matched, 2.87% linked (465/629 functions, 2026-12-20) | 264 KB |

## Matched in this repo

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
| `Pack/RPUtility/RPUtl_801C4828.cpp` | `master` | 7/7, linked. `RP_DEBUG_STUB_4` (stubbed Bowling singleton) and `RP_DEBUG_STUB_5`. Placeholder names. |
| `Pack/RPUtility/RPUtlDebugStub1.cpp` | `master` | 11/11, linked. `RP_DEBUG_STUB_6`: stubbed objects kept in an all-objects list and an active list. |
| `Pack/RPUtility/RPUtlDebugStub2.cpp` | `master` | 13/13, linked. `RP_DEBUG_STUB_7`: Boxing debug manager that drives the `RP_DEBUG_STUB_6` lists. |
| `Pack/RPUtility/RPUtlBaseSequence.cpp` | `master` | 11/11, linked. State-driven base class; states call owner member functions through pointers to members. |
| `Pack/RPUtility/RPUtlRand.cpp` | `master` | Data only, linked. LCG and LFSR state that Tennis advances inline. |
| `Pack/RPUtility/RPUtl_801C4704.cpp` | `master` | 5/5, linked. `RPUtlLytAnmSocket`: host I/O socket that rewinds a layout animation. |
| `Pack/RPUtility/RPUtlViewClipper.cpp` | `master` | 4/4, linked. Incremental sphere-versus-frustum test for Baseball. |
| `Pack/RPUtility/RPUtlObject.cpp` | `master` | 21/21, linked. Priority-sorted object list with per-frame hooks, used by Baseball. |
| `Pack/RPUtility/RPUtl_801C0D90.cpp` | `master` | 11/11, linked. `RPUtlRigidCollider`, a rigid body with collision spheres. |
| `Pack/RPUtility/RPUtlMath.cpp` | `master` | 15/21, not linked. Vector, matrix and random helpers. |
| `Pack/RPUtility/RPUtlMapData.cpp` | `master` | 3/4, not linked. Relocatable map file with objects, paths and points. `Relocate` differs in register allocation. |
| `Pack/RPUtility/RPUtlLyt.cpp` | `master` | 30/30, linked. Layout object with an animation table (`RPUtlLytAnm`) and a pane table. |
| `Pack/RPUtility/RPUtlLytBase.cpp` | `master` | 24/28, not linked. Debug draw, easing, color and clip helpers with unknown owners, mostly `extern "C"`, plus the `RPUtlLytFrameBase` base class (constructor and empty virtuals). |
| `Pack/RPUtility/RPUtlLytFrameCursor.cpp` | `master` | 11/13, not linked. Cursor that moves between three screen targets. `UpdateFrame` is at 96.2%; `SetTarget` (was `fn_801C8A08`) is at 91.1%. |
| `Pack/RPUtility/RPUtl_801BFEA8.cpp` | `master` | 5/7, not linked. `RPUtlCollider` with KCL collision. `Collide` is at 97.8%, `TestPrism` at 94.6%. |
| `Pack/RPUtility/RPUtlLytFrameCursorCircle.cpp` | `master` | 9/10, not linked. Was `RPUtl_801C9E7C`. One-pane sibling of the frame cursor (`cCursorCircle.arc`). `SetTarget` is at 91.0%, the same difference as the cursor's. |
| `Pack/RPUtility/RPUtlDohGraphSun.cpp` | `master` | 7/9, not linked. Sun billboard and lens flare for Baseball and Golf. `Calc` 99.8% and `Draw` 93.1%, registers only. |
| `Pack/RPUtility/RPUtl_801CB500.cpp` | `master` | 18/18, linked. `RPUtlLytButton` (guessed name): a pane with 8 animations. |
| `Pack/RPUtility/RPUtl_801CBB98.cpp` | `master` | 2/3, not linked. Oriented box helpers; `fn_801CBB98` is at 62.5% (float registers). |
| `Pack/RPUtility/RPUtlLoadSaveDataScene.cpp` | `master` | 40/40, linked. Save-data scene state machine on `RPSysScene`. |
| `Pack/RPUtility/RPUtlCollisionModel.cpp` | `master` | 0/3, not linked. KCL model; `Init` 99.6%, `TestPrism` 98.6%, `CheckSphere` 93.0%. |
| `Pack/RPUtility/RPUtlCollisionChecker.cpp` | `master` | 8/10, not linked. KCL shape checker that Tennis creates; `NextSphere` 99.5%, `TestSegment` 94.4%. |
| `Pack/RPUtility/RPUtl_801C67B8.cpp` | `master` | 3/5, not linked. Accelerometer history for Bowling and Boxing; `fn_801C6B64` 94.8%, `fn_801C67B8` 97.1%. |
| `Pack/RPUtility/RPUtl_801C72E8.cpp`, `RPUtl_801C734C.cpp` | `master` | 1/1 and 2/2, linked. Boxing history setup and a value smoother. |
| `Pack/RPUtility/RPUtl_801C73B0.cpp` | `master` | 20/21, not linked. `RPUtlMotionRecorder` for Tennis; `Advance` is at 97.9%. |
| `Pack/RPSports/RPSportsCommon/RPSportsAppMiiManager.cpp`, `RPSysKokeshiHead.cpp`, `RPSportsBodyManager.cpp`, `RPSports_801CE7F8.cpp` (`RPSportsChallengeLyt`), `RPSportsNWC24Manager.cpp`, `RPSportsStaticMem.cpp`, `RPSportsMenuBgModel.cpp`, `RPPartyMenuBgModel.cpp`, `RPSysBootScene.cpp`, `RPSports_801CDD90.cpp` | `master` | All functions match, all linked (2026-12-20). |
| `Pack/RPSports/RPSportsCommon/RPSports_801CCB70.cpp` | `master` | 13/14, not linked. `RPSportsPlayerIntroLyt`; `Calc` 98.8%, registers only. |
| `Pack/RPSports/RPSportsCommon/RPSports_801CD384.cpp` | `master` | 4/5, not linked. `RPSportsRecordLyt`; `Calc` 99.6%, one register pair. |
| `Pack/RPSports/RPSportsCommon/RPSportsKokeshiLyt.cpp` | `master` | 6/8, not linked. Bowling and Golf scorecard (`BwgGlfScorecard_00.brlyt`). `Init` 99.3%, `Calc` 96.9%, registers. |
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
| `Pack/RPUtility/RPSportsUtlModelRigid.cpp` | `master` | 98.8%, not linked. Merged with the old `RPUtl_801C4B7C` split, which belongs to the same source file. Left: the `Collide` loop entry, `GetSpinVelocity`, `CalcContact` and the `.sdata2` order. |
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
- `configure.py` has `Equivalent` objects, which link only with `--non-matching`. That is how functionally correct but non-byte-matching code can feed the PC port early.

## References

- [kiwi515/ogws_info](https://github.com/kiwi515/ogws_info) has RP engine headers and US Rev 1 symbol maps for Ghidra (`.map`) and Dolphin (`.dmap`).
  Frozen since 4 Nov 2022. The archive.org copy of it is identical (same commit `bcf62e22`).
- [Hottuck71/SportsRecomp](https://github.com/Hottuck71/SportsRecomp) (GPL-3.0, v0.2.0, Dec 2026) already runs Wii Sports US Rev 1 natively on Windows. It is a **static recompilation** (DolRecomp translates `main.dol` to C on the player's PC) plus a hand-written runtime on Aurora and Dawn. It ships no game code or assets and names its hook addresses from ogws's `symbols.txt`. It doesn't help with matching, but its docs record facts our port will need:
  - Aurora fixes (`native/patches/aurora-gx-fixes.patch`). The game draws Mii light maps into the frame buffer lines below the 456-line picture, so the buffer must stay 640×528. A TEV alpha-read bug in Aurora made Mii bodies black. EFB copies need stamps written on the CPU thread.
  - The 2006 SDK's WPAD never reads a remote's own accelerometer calibration, and KPAD status is 0x84 bytes.
  - Per-sport motion thresholds, useful for driving the game from Quest controllers. For example, the Tennis swing detector (`0x8024BE00`) starts at 1.075 g along the remote, and a serve toss is about 2 g out of its face.
  - Its code is GPL-3.0. Reuse ideas and facts, not code, unless this port accepts GPL. Upstream ogws is CC0 and can't take GPL code.
- Precedents:
  - [Dusklight](https://github.com/TwilitRealm/dusklight): the Twilight Princess decomp plus Aurora.
  - [Shipwright-VR (Quest)](https://github.com/ChocoTorp/Shipwright-VR) and [oot-vr](https://github.com/gibranfelix/oot-vr): a decomp running natively on Quest 3 with OpenXR and GLES multiview.
  - [DolphinXR](https://github.com/iChris4/dolphinXR): an emulated baseline on Quest 3.

## Open decisions

- [x] Which disc revision does the owner have? US Rev 1, confirmed by header and hash on 2026-12-16.
- [ ] Should matches ever go back upstream? If yes, follow upstream's style and LLM rules from the start.
- [ ] Does the PC/Quest port live in this repo (a `port/` directory or branch) or in a separate repo?

## Session log

Newest first. One entry per working session: what changed, what's next.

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
  - Commits up to `339368a9` carry a `Co-Authored-By: Claude` line, which the organization's AI policy forbids. Nothing is pushed. Strip those lines before pushing.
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
  - After commit `99f6a3d2`: `RPBowSceneObjectManager::SetAlternateMode` (was `fn_80316C04`) and `ResetAllEntities` (was `fn_80316A7C`; calls each entity's virtual at 0xC) match. In `RPBow_80323790.cpp`, the pin counter `fn_803248F8` and the 12-word copy `fn_80326860` match; `PinPhysicsBody::unkFlag_0x250` and `isActive` are now `bool`, as the callers' compares need. In `RPBow_80320EFC.cpp`, the throw-state setup `fn_803231A4` and the angle-to-range mapping `fn_80321F0C` match. In `RPBow_80340C34.cpp`, the tuning setup `fn_80342D60` matches. The two scene debug handlers `fn_8033758C` (`RPBow_803363D0.cpp`) and `fn_803449B8` (`RPBow_803433E4.cpp`) match; they differ only in the lane call and the offset of the mode field. A third copy, `fn_8032EA58` in `RPBowGameManager.cpp`, also matches. `fn_80324994` (pin status refresh) matches only when its zero test is written as a `switch`. It takes a `u8` and tests the stored member, not the parameter. `RPBowSceneDirector.cpp` now calls it as a member function. `RPBowLaneDataHolder::SetDrawGroup` and `SetVisibility` (were `fn_8031F114` and `fn_8031F180`; both were already declared in the header) differ only in the `add` operand order for `mGroups[mCurrentGroup]`. Inline getters, pointer math and flat indexing did not change it. `fn_8031FDC4` (lane NPC reset) is written but differs in register choice: the original keeps `r3`/`r4` for the `fn_80320830` call set up early and puts the zero in `r6`. Its caller `fn_80320B18` (the holder's tuning setup) matches. In `RPBow_80323790.cpp`, the body motion save and restore (`fn_80327054`, `fn_80326970`) and the 16-slot recorder ring `fn_8032725C` match. `fn_80326A34` and `fn_80326A64` are 3x4 matrix copies and now take a source argument. `fn_80326A64` (copies 12 floats through the two index helpers) and `fn_80323A00` (normalize into a destination) match; the empty-looking `fn_80323A58` and `fn_80323A5C` are `return p;` helpers. The throw sample copy `fn_80326FE8` matches. The seven 88-byte vtable destructors in `RPBow_80313028` (`fn_8031557C` and others) need real derived classes: calling `IRPSysHostIOSocket::~IRPSysHostIOSocket()` explicitly passes -1 instead of 0. `LaneContext::fn_80323DD0` (copies physics tuning into the throw state and the pins) matches when it reads the data through a local pointer. `LaneContext::fn_80323D0C` (interpolates two 10-entry tables in `BowlingPhysicsData::floats`) matches with a non-const local for -192 and two row pointers. New file `RPBow_803349E0.cpp` holds the resource relocation helper `fn_80335CE4`; it differs only by a swap of `r5` and `r6`. The scene reset `fn_80313E68` in `RPBow_80313028.cpp` matches. The layout archive loader `fn_8034FAF4` in `RPBow_8034F710.cpp` matches; the layout virtual at 0xC is `Load(void* pArc, void* pArg)`. The swing setup `fn_8031EBC8` in `RPBowSwing.cpp` matches; it builds the history with `fn_801C71F4` after `operator new(0x1B8)`.
  - Looked at and left: `RPBow_80315998` (9 sound helpers). They take an object whose vtable is at offset 0x78 (virtual 0x5C returns a bool) and whose first member points to an object with a virtual at 0x38 that takes a volume. The class is probably in `RPAudio`, but it is not identified yet.
  - Next, after the weekly usage reset: the large `fn_8032C39C` and `fn_8032F6F8` in `RPBowGameManager`, `fn_80344A6C` (jump table), the large functions in `RPBow_80327F0C` and `RPBow_80329658`, and the string-pool and constructor blockers listed above. Many near-misses differ only in register or stack-slot order. The parallel sessions' hand-over notes sit in the app's shared notes folder (`bow-gamemanager.md`, `bow-pinunits-handover.md`, `bow-gm-large.md`, `bow-throw-large.md`); everything that matters from them is copied here.
- **2026-12-18 (tooling)**
  - New `tools/match.py` replaces the temporary helper scripts. Commands: `todo`, `twins`, `asm`, `consts`, `diff` and `try`. The `diff` command stops with the compiler error when a build fails; the old script reported 0 differences instead.
  - `twins` finds unmatched functions whose instruction sequence equals a matched one. There are 610 such functions in the whole game, 21 of them in Bowling and 12 of 30 or more instructions. Start there.
  - New `docs/matching.md`: the matching loop, the MWCC habits found in Bowling, what is still blocked, and tools to try next (m2c, decomp-permuter, decomp.me, the objdiff GUI). m2c is now installed for the user's Python and runs through `match.py m2c`. decomp-permuter parses C only and its distributed mode needs WSL (no distro installed), so it is not set up.
  - Twins matched so far: the 12-word copy `fn_80325638` (its callers `fn_80325608` and `fn_8032680C` now pass a source pointer), the empty destructors of `ThrowPosState_A`, `LaneContextSubClassA` and `LaneContextSubClassB` (in `RPBow_80313028`), the destructor `fn_80320DA8`, and the plain delete helpers `fn_80315790` and `fn_80350058`. The other destructor twins belong to vtables of unnamed classes (`lbl_803CA3B0`, `lbl_803CA3C4`, `lbl_803CA700`, `lbl_803CA910`).
  - Also matched: `fn_803255E4` (vector length) and `fn_80327E20` (tail call to `fabsf`). `fn_803248CC` scales a vector with paired singles, but the inline `VEC3Scale` asm block has a different instruction order, so it is left.
  - After commit `78b66c54`: `fn_803274D0` (identity matrix) and `fn_803271D4` (matrix times vector) match; `fn_8032685C` is a `return p;` helper for a 3x4 matrix pointer. The VEC3 getters `fn_803250D8`/`E8`/`F8` and `fn_80325144` tail-call the out-of-line VEC3 constructor and stay blocked.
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
  - Later the same day (after commit `b8cdac18`): overall now 36.17% matched, 30.97% linked (572 of 845 files). Newly linked: `RPBowTrajectoryGuide`, `RPSysFontManager`, `RPSysLoadScene`, `RP_80186D30`, `RPSysTagParms`, `NWC24DateParser`, `RPBowPowerThrowsPinManager`, `RPBow_80329350`, `d_vf_sys`, `nand_drv`, `pf_entry` and `pf_path`. The full build still hashes to `8bb42297…`.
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
  - Stashed local `CLAUDE.md` and `HANDOFF.md` edits (`stash@{0}`, not reapplied) and pulled `master` to `b3cea385`.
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
  - Set up the build in this Windows account. The working build and disc live in the other account's checkout, `C:\Users\<user>\Desktop\projects\wii-sports-decomp`. Copied its `build/`, `.ninja_log`, `.ninja_deps` and `orig/RSPE01_01/sys/main.dol` here (all git-ignored). Python and ninja run from the `Development` paths in the table above.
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
