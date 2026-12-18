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
| RP Utility | ~10% (2.3% upstream + `RPUtlAccAnalyzer`, most of `RPUtlRigid`, two debug stubs and two resource managers here) | 77 KB |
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
