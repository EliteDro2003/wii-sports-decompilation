# Handoff

Current state of this repo, for whoever picks it up next: a person or a Claude session.
Update it at the end of every working session. The plan lives in [ROADMAP.md](ROADMAP.md).

_Last updated: 2026-12-18_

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

Matched code from [decomp.dev](https://decomp.dev/doldecomp/ogws) at upstream `61640c9`, 14 Dec 2026: 35.4% overall, 28.9% fully linked.

| Area | Matched | Size |
| --- | --- | --- |
| NW4R | 84.9% | 499 KB |
| EGG | 66.9% | 184 KB |
| RVL SDK | 51.9% | 738 KB (mostly replaced by Aurora/shims in a port) |
| RVLFaceLib / Home Menu lib | 100% | 62 / 46 KB |
| RP Kernel / System / Graphics / Audio | 59.9 / 85.5 / 55.4 / 83.0% | 97 / 50 / 56 / 14 KB |
| RP Utility | 29.2% matched, 20.4% linked (253/446 functions, 2026-12-18) | 77 KB |
| RP Sports Common | 0.1% | 286 KB |
| Tennis / Baseball / Golf / Boxing | 0.0 / 0.0 / 0.1 / 0.0% | 232 / 255 / 230 / 302 KB |
| Bowling | 6.6% | 264 KB |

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
| `Pack/RPUtility/RPUtlSimpleShadow.cpp` | `master` | 4/4, linked. Blob shadow drawn as a translucent textured quad. Named `RPGrpRenderer::sViewMtx`, the current view matrix. Tennis uses it. |
| `Pack/RPGraphics/RPGrpTexture.cpp` | `master` | Upstream unit, now 4/4 and linked. The by-name constructor matched once the `ResFile` was a named local: `ResFile file = mgr->GetData<Type_ResFile>(handle);` then `file.GetResTex(pName)`. |
| `Pack/RPGraphics/RPGrpShadowTexture.cpp` | `master` | Upstream unit, now 3/3 and linked. `Replace`'s buffer must not be a multiple of 8 bytes, or MWCC 8-aligns it. 255 is a guess; 257 and 260 also match. |
| `Pack/RPGraphics/RPGrpModelResManager.cpp` | `master` | Upstream unit, now 14/14 and linked. Upstream's source called `GetResAnmShp` in three places where the original calls `GetResAnmScn`, and looped with a `u32` where the original passes `int`. objdiff still scored those functions 100%, but the linker pulled in the wrong `ResFile` overloads. `CreateData`'s free-slot search checks `type == Type_None` in `while (handle > 0 && mpResList[--handle].type != Type_None)`. |
| `Pack/RPSports/RPBowScene/RPBowMotionBlur.cpp` | `master` | Upstream unit, now 6/6 and linked. Needed the `RPBowDebugObject` intermediate base and `extern "C"` on `fn_801C3490`. |
| `Pack/RPSystem/RP_80186E40.cpp` | `master` | 2/2 match, not linked (`NonMatching`). One unreferenced global, `EGG::Vector3f lbl_804A3DB0[4]`, plus its static init and array destructor. Linking it fails because nothing references the object, so the linker drops it. The static init is local in our object, so `dtk`'s `FORCEACTIVE` list can't keep it, and a `force_active` flag on the array changed nothing. |
| `Pack/RPUtility/RPSportsUtlModel.cpp` | `master` | 21/21, linked. Renamed from `RPSportsUtlModel_unsplit.cpp`. Model with a position, two unknown vectors, an X/Y/Z basis, a uniform scale and an `RPGrpModel*`, behind virtual getters and setters. Bases: `RP_DEBUG_STUB_1`, `IRPSysHostIOSocket`, `IRPGrpDrawObject`. |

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

- **2026-12-18 (second machine)**
  - Stashed local `CLAUDE.md` and `HANDOFF.md` edits (`stash@{0}`, not reapplied) and pulled `master` to `b3cea385`.
  - Set up the build on the second machine (see Environment). The first full build hashed to `8bb42297…`.
  - Tried nine more source shapes for `RPUtlMath::RandI` and `RandF`. None matched. The original computes the whole `RandU16` value (shift, mask, `clrlwi`) before calling `rand()` and keeps it in r31. Ours keeps the raw seed and finishes the math after the call.
  - Matched `RPUtlSimpleShadow` (4) and `RPSportsUtlModel` (21). Both link, and the full build still hashes to `8bb42297…`. Overall: 36.01% matched, 29.34% linked.
  - Looked at `RPSportsUtlModelRigid` (derives from `RPSportsUtlModel`). Its 0x2D8-byte constructor builds a rigid body inline (inertia 0.4·m·r², three `new`'d pairs of zero vectors) and reads float constants from `RPUtl_801C4B7C`'s `.sdata2`. Check that split boundary first. Its destructor has the double-`beq` pattern, so there is an intermediate base with an inline destructor.
  - `RPUtl_801BFEA8` (`RPUtlCollider`) is mostly two float-heavy functions of about 0x600 bytes each. Expect register-allocation work.
  - Decompiled `RP_80186E40` (2 functions match but don't link; see the table). Ranked the unfinished RP units by remaining size. Five upstream units lack just one small function each: `RPGrpTexture`, `RPGrpProjectionObject`, `RPGrpModelResManager`, `RPSysFontManager` and `RPGrpShadowTexture`. Try those next.
  - Matched the missing functions in `RPGrpTexture` and `RPGrpShadowTexture`, so both upstream units now link. Overall: 36.02% matched, 29.36% linked.
  - Still open in that group: `RPGrpProjectionObject::LoadScnCamera` (the `ResAnmScn` local sits at `0xc`, not `0x8`; six shapes tried), `RPSysFontManager::LoadResFonts` (the original keeps `this + i*4` in a saved register across the call; ours recomputes it) and `RPGrpModelResManager::CreateData`, which now matches (see the table).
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
  - Fully matched but still failing the hash when linked (data or ordering differences): `RPSysTagParms`, `RPGrpModelMisc`, `eggDrawPathBase`, `RPSysSceneCreator`, `revolution/CNT/cnt`, `NETVersion`, and the VF units `pf_entry`, `pf_path`, `d_vf_sys` and `nand_drv`. `RPGrpModelAnmImplement` and `eggController` hit undefined symbols (`eggController` needs `lbl_803982FC`).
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
    - That unit is now 11/11 but still won't link: the original places the 4-byte stub `fn_80340304` after the two thunks, so it is probably a weak inline function from a header. Ours comes before them.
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
