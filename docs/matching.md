# Matching functions with MWCC

How to write C++ that the Metrowerks CodeWarrior PowerPC compiler (MWCC) turns into exactly the original Wii code.
This guide covers the loop for matching one function at a time, the helper script, and the MWCC habits that came up while matching the shared code, Bowling and Tennis.

## The loop

1. Pick a target: `python tools/match.py todo --unit RPBowScene --max 0xC0`. Add `--by-percent` to see near-matches first.
2. Look for a template: `python tools/match.py twins --dir Pack/RPSports/RPBowScene`. It lists unmatched functions whose instruction sequence equals a matched one. A matched twin often only needs new offsets or callees.
3. Read the original: `python tools/match.py asm <unit> <function>`. It prints one basic block per line. Use `python tools/match.py consts <unit> <label>...` for float constants. For a larger function, get a first draft with `python tools/match.py m2c <unit> <function>`. m2c fills in float constants and demangled callee names, but it does not know field names or which calls are members.
4. Write the source and check it: `python tools/match.py diff <unit> <function>...`. It rebuilds the unit and stops with the compiler error if the build fails.
5. When only scheduling or registers differ, write the candidate rewrites into a small Python file (see below) and run `python tools/match.py try <unit> <function> <file>`. It compiles the variants in parallel from temporary copies (`-j`, 4 by default), prints each diff count and writes the best version to the source file at the end. Don't edit the source while it runs. When several agents share a machine, keep variant files in `build/scratch/` of your own worktree, not in `/tmp`.
6. When every function of a unit matches, run `python tools/match.py unit <unit>` (see below). Mark the unit `Matching` in `configure.py` only when it says `SAFE`.
7. After a batch, run `ninja`, then `build/tools/dtk.exe shasum -c config/RSPE01_01/build.sha1` and `ninja progress`. The hash must still say `OK`.

A variants file defines `OLD`, the exact text to replace (it must occur once in the unit), and `VARIANTS`, a dict from a name to the replacement text:

```python
OLD = "    if (pData->flag == 0) {\n"
VARIANTS = {
    "not": "    if (!pData->flag) {\n",
    "switch": "    switch (pData->flag) {\n    case 0:\n",
}
```

`match.py diff` ignores addresses and label names, so it can say `MATCH` when only a data reference differs. The report (`build/RSPE01_01/report.json`, written by `ninja`) is the final word on a function. `match.py unit` catches those differences for a whole unit.

## Sorting what is left

`python tools/match.py triage [--markdown]`

It lists every function below 100% in the units that do not link yet, and says what differs from the original: "registers only", "order only" (the same instructions in another order), "other instructions" or "size differs". The units where one match links the most code come first. The last two columns count the lines that differ without and with register and symbol names. It reads `build/RSPE01_01/report.json` and the objects as they are, so refresh both first. `python tools/endgame.py` writes the same data into the "Endgame" section of [ROADMAP.md](../ROADMAP.md).

## Trying const changes

`const` on a member function, or on what a parameter points to, decides which loads MWCC may move across stores and calls. Try it before you rewrite the body of a near miss:

`python tools/match.py flips <unit> [function]`

It changes one `const` at a time, in the header and the source together: the function itself, its pointer and reference parameters, and the functions of the unit's own headers that it calls. Then it tries by-value parameters as const references, and small combinations. It works on temporary copies, stops at the first match and prints the best results with and without register names. A match also lists the names to change in `symbols.txt`. Without a function name it does all unmatched functions of the unit. `--limit` sets the compiles per function (60 by default).

- Keep a flip only when it is plausible. A function that changes the object is not const.
- "lost" means that the flip breaks functions of the unit that match now.
- Virtual functions are skipped, because a changed one no longer overrides.

## Searching for a form automatically

When the instructions are right and only registers or the order of a few instructions differ, let the PC search:

`python tools/match.py permute <unit> <function> [--time 300] [-j 2] [--seed 1]`

It changes the body at random in ways that should keep its meaning, and goes on from the best forms: the order of declarations and statements, new or removed locals, types and `const`, references against pointers, operand order, `if`/`else` against `?:`, early returns, loop forms, getters against members, and the changes of `match.py flips`. The score is the number of differing lines, plus a strong penalty for lines that differ without register names. The source is never changed. The best form is printed as a diff at the end.

- Give the full symbol when a name has overloads.
- `--helper [Class::]Name` also changes an inline function that the target calls. Its other callers are checked too.
- `--save FILE` writes the best body, and `--start FILE` goes on from it. The start must be preprocessed text as `--save` writes it: macros and `#define` constants are not known there. Another `--seed` gives another search.
- The diff shows the preprocessed text: macros are expanded, and new locals have the type `__typeof__(...)`. Write the real type.
- "it breaks" means that a form is better here but another function of the unit stops matching. The change is printed, but such forms are not kept.
- `perm_inline(x)` in the result means that x is better as the return value of an inline function. Find out which one.
- `x = 0;` or a whole-struct copy right before other stores is a dead store: the compiler removes it only after it has ordered the instructions. The original may have a reset or a copy there. If not every member is stored again, the copy changes the meaning unless the result matches.
- A match is only a hint. Some changes assume that getters have no side effects, so check that the form means the same. Then write it as a person would, and check it with `match.py diff` and `match.py unit`. Do not commit a form that nobody would write.
- After a match the search goes on for up to 30 seconds and takes needless changes back.

It reaches about 15 to 50 variants per second with `-j 2`, fewer when the PC is busy. For that it preprocesses the unit once, cuts what the function does not need (only as long as its code stays the same) and gives each compiler call many files. The first run for a function takes up to a minute longer for the cutting; the result is kept in `build/permute/`. The search stops when less than 6 GB of memory is free. C units work too: there the search leaves out references and other C++ forms and keeps declarations at the start of their block.

## Trying other compilers and flags

`python tools/compiler_sweep.py <unit> [function] [--flags]`

It compiles the unit with every GameCube and Wii compiler under `build/compilers` and shows the lines that differ for each open function. "lost" counts the functions that match now and would stop matching. `--flags` also tries single flag changes with the unit's own compiler. A row marked `LEAD` matches an open function and loses nothing. Names of data symbols are not compared, so check a lead with `match.py unit`. The objects go to `build/sweep/`.

## Checking a unit before marking it Matching

```
python tools/match.py unit RPSportsLytPlayerTag
```

This rebuilds one object and predicts whether the game still links to the same hash with it. It takes a few seconds, so run it before you ask for a full build. The last line says `SAFE` or `NOT SAFE`. The exit code is 0 when safe, 1 when not and 2 when the unit does not compile.

It works by doing the linker's job for that one unit: drop what nothing refers to, drop weak symbols that another unit provides, pack the rest at the addresses in `splits.txt`, fill in the addresses from `symbols.txt`, and compare the bytes with the original DOL. When they differ, it says why:

| Line | Meaning |
| --- | --- |
| `X is not in symbols.txt` | A stale or misspelled name, often an `extern "C"` placeholder that was renamed. |
| `X is used by U, but our object does not export that name` | Another unit needs a name we made `static`, renamed or did not define. |
| `X: MISSING` | The original has this function here and ours does not. It was inlined, renamed or never written. |
| `X: STRIPPED, nothing refers to it` | We define it, but the linker would drop it. |
| `X: EXTRA weak function` | Our unit emits a function or vtable that the original has in another unit, or not at all. |
| `X: the linker takes the copy in U` | A unit earlier in the link defines the same weak function. |
| `ORDER: X comes after Y in our object` | Right functions, wrong order. |
| `X: +0x34: uses A, the original uses B` | The instructions match, but one refers to something else. |
| `.rodata: - original ... + ours ...` | Strings or constants that differ, are missing or are in another order. |
| `X points into a section or function that moved` | A follow-up of another line. Fix that one first. |

Options:

- When a unit is not safe, the command rebuilds the outdated objects of all other linked units and checks again. A check reads those objects too, and old ones make a good unit look wrong. After a merge this takes one to two minutes, once.
- `--no-build` checks the object as it is.
- `--matching Pack/` also checks every unit under `Pack/` that is already linked from our source. Use it after a change to a shared header or a rename in `symbols.txt`.

What to know about the result:

- The verdict assumes that the rest of the link is healthy. It reads the other units' objects from `build/`, so build those first after a merge or a header change (`--matching Pack/` does that for `Pack/`).
- It reads `build.ninja`, `splits.txt` and `symbols.txt`. After you edit `symbols.txt` or `splits.txt`, the next build command splits the DOL again by itself.
- A full build with the hash check is still required before a merge. This command only saves you the builds that would fail.

Validation on 2026-12-22:

- False alarms: 0 of 230 units marked `Matching` under `Pack/`, and 0 of all 700 units linked from our source. The first versions did raise false alarms. Each one led to a linker rule listed below, so the count is measured on the same units the rules were tuned on.
- The real linker was run 62 times with one object swapped, and the prediction was right every time: 10 variants of `RPSportsLytPlayerTag` (3 harmless, 7 broken) and the 52 `Pack/` units with source that are not linked yet (all unsafe).
- The broken variants were a changed string letter, two swapped weak functions, a stale extern name, two swapped empty functions, a wrong float, a duplicate global and a weak function taken from another unit.
- Not proven yet: no unit has gone from `NonMatching` to `Matching` on the strength of this command alone.
- Not checked: addresses that only the linker knows (`_stack_addr`, `__ArenaLo`). The command prints a note when a unit uses one. No `Pack/` unit is known to.

Linker rules it relies on, which are also useful when you read a map:

- MWLD strips symbol by symbol, not by section or by object. An unused function at the end of a file costs nothing, and its constants go too.
- A reference to a whole section (`...data.0`, `...rodata.0` or `...bss.0` in the object) keeps everything in that section. Weak data in it keeps its space even when another unit's copy is used.
- A global definition beats a weak one. Among weak ones, the first in link order wins.
- Each unit's section starts at the alignment in the section header (8 for data), even when the first symbols in it are stripped. Inside the section, each symbol has its own alignment.

## MWCC habits seen so far

These all came up in `RPBowScene`. Each one turned a near-match into a match.

- **Deferred inlining.** The project builds with `-inline auto -inline deferred`, so a small function defined anywhere in the file can be inlined into a caller. Wrap a caller in `#pragma push`, `#pragma dont_inline on`, `#pragma pop` when the original keeps the call.
- **Pointer locals change register order.** If the original loads a global's address into a high register before the loop counter, read the global through a local pointer (`BowlingPhysicsData* pData = &gBowlingPhysicsData;`). The same trick fixed a table lookup: two row pointers (`p0 = &table[i]`, `p1 = &table[i + 1]`) instead of indexing twice.
- **Keep a non-const local for a repeated constant.** `f32 step = -192.0f;` keeps the constant in a register; `const f32` folds it and changes the code.
- **Reload through a local when the original keeps the tested value.** `LaneContext* pLane = pRoot->pLaneA; if (pLane != NULL) { pLane->Call(); ... }` keeps the pointer in `r3` for the first call.
- **Branch shape.** A `beq` to the body followed by `b` to the end came from `switch (x) { case 0: ... }`, not from `if (x == 0)`. A `subi`/`cmplwi` range test came from `i == 2 || i == 3`, not from a `switch`.
- **Ternaries become branch-free code.** `x ? 4 : 5` compiles to `neg`/`or`/`srawi`. Use an `if` when the original branches.
- **`bool` versus `u8`.** A getter that returns a `bool` field compiles to a plain load; returning a `u8` adds a normalize. Make the field `bool` when callers compare it with `cmpwi`.
- **Struct copies.** A default copy of a struct with array members copies in pairs; separate named members copy one by one. A by-value `return *pSrc;` gives `lwz`/`stw`, while member-wise assignment gives `lfs`/`stfs`.
- **Empty functions that return their argument.** A function that is only `blr` may be `T* f(T* p) { return p; }`, not `void f() {}`. Check how callers use `r3`.
- **Float temporaries change register numbers.** A named temp for a quotient (`f32 slope = a / b;`) put the result in a new register. Writing the divide inside the larger expression (`(z1 - z0) * (a / b)`) reused the source register, as the original did.
- **Plain negation can still give `fneg` plus `frsp`.** `-x` on an `f32` passed to a `VEC3` constructor matched `fneg`/`frsp`. `-1.0 * x` and casts through `f64` did not.
- **Find a singleton's class through its create function.** `new(size)` followed by a vtable store tells you the class size and vtable. A destructor in that vtable belongs to that class, not to whatever unit it sits in.
- **Read a destructor's base classes from its shape.** `addic. r3, r3, 0x5c` then a socket destructor is a member object at 0x5C whose implicit destructor was inlined. A plain `addi r3, r3, 0x4` is a second base class. A final `__dt__15RP_DEBUG_STUB_1Fv` call means the first base is `RPBowDebugObject`. The vtable confirms it: `IRPSysHostIOSocket` puts `ListenPropertyEvent` and `GenMessage` at 0xC and 0x10.
- **Destructors in a create function's unit.** A run of small destructors next to a big create function are usually implicit destructors emitted for the objects it constructs. Defining `X::~X() {}` in that unit matches them for now, but a subclass in another unit that inlines the base destructor needs it inline instead.
- **`x == 0 || x == 1` becomes `cmplwi x, 1`.** If the original compares twice instead, read the field through an inline getter (`GetMode() == 0 || GetMode() == 1`). In `fn_80313F60` that fixed the branch shape.
- **A small function at the end of a unit with a `.ctors` entry is the static initializer.** Define the global with constructor calls (for example a `VEC3` array) and rename the symbol to `__sinit_\<File>_cpp` with `scope:local`. Write the backslash once in `symbols.txt`; shell `sed` easily doubles it.
- **Stores to an unused stack area mean constant locals.** MWCC copies a constant local (such as `VEC3 axisX(1, 0, 0)`) into a member as constants, but still writes the local to the stack. If the original ends with stores of 1.0 and 0.0 to stack slots nobody reads, declare those locals. Their declaration order decides which constant lands in which register (in `fn_80329E04` only X, Y, Z worked).
- **Stack slots follow source order, but inline helpers come last.** MWCC gives named locals the highest slots in declaration order, then temporaries in source order. A temporary created inside an inlined function gets a slot below all of the caller's. If a `VEC3` temporary sits lowest in the original although it is built first, move its expression into an inline helper (`CalcWalkPos` went from 80 differing lines to 8 that way).
- **Constant floods spill through stack doubles.** A function that stores more distinct float constants than there are free float registers keeps the excess as `lfs`, `stfd` to the stack, later `lfd`, `stfs`. Those are the constants used last in source order. If the wrong fields show that pattern, reorder the assignments; do not add `f64` locals (`InitCameraTransformConstants`).
- **Where a local is declared can pick its saved register.** In `fn_8031641C`, a pointer assigned after two loops took the second loop's counter register (`r30`). The original reuses the loop pointer's register (`r31`). Declaring the pointer at the top of the function and assigning it later fixed it. Also try dropping a cast-only local such as `pList` and casting at each use: that swapped the argument registers into the right order.
- **A local `GXColor` initializer is one 4-byte constant.** `GXColor white = {255, 255, 255, 255};` copies a 4-byte `.sdata2` object byte by byte. If `symbols.txt` splits that object into four 1-byte symbols, the diff shows `LBL+0x1` against a separate label. Merge them into one `size:0x4 align:4` symbol and run `configure.py` (`fn_8034F710`). A loop that walks a pointer may also need `int i;` declared before the pointer to get the original register pair.
- **Loads in reverse order with no temporary: pass them as arguments.** MWCC evaluates call arguments last to first. A 12-float matrix filled through an inline setter (`SetPinMtx(mtx, a, b, ..., l)`) loads `l` first into the highest float register and stores in field order, with no extra stack temporary. The `MTX34` constructor gives the same load order but adds a 0x30-byte temporary to the frame (`fn_8034C230`).
- **Repeated `if (mode == N)` blocks are not a loop.** MWCC will not unroll `for (i...) if (mode == i)` into five compares. Write them out. A loop can also make the function small enough to be inlined into its caller.
- **Declaration order picks callee-saved registers.** In `fn_80316B08` the original kept the holder in `r30` and a Mii pointer in `r31`. Declaring the two Mii pointers first (`RPSysKokeshi* pReal; RPSysKokeshi* pReflection;`) and assigning them after the holder fixed it.
- **Check which virtual a vtable slot is.** A call through `lwz r12, 0x44(r3)` uses a vtable stored at 0x44 in the object. For `RPGrpModel`, slot 0x1C is `SetReverseCulling`, not `SetVisible` (which is inline).
- **A struct copy that skips a word.** If a default copy jumps over 4 bytes (in `fn_80340C48` the loop copied 0x4-0x424, then started again at 0x428), the skipped word is likely a vtable pointer (here `PhysicsBody` at 0x424 inside `ObstacleInstance`). Copying the real type did not match, so the match uses stand-in types. An empty struct in the gap still copies a byte, and an unnamed bitfield made it worse. A member type with `T& operator=(const T&) { return *this; }` matched.
- **`u32` and `unsigned int` overloads use different vtable slots.** `RPSndAudioMgr` has `startSound(handle, u32)` and `startSound(handle, unsigned int)`. In `fn_8032C144` the original calls slot 0xB8, the `unsigned int` one, so `startSystemSe` takes `unsigned int`. It also checks `mIsDisableFanfare` before it looks up the label, then starts the sound by ID.
- **A float test as a plain condition flips the `fcmpu` operands.** `if (send != 0.0f)` gives `fcmpu cr0, f0, f1` (constant first). `if (send)` gives `fcmpu cr0, f1, f0`, which `fn_8032E71C` needed.
- **An inline getter can flip the index `add` operands.** In `fn_8032E528`, `p->directions[GetPlayer()]` gave `add r5, r0, r5`. Moving the lookup into `static inline int GetDirection(void* p, int player)` gave the original `add r5, r5, r0`. Try this before treating index order as blocked.
- **A product in its own statement stays unfused.** `x = a - 0.15f * b;` gives one `fnmsubs`. Writing `f32 r = 0.15f * b;` then `x = a - r;` gives the separate `fmuls` and `fsubs` that `fn_8031617C` needed.
- **Declared but undefined members.** Search the header before inventing a name. `RPBowLaneDataHolder::SetDrawGroup` and `SetVisibility` were already declared for `fn_8031F114` and `fn_8031F180`.
- **Divide a loop counter by a power of two.** `i * 0.03125f` loads the constant as the first `fmuls` operand. `i / 32.0f` compiles to the same multiply with the counter first (`fmuls f0, f0, fK`), as `fn_80320EFC` needed.
- **Keep `sin`/`cos` results in locals.** When the original saves a raw `sin` result (`frsp f18, f1`) and does the arithmetic only after the `cos` call, write `f32 s = sin(a); f32 c = cos(a);` and use them in the call. Putting the calls in the arguments makes MWCC finish each argument right after its call. A repeated angle constant also needs a plain `f32 a` local, or MWCC passes a folded double.
- **Declare a table's last index inside the branch.** `if (idx >= n - 1) { int last = n - 1; return t[last]; }` keeps `n` (a `const` global) in a saved register across calls and recomputes `last` each time. Declaring `last` before the test made MWCC keep `last` instead, and writing `t[n - 1]` folded the `- 1` into the offset.
- **Two loads before two stores need temps.** `f32 a = p->x; f32 b = p->y; g[0] = a; g[1] = b;` gives load, load, store, store. Direct assignments reload `p` between the stores, because the store may alias it.
- **Non-const locals with equal values share a register.** In `fn_80320EFC`, `y0 = 200.0f` and `w = 200.0f` both used `f21`. Making the locals `const` folded the sums into new constants instead.
- **Operand order with a constant.** `t * 3.1415927f` compiles with the constant first (`fmuls f1, f0, f1`). `t * EGG::Math<f32>::pi()` keeps `t` first, as `fn_801C32BC` in `RPUtlLytBase` needed.
- **Colors packed as 0xAARRGGBB.** `srwi 24` / `extrwi 8,8` / `extrwi 8,16` before four `stb` is an ARGB `u32` turned into a `GXColor`. The order of the four byte assignments sets the store order: `RPUtlLytBase` needed `a, r, g, b` in one helper and the four-int `ut::Color` constructor (`r, g, b, a`) in another.
- **A function body that the original inlines elsewhere.** If one function is a standalone copy of a body the original inlines in a second function, the two may need different source: a plain function for the first and an `inline` helper for the second (`fn_801C3B94` and `fn_801C3D40`). Their stack slot order differs.
- **Index arrays directly in an unrolled loop.** A `const VEC3& n = a[i];` reference made MWCC step a pointer from a new base. Writing `a[i].x` in the expression kept the original's offsets from `this` (`fn_801C3490`).
- **`add` operand order.** `add r5, r6, r30` (entry pointer first) needed a pointer local, `GXColor* pColors = pEntry->colors; pColors[idx] = c;`. Indexing `pEntry->colors[idx]` directly reversed the operands.
- **Scalar dot products.** `VEC3Dot` compiles to paired singles. If the original has `fmuls` then two `fmadds`, write the dot product out or use a scalar helper.
- **`fctiwz` into a `u32`.** Cast the float to `s32` first. A direct `u32` conversion calls a runtime helper.
- **An extra `blt` in a switch.** A nested switch with one real case needed empty `case 2: break; case 3: break;` entries to get the original's extra `blt` to the end (`RPUtlCollider::Collide`).
- **A negated argument.** `VEC3Scale(&out, &n, -depth)` matched. `depth = -depth;` followed by passing `depth` put the result in a new register.
- **Pointer locals and saved registers.** An initialized pointer local (`RPUtlKclHeader* pKcl = pOwner->pKcl;`) placed the load early, as the original does. A pointer local to a global took a new saved register; using the global directly did not.
- **An empty static initializer.** A `.ctors` entry that points to a bare `blr` came from `VEC3 arr[2] = {VEC3(), VEC3()};`. A plain `VEC3 arr[2];` emits no initializer.
- **Float register order follows declaration order.** Declaring `dz`, `dy`, `dx` first and assigning them later reversed their register numbers to match the original.
- **MWCC forwards stored member values, but not out of a loop.** In the `RPSportsUtlModelRigid` constructor the original copies a transposed matrix with loads from the source matrix it had just filled with constants. Named fields, `m[i][j]`, an inline helper and raw `f32*` casts all got the constants forwarded into the copy. A nested `for (i) for (j) pDst->m[i][j] = pSrc->m[j][i];` loop, which MWCC unrolls later, kept the loads.
- **Where a constant local is declared can pick its float register.** Declaring the three axis `VEC3` locals right before the first statement that uses them (after unrelated zero-vector copies) gave the original `f0`/`f9` split for 1.0 and 0.0. Declaring them earlier swapped registers with a nearby product.
- **Constants that a split puts in the wrong unit.** `RPSportsUtlModelRigid` reads `.sdata2` floats that the split assigned to `RPUtl_801C4B7C`, so both were one translation unit and the splits are now merged. Until every function was written, `extern const f32 lbl_...;` used directly in each expression (no local copy) matched. Extern loads are not hoisted like literals, so switch to literals as soon as the unit is complete.
- **Load order for a few reads into an out pointer.** `GetColumn` loads row 0, then row 2, then row 1. Locals read in z, y, x order (`f32 z = ...; f32 y = ...; f32 x = ...;`) then stored x, y, z matched.
- **`frsp` on copied floats means a loop copy.** When the original stores a vector and then copies it with `frsp` on each forwarded value (the box reset in `RPSportsUtlModelRigid::Collide`, the transpose in `UpdateMtx`), write the copy as a `for (i < 3)` loop over `operator()(i)` or `m[i][j]`.
- **An unfolded `x + 0.0f`.** MWCC folds a literal `+ 0.0f`. If the original adds a zero register (`fadds f0, f0, f27`), use a non-const `f32 zero = 0.0f;` local, and reuse it in the zero compares that share that register.
- **EGG vector operators stay calls.** With the current `eggVector.h`, `Vector3f::operator+`, `-`, `*`, `/`, unary `-`, `cross` and `normalise` compile to calls, while `+=`, `*=`, `dot` and `squaredLength` inline, as the originals do. A weak copy of `operator/` lands in whichever unit first uses it (`__dv__Q23EGG8Vector3fCFf` in `RPSportsUtlModelRigid`).
- **`EGG::Plane3f(normal, point)`.** A plane copy of the normal with `lfs`/`stfs` followed by the dot product with the point comes from the `(normal, point)` constructor, not `(normal, normal.dot(point))`.

### Habits found on 2026-12-20 (RP Utility and RP Sports Common)

- **The key function decides where a vtable goes.** If a class's first declared virtual is left undefined (not pure), MWCC emits no vtable in that unit. `RPUtlLoadSaveDataScene` needed this: no base vtable exists in the DOL, and declaring `VF_0x5C` as `= 0` emitted one.
- **Inline virtuals come out weak at the end of `.text`, in vtable order.** Mark them `scope:weak` in `symbols.txt`. Every unit that emits them must use the same names. Two names for one weak function make the DOL 0x20 bytes bigger and break the hash (`RPSportsLayoutBase`).
- **A global destructor needs an out-of-line `~X() {}`.** The implicit destructor comes out weak, even when its code matches (`RPSysBootScene`).
- **Write the unit in reverse address order.** Under `-inline deferred` the whole `.text` comes out in reverse source order, not just the string pool. Getting it right fixes the function order and the string offsets together (`RPSysBootScene`, `RPSportsStaticMem`). A full DOL diff catches order errors that `match.py diff` misses.
- **Include narrowly.** `RPKernel.h` added g3d's `cm2hw` and a pooled constant to `.sdata2` and held a section at 85%. Including only the headers the unit uses brought it to 100% (`RPUtlLytButton`).
- **A stripped helper at the end of the file can fix the `.sdata2` constant order** (`RPUtl_801C73B0`, `SmoothValue_Init`). See also the note on float constants in HANDOFF.md.
- **An unused file-scope `const u8` table** stays in `.rodata` ahead of the string pool when it is declared `extern` first (`RPSports_801CCB70`).
- **A `static const u16` member defined at the end of the file** is loaded from `.sdata2` instead of being folded (`RPSportsBodyManager::GetFriendClothesStartIndex`).
- **A constructor body without a vtable store** means the real constructor is inline and calls a member such as `Reset()`; the caller stores the vtable (`RPSportsStaticMem::CreateInstance`).
- **An inline `{}` destructor on a base interface** removes the base destructor call (`IRPSysKokeshiBodyManager`, for `RPSportsBodyManager`).
- **`const` pointer parameters let MWCC keep loaded values.** When the original reloads after each store (strict load/store pairs), make the parameter, or the method, non-const (`RPUtlCollisionChecker::TestPoint` went from 121 differing lines to a match; `RPSportsStaticMem::GetPhysicalEvent`).
- **Keep one call out of line with `DECOMP_DONT_INLINE` on the callee.** `#pragma dont_inline` on the caller also turned a `_VEC3` copy into a call (`RPUtlCollisionChecker::Next`).
- **A trailing `li rN, 0` before a call is a defaulted parameter.** Wii Sports' signature has one more argument than the mangled name suggests (`RPGrpModelAnm::Regist` and `RegistFromResFile` take a trailing `u32 = 0`).
- **Fill a `VEC3` member by member.** `VEC3 d; d.x = ...; d.y = ...; d.z = ...;` matched where the three-argument constructor swapped float registers (`fn_801CBE74`, `RPUtlCollisionChecker::SetBox`). Loading x, y, z into `f32` locals before the constructor fixes a load order instead (`RPUtlMotionRecorder::GetMtx`).
- **A whole `VEC3` copy reloads the source member.** If the original reloads instead of reusing a register, copy the vector, not three fields (`RPUtlLytFrameCursorCircle::UpdateFrame`).
- **Chained assignments store in the wrong order.** Write `a = 1.0f; b = 1.0f;` instead of `a = b = 1.0f` (`RPSysKokeshiHead::Reset`, `fn_801C71F4`).
- **`EGG::Matrix34f` copies in a loop,** giving paired `lfs`/`stfs` for a matrix copy (`RPSysKokeshiHead::SetMtx`).
- **A nested struct with a user copy constructor** copies as `lfs`/`stfs`, but its implicit `operator=` copies `lwz`/`stw` words (`RPUtlLytFrameCursor::Target::Size`). `nw4r::lyt::Size` can't stand in there: its zeroing constructor makes MWCC emit an array loop.
- **Lerp with `t` first.** A lerp that keeps `fmuls 1.0, t` needs an inline `LerpT(t, a, b) { return a * (1.0f - t) + b * t; }`. Plain expressions fold the 1.0 (`RPUtlDohGraphSun::CalcVisibility`).
- **Inline arguments are evaluated last to first.** Wrapping a call as `Convert(screen, pos.x, pos.y, &pos.x, &pos.y)` loads `y` before `x` (`RPUtlDohGraphSun::Calc`).
- **`x / 2.0f` keeps `x` first** in the `fmuls`; `x * 0.5f` puts the constant first. A `fneg` of a reused constant register came from a non-const local (`f32 amp = 2.0f; ... + -amp`).
- **Hermite operand order.** `p.x * h00` instead of `h00 * p.x` fixed the `fmadds` operand order (`RPUtl_801C67B8`).
- **`ut::Color c; c.Set(255, 255, 255, 255);`** gives a stack color stored as `-1` and then four `0xFF` bytes, copied for a by-value argument. The four-argument constructor builds it in place (`RPUtlLytFrameCursorCircle::Reset`).
- **A one-element `for (i < 1)` test in an inline** gives the `li r0, 1` / `li r0, 0` flag; a plain `== NULL` gives `cntlzw` (`IsPaneMissing`).
- **An early return placed at the end.** When the original puts `li r3, 0` after the body, write `if (cur != idx) { ...; return true; } return false;` (`RPUtlLytButton::StartAnm`).
- **Assign a min/max result before the inner test.** `depth = dy; n.x = 0; if (depth <= dz) ...` put the `fmr` before the branch (`fn_801CBE74`).
- **Declare a loop-body local outside the loop.** `int start;` above the `for` changed register allocation a lot (`fn_801C67B8`, 47 to 19 differing lines). `&a[n]; n++;` and `&a[n++]` also give different register orders (`AddKey`).
- **Use `do`/`while` for loops without an entry check** (`RPUtlMotionKeyFrames` constructor, the `Clear` loops).
- **Small loops unroll on their own.** A 4-iteration loop over panes unrolls, so write a plain `for`. A `for (n < 256)` bubble sort with a `break` comes out unrolled by 2 with `mtctr 0x80` (`RPSportsRecordLyt`).
- **`mRows[n - 1].field` folds the `- 1` into the load offset.** `int last = n - 1; mRows[last]` gives the original `subi` and `mulli`.
- **Cache a member pointer in a local** (`RPSysLytAnmObj* p = mpAnmObj;`) to stop a reload before each inline setter. Put a call's result in a local before loading another singleton (`s32 id = getBootScene(); creator->change(id);`) to get the original load order (`RPSysBootScene`).
- **Inline setters fold a constant parameter.** If the original multiplies at run time, compute from the member just stored (`mFovY / 2.0f` in `EGG::Frustum::SetFovy`, which also fixed Bowling's `fn_80319C98`).
- **An `int` index gives `cmpwi`/`bgt` in an assert against a `u16` count;** a `u16` index gives `bne` (`EGG::LightManager::GetAmbientColor`).
- **Inline helpers show in the stack slots.** A local inside an inlined helper gets a slot below every caller local, so slot order reveals which checks were helpers (`IsSamePane` in the cursor `SetTarget`).
- **Moving a loop into an inline member** changes which variables get the high callee-saved registers. It cut `RPSportsPlayerIntroLyt::Calc` from 270 to 194 differing lines.
- **Unused named parameters are errors** (`-w err`, error 10182). Leave them unnamed: `Calc(const T* /* pArg */)`.
- **Don't write sources with PowerShell 5.1 `Set-Content -Encoding utf8`.** It adds a byte order mark, and MWCC rejects the file through `sjiswrap`.
- **A swapped pointer and counter in an unrolled search loop** went away when the loop moved into a `static inline` helper (`FindIdx` in `RPSportsLytButtonList`). Declaration order alone did not fix it.
- **`cmplwi r3, 1; bne` after a call that takes a temporary `EGG::Vector2f`** needs the temporary as a named local, or the result kept in a `bool` first. A temporary in the call gives `cntlzw`.
- **An integer times a float through the unsigned 2^52 conversion constant** came from a `u32 alpha = 255;` local multiplied by a float ratio (`RPSportsLytFader::Calc`).
- **A pointer kept in one register across several loops** is a named local (`Row* pRows = mRows;`), which adds the extra saved register (`RPSportsKokeshiLyt`).
- **An out-of-line one-line getter that other units call** needs `DECOMP_DONT_INLINE` on its declaration. `#pragma dont_inline` around its body turned the body into a call (`fn_801CEFC4`).
- **A call argument loaded before an earlier argument's call** was copied into a local first.
- **`match.py todo` can report 0 functions left** while `report.json` still shows some below 100%. Trust the report.

### Habits found on 2026-12-21 (near-miss round)

Split points and data:

- **Repeated constants in one split's `.sdata2` mean several source files.** Where the pool of float constants starts over (0.0 and 1.0 appear again), a new file begins. The old `RPUtlLytBase` split was four files: `RPUtl_801C3250`, `RPUtl_801C3374`, `RPUtlLytBase` and `RPUtlLytFrameBase`.
- **Two `.sdata2` entries with the same value, where the first is not pooled, are a `static const` member.** Define it at the end of the file and use the member name in the expression, not a local copy, or the float registers change (`RPUtlLytFrameCursor::FRAME_AMPLITUDE`).
- **Umbrella headers add constants to `.sdata2`.** `Pack/RPGraphics.h` and `nw4r/g3d.h` add g3d's `cm2hw`, and `egg/gfxe.h` adds `0xD7D7D7D7` (the PostEffectBlur color). Include the specific headers instead (`RPSportsUtlModelRigid`).
- **An empty static initializer can come from an unused `static VEC3 arr[2] = {VEC3(), VEC3()};`.** It links even when the split has no `.bss`.
- **A by-value `GXColor` parameter never arrives in `r3`.** If `r3` is split into bytes, the parameter is a `u32` 0xAARRGGBB. A `clrlwi 16` before `GXBegin` means the vertex count is an `int` (`RPUtlLytBase::beginDrawLine`).

Registers and scheduling:

- **Fill a `VEC3` field by field when the original loads in x, y, z order.** The three-argument constructor loads z, y, x. Field-by-field fills took `RPUtlCollisionChecker::TestSegment` from 232 to 42 differing lines and removed a saved float register.
- **`VEC2` likewise:** `p.x = ...; p.y = ...;` computes x first; the two-argument constructor evaluates y first.
- **Read a field into a local before scaling it.** `f32 x = p->f; p->f = x * k;` puts `x` in `f1` and `k` in `f0`; `p->f *= k` gives the opposite.
- **A local `f32 v[3]` array, not a `VEC3` indexed through an `f32*`,** fixed a swapped float register pair (`RPUtlMath::ClampComponent`).
- **Index a member array at every use instead of through a reference.** `Row& r = mRows[row];` took a different saved register than `mRows[row].x` (`RPSportsRecordLyt::Calc`).
- **Locals found together and used together can be a two-element array.** A text box and its drop shadow matched as `RPSysLytTextBox* pRecordText[2];` (`RPSportsKokeshiLyt::Init`).
- **A table index computed as `subi` then `slwi`** needs the index and the loaded value in their own locals (`int idx = num - 1; f32 x = t[tv][idx];`). Otherwise MWCC folds the `- 1` into a `-0x4` load offset.
- **`int on = 0; if (...) on = 1;` keeps a branch.** An `if`/`else` that sets 1 or 0, or an inline returning 1 or 0, compiles branch-free with `cntlzw`/`srwi`.
- **A reference local to a member taken before an inlined call that rewrites it** (`MTX34& rInv = mInvMtx; UpdateMtx(); f(rInv, v);`) sets up that argument (`addi r4`) before the result pointer (`addi r3`).
- **A reference to a global taken at the top** (`const Vector3f& z = Vector3f::zero;`) moves the `lis`/`addi` of its address to the top of the function.
- **Declaring a pointer local early moves its load early.** `VEC3* pFace = &pKcl->pNormals[i];` next to `pVertex`, before the vectors it is used with, matched the original's load order.
- **A local entry pointer shared with an inline helper** (`Entry* pEntry = &a[i]; IsVisible(pEntry); pEntry->...`) computes the address once. Passing `&a[i]` to each use recomputes it.
- **Test a field, then load it into a block-scoped local** (`if (p->a[i] >= 0) { int s = p->a[i]; ... }`). This gave a different register for `s` than loading first and testing the local. A block-scoped `int h = p->head;` in an `else` fixed the address order there too.
- **`end += p->GetSize()` through a `const int&` getter reloads the field.** `end += p->size` reused a register that already held it.
- **A dot product: written out or through a helper, depending on the function.** Writing `d.x * n->x + ...` matched `RPUtlCollisionChecker::NextSphere` and made `RPUtlCollisionModel::TestPrism` worse. A `const VEC3*` helper, a `const VEC3&` helper and a non-const pointer helper each compile differently.
- **Write a product before an unrelated divide to set constant order.** `pOut->w = 0.5f * s;` before `f32 inv = 1.0f / s;` loaded the constants in the original order (`RPUtlMath::MakeVectorRotation`).
- **Masking each color byte in an inline helper** (`(argb >> 16) & 0xFF`) let MWCC keep the four components in saved registers across four inlined calls.
- **A `VEC3` array filled from temporaries gets the temporaries' stack slots and `frsp` copies.** Aggregate initialization builds the array in place.
- **`VEC3Normalize(&v[i], &v[i])` gives two loop pointers; `PSVECNormalize` called directly gives one.**
- **A non-const `f32 scale = 1.0f;` keeps a multiply by 1.**
- **`s16` fields change a struct's default copy** from `lhz` to `lha`. To get `lha` in one function without breaking a copy elsewhere, keep the field `u16` and cast to `s16` at the use (`RPUtlMotionRecorder`).
- **Commutative float products compile the same either way.** `(a * b) * (c * d)` and `(c * d) * (a * b)` give identical code.

Tools:

- **`match.py diff` line counts and objdiff scores can disagree.** A rewrite that cut `RPUtlMotionRecorder::Advance` from 44 differing lines to 24 scored lower in objdiff. Check `report.json` before keeping a change.
- **`match.py` looked functions up by substring** and took the first hit, so `Collide` resolved to `CollideKcl`. It now prefers the exact name, then a mangled name starting with `<name>__`.
- **Diagnostics, not fixes:** `#pragma optimization_level 3` makes `RPUtlMath::RandI` and `RandF` match except one `mullw` operand order, so their difference comes from the -O4 optimizer, not the code shape. (Solved since: both match at -O4 once `calcRand` stores the seed and then returns it. See the Bowling round notes.) `#pragma scheduling off` makes the tail of `SlerpMtx` match but breaks its prologue.

## Still blocked

- **Out-of-line helper calls.** Some Bowling code calls the global out-of-line `nw4r::math::VEC3` constructor and `operator=`. Our compile inlines them, so those functions cannot match yet.
- **Destructors of unnamed classes.** The empty destructors in vtables (for example in `RPBow_80313028` and `RPBowNpcContext`) need real derived classes. An explicit `Base::~Base()` call passes -1 where the compiler-made one passes 0.
- **Index operand order.** `mGroups[mCurrentGroup]` gives `add r5, r3, r0` where the original has `add r5, r0, r3`. Inline getters, pointer math and 2D arrays did not change it.

## Other tools

- **m2c** ([matt-kempster/m2c](https://github.com/matt-kempster/m2c)) is installed for the user's Python with `python -m pip install --user git+https://github.com/matt-kempster/m2c.git`. `match.py m2c` runs it on the unit's assembly with the `ppc-mwcc-c++` target. Pass `--target ppc-mwcc-c` for plain C output, or `--context <header>` to give it types.
- **decomp-permuter** ([simonlindholm/decomp-permuter](https://github.com/simonlindholm/decomp-permuter)) supports PowerPC and ships an `mwcceppc` compile example. It parses C only, so C++ code needs `PERM_IGNORE`/`PERM_PRETEND` wrapping, and its distributed mode does not run on native Windows. It is not set up here. Use `match.py try` with hand-written variants instead.
- **decomp.me** has GameCube and Wii compiler presets, and `tools/decompctx.py` already builds a context file for it. Scratches on decomp.me are public, so only use it for code you are fine sharing.
- **objdiff GUI** (`objdiff` from the same author as `objdiff-cli`) shows a live side-by-side diff that updates on save. `objdiff-cli diff` in this repo is interactive only, which is why `match.py` has its own diff.
- **A `li r0, 1` / `li r0, 0` chain then `cmpwi r0, 0` is an unrolled loop.** Three `if (p[i] == NULL) return true;` checks give `cntlzw` for the last one. `for (int i = 0; i < 3; i++) { if (p[i] == NULL) return true; } return false;` in an inline helper gave the original flag chain (`RPUtlLytFrameCursor::IsPaneMissing`).
- **A string literal inside an inline function is not pooled.** MWCC emits it as a weak `@STRING@<function>` object in `.sdata`, not in `@stringBase0`. If the original reads the string from the pool (`addi rX, rBase, off`), write the literal in the calling function itself. In `RPUtlLytFrameCursor::Reset` an inline `Target::Clear()` moved `""` out of the pool and shifted every later string by one byte.
- **Literals are pooled in code-generation order, which is reverse source order under `-inline deferred`.** Strings used by the last function in the file come first in the pool, after strings from data initializers.
- **A member-wise struct copy needs a non-POD struct.** A byte loop for a `char` array, `lfs`/`stfs` for floats and `lwz`/`stw` pairs for a nested POD struct came from a struct with an empty user constructor (`Target() {}`). Without it MWCC block-copies the struct or removes an unused copy. The empty constructor does not add a `__construct_array` call (`GetTargetScreenPos`).
- **A struct return through `r3` needs a destructor.** `nw4r::math::VEC2` comes back in `r3`/`r4`. `EGG::Vector2f`, which has a destructor, is returned through a hidden pointer in `r3`.
- **`extrwi rX, rX, 16, 15` before an unsigned int-to-float conversion is `(u16)(u16Value / 2)`.** A plain `/ 2` or `/ 2u` gives `srwi` alone.
- **An inline helper parameter blocks int-to-float folding only through a local.** In `RPUtlLytFrameCursor::CalcAlpha` the original converts the constant 60 at run time (`li`, `xoris`, `lfd`). `CalcFade(mTimer, 60)` folded it into a float constant until the helper copied the parameter into a local first (`int d = den;`). A `0` passed the same way needs a local at the call site too, or MWCC reports a division by zero.
- **A struct copy followed by `strcpy` and per-field `lfs`/`stfs` is a user `operator=`.** `Target tmp = mTargets[2]; mTargets[1] = tmp;` with an `operator=` that copies the name with `strcpy` and the floats one by one matched `CalcAlpha`.

## Habits found on 2026-12-21 (Bowling linking, port branch)

- **An unused parameter must be unnamed in the definition.** The build passes `-w unused` with warnings as errors, so a named but unused parameter stops the build.
- **Renaming a function in source needs the same rename in `symbols.txt`.** objdiff pairs functions by symbol name, so moving a base class's virtual bodies into named members makes them read as lost until `symbols.txt` agrees.
- **A trailing zero word after a derived vtable is alignment padding, not a slot.**
- **A variable that a unit owns in `.sbss` must be defined in that unit, not declared `extern`,** or the unit's data does not match when it links.
- **With `-inline deferred`, `.text` and `.sdata2` constants come out in reverse source order.** If a newly linked unit fails the hash, try reversing the order of its definitions.
- **`x = a; if (c) x = b;` and `x = c ? b : a;` allocate surrounding loop pointers differently.** Try both when only register numbers differ.
- **For a `VEC2` read from a table, assign `.x` and `.y` separately.** The two-argument constructor swapped which float register each load used.
- **`bool r = a && b;` emits differently from `bool r = false; if (a && b) r = true;`.**

## Habits found on 2026-12-21 (RPBowLytScore::Calc)

- **A ternary on a `bool` field colors registers differently from negation.** `int playerIdx = ctx->flag ? -1 : 0;` gave `playerIdx` the register the original used; `-ctx->flag` did not. With the field typed `u8`, the ternary added a `neg`/`or`/`srwi` step that turns the byte into 0 or 1; typing the field `bool` removed it.
- **Fetching a pointer through a static inline helper can move it to a higher callee-saved register.** `pRound = GetRound(ctx, p, r);` with `static inline const T* GetRound(...) { return &ctx->mRounds[p][r]; }` put `pRound` above the two walker pointers, as in the original. Moving the declaration or indexing a row pointer did not.
- **Rewriting only one loop as `do`/`while` moves its pointer register.** Try loop forms one at a time when only register numbers differ.

## Habits found on 2026-12-21 (Sports Common layout Calc functions)

- **When only saved-register numbers differ, change how the code is split into functions.** In `RPSportsLytPlayerChange::Calc`, many reorderings all landed on the same 284-line diff. Moving the per-item body into a `static inline` free function that takes the member arrays as parameters fixed it; a member inline did not.
- **One extra value kept across a call can push other variables to the top saved registers.** Fixing the order of a global load (`sInstance` after the call, as in the original) let the loop variables drop back to the bottom registers.
- **Inside a loop, declaration order decides where a constant init is scheduled.** `int on = 0;` declared before the call's result local put `li on, 0` before the call.
- **Separate calls sharing a `bool` local can match where a loop does not.** Four `SetVisible(b)` statements gave the original's early register copies; a `for` loop gave one `mr` per call.
- **A `u16` local passed to an `s16` parameter takes a different saved register than `int`,** with the same `extsh` at each use.
- **MWCC emits vtables in reverse order of class declaration.** Where a class is declared, not where its key function is, decides the `.data` order. Defining the destructor first in a `.cpp` put it last in `.text`.
- **A class whose first base is non-polymorphic and whose polymorphic base sits at 0xC gets its own vtable pointer after the bases,** and a vtable with two (0, 0) headers (8 bytes larger).
- **dtk's automatic FORCEACTIVE list does not cover unreferenced vtables.** Add them to `force_active:` in `config/RSPE01_01/config.yml`.

## Habits found on 2026-12-21 (RPSportsLytBwgGlfScorecard)

- **A vtable split into two symbols can be one class with two polymorphic bases.** A 0x18-byte "vtable" with a `@12@` destructor thunk right after a class's vtable is the second half of that class's own vtable (a base such as `IRPSysHostIOSocket` at 0xC). Check the constructor, or its inlined copies, for "vtable + offset" stores before inventing a separate class.
- **Changing a local from `s32` (`long`) to `int` can move it many registers,** because mixed `int`/`long` comparisons create conversion temporaries.
- **Declaration order sets the saved-register order of user variables, not of compiler temporaries.** Declaring one long-lived local before or after another swaps them, but temporaries such as `i * 4` and `&array[i]` keep their own place.
- **PowerShell `Copy-Item` keeps the source file's modified time,** so ninja may not rebuild after a copy and you diff a stale object. Use `cp` in bash, or touch the file.

## Habits found on 2026-12-21 (single-function round, 18 units)

Saved registers and loops:
- **Moving part of a loop body into a `static inline` free function fixed swapped saved registers in four functions** (`RPBowSequenceEditor::fn_8034C230`, `RPBowNPCManager::linkNpcLanes`, `RPBowLaneManager::updateLaneItems`, both Bowling count `Calc`s). Declaration order alone did not.
- **A pointer set in both branches of an if/else** took a lower saved register than the loop's `j*4` temporary. A static inline helper that returns the pointer (`return pOut;` from both branches) fixed it, and also gave "`addi rX, r1, off` in each branch" for a pointer to a local matrix.
- **A list address kept in a saved register.** When an inlined member search loop keeps `this + offset` in a saved register and the original recomputes `addi` on each pass, write the search as a free `static inline` function that takes the list by reference (`RPSysResourceManager::LoadCompressed`).
- **A member inline can place a local where a static inline cannot.** Moving the open/close state machine into `inline void X::CalcState(const Ctx*)`, with `playerIdx` computed inside, gave `playerIdx` the original's register; passing it in as a parameter did not.
- **Calling a member through a static inline getter** (`GetPins(ctx)->isStanding(i)`) hoists the base address as a compiler temporary. A pointer local, a reference or a plain helper taking the pointer kept the wrong order.
- **Two walkers swapped in a loop that binds and then plays an animation:** load the element before the call and again after it (`p = a[k][i]; bind(p, panes[i]); p = a[k][i]; p->play();`).
- **A loop pointer declared inside the body** (`T* p = &arr[i];`, with the other array indexed directly) gave the original's base register; an outer pointer stepped with `p++` did not.
- **A ternary for a loop value can pick a different saved register than if/else,** even when both give the same branches. In an inline helper's loop, declaring the value local outside the loop swapped it with the counter.
- **An inline copy of a lookup can need a different declaration order than the out-of-line function** with the same body (`RPUtlMapData::Relocate` needed `u16 i;` first).
- **Passing a value already loaded as a parameter,** instead of re-reading the member inside the helper, fixed an r4/r5 swap.

Stack and floats:
- **By-value class arguments get stack slots top-down in creation order.** If the first call's copy sits below the second's in the original, route the first call through a static inline helper: temporaries made inside an inline get the lowest slots. Constant locals in an inline helper also sit below the caller's.
- **An inline helper that loads a member argument too early:** take that parameter by `const&` to delay the load.
- **A temporary built float by float, copied word by word to a second slot, then float by float into a member** is a `VEC3` passed by value to an inline setter.
- **Dead stores to a struct local stay; dead `f32` locals are removed.** A `VEC2` filled field by field and never read reproduces unused stack stores, and replaces `volatile` float stand-ins.
- **An `fmadds` with the int-to-float value first:** read the other factor through a pointer local (`*pScale * n`). Swapping the operands changes nothing.
- **`__fabs` on an `f32` difference stays double.** To get one `fabs` + `frsp` that is reused, assign `static inline f32 AbsF(f32 x) { return __fabs(x); }` to an `f32` local. Locals for loaded float operands can also shift float register numbers; reading fields in place may be needed.
- **A swap right after inline-helper results** (`da = Dot(); db = Dot(); t = db; db = da; da = t;`): MWCC merges the swap temp with the helper's return value and adds an `fmr`.

Calls, data and linking:
- **A 4-byte POD struct returned in r3.** When a result is split into bytes stored one by one through r0, the callee returns a `GXColor` by value (`GXColor c = fn(); c.a = x;`). Make sure such C functions are declared `extern "C"`.
- **Hand-written `setFrame(getStartFrame())`, `setFlags(0)`, `setEnabled(1)` is `RPSysLytAnmObj::play()`,** and `play((s16)(getFrameMax() - 1.0f))` is `playFromEnd()`.
- **Assert strings of a header inline break the hash when their owning unit is unlinked.** If that unit's labels are plain `lbl_` names (as for `EGG::Frustum::SetFovy`), rename them in `symbols.txt` to `@STRING@<func>` / `@STRING@<func>@0` with `scope:weak` so the weak copies fold.
- **A file-scope `static const` table comes out in `.rodata` before any function-local const array.** To put the local array first, declare the table `extern const` at the top and define it at the end of the file. Turning a local `const int[]` into a file-scope table made MWCC hoist its copy out of the loop.
- **A unit may need to define a table it reads** (`lbl_803CAB88` in `RPBowLytPin`) before it can link.

## Habits found on 2026-12-21 (near-miss round 2)

- **The order a value is first created in the source decides its register.** In `RPBowSound`'s random step, computing the new seed into a local, then reading the count, then storing the seed gave the original registers. A load can't move past the global store, so the read has to sit before the store in the source. An LCG seed like `nw4r::snd::Util::CalcRandom`'s must be `u32`; as `int` the two shifts fold into one `srwi`.
- **Loop walkers are incremented in the order of the counters that drive them.** When two arrays indexed by the same `i` get their pointer increments in the wrong order, give the second array its own counter in the `for` header: `int j = 0; for (int i = 0; i < n; i++, j++)`. Incrementing `j` at the end of the body did not work.
- **To scale an index before loading a loop bound** (`clrlslwi` first, then `lwzx base, idx` in the loop), pass `&array[idx]` to the inline helper and index `(*pp)[i]` there.
- **Moving an int-to-float conversion into a `static inline` helper** (`FromFixed(int v) { return v / 64.0f; }`) changes float registers even when the instructions are identical.
- **Declaring a float local at the top of the function can change its register** even when it is first assigned much later.
- **Pointer locals used only for a struct swap** (`VEC3* pA = &a; tmp = *pA; *pA = *pB; *pB = tmp;`) keep the structs address-taken while dot products on them stay written out. Address-taken locals change integer CSE elsewhere (kept pointers, reloads).
- **A loop guard written as `if (i < n)` after `u16 i = 0;`, around `for (; i < n; i++)`,** puts the counter's `li` before the guard and gives "two `beq` in a row" with the unroller's own check. A header local reassigned only inside that guard lets the zero-count path skip the reload.
- **Units compiled with `-inline deferred` emit functions in reverse source order,** and their `.sdata2` constants too: write the definitions in reverse address order (`RPBowSound`, `RPUtlKColChecker`).
- **A stripped function can be needed to place constants.** `RPBowSound` has `RPBowSndStripped` at the end of the file only to put `.sdata2` in the original order; its name and body are guesses.
- **Saved registers are assigned across the whole function.** Reordering declarations in an earlier inlined loop moves a later loop's registers, so a later loop can't always be fixed alone. Within one loop, a user variable declared later gets the higher register.
- **The order of `addi rN, r1, off` argument setups comes from the scheduler.** Inline wrappers, pointer locals and argument expressions don't change it.
- **A `pAnm` local that only lives in r3 can still shift other registers.** In `RPBowLytCountNagitaoshi::Calc`, using `pAnm->play()` instead of the hand-written calls moved almost every saved register; in `RPBowLytCount::Calc` it changed nothing.

## Habits found on 2026-12-21 (near-miss round 3)

- **Two loops written directly in the function, each declaring `T* p = &arr[i];` in its body,** make MWCC hoist one base address that both loops share (`addi r31, this, off; mr r24, r31`). If a later loop's value sits a register or two below the original's, the original may have used this shape instead of an inline helper with a walker passed in (`RPBowLytCount::Calc`). Check the original first: if it steps a walker (`addi rX, base, off`, then `+size` each pass), this shape is wrong (`RPBowLytCountNagitaoshi::Calc`).
- **Wrapping a static-inline loop call, and the code after it, in a member inline** can move a later value off the loop variable's register (`RPBowLytCountNagitaoshi::Calc`, 16 lines to 4). How much a helper call such as `play()` disturbs allocation depends on the inline structure around it.
- **Hoist an inlined lookup's loads into the caller.** If the lookup's header and count land in the wrong saved registers, read them in the caller into locals declared before the loop and assigned at the top of each pass, and pass them as parameters. Locals declared inside the loop did worse (`RPUtlMapData::Relocate`).
- **An `int` parameter on a small inline predicate** (`static inline bool InGroup(const Object&, int g)`) can reorder the caller's loop registers and `li` setups. `int`/`s32` and `u32` differ.
- **Search changes in combination.** In `Relocate` the `int` parameter alone and the declaration orders alone were each worse than the base; together they matched. A script that applies every combination of declaration order and parameter type and prints the diff count finds these quickly.
- **Address-of-local call arguments are scheduled in argument-register order** (`addi r3`, then `r4`, then `r5`) when nothing else reads them. `addi r4` comes first only when another instruction reads r4, such as `mr r5, r4` when one local is both source and destination (`nw4r::math::FRUSTUM::Set`). No source shape around the call changes this (`RPBowBallModel::Draw`).
- **Non-overlapping loops in one function seem to share saved registers in pairs** (inferred from `RPBowField::Draw`). Changing loop 1 reorders loop 2's values among themselves.

## Habits found on 2026-12-22 (Sports Common round 1)

- **MWCC puts the vtable pointer at 0x0 even when data members are declared before the first virtual.** A vtable pointer at 0x4 behind a plain member means a non-polymorphic base holds that member (`RPSportsBuildTimeViewer`).
- **The last zero word of a small vtable can be alignment, not a pure virtual slot.** Vtables are padded to 8 bytes. If the game creates the class with `new`, it has no pure virtuals.
- **A local copy of a class whose destructor is defined in the same unit** gets that destructor inlined to nothing. If the copy's address is not taken, its vtable store can disappear too.
- **`neg`/`or`/`srwi 31` right after a call that returns `bool`** comes from `f() != 0` or `f() ? 1 : 0`.
- **Separate `for (int i...)` counters per loop,** instead of one shared `int i`, can fix the counter register in later loops.
- **MWCC addresses several file-static `.data` arrays through one section-symbol base** (`...data.0`).
- **A local table's `.rodata` object can be one word longer than the array** because of alignment. Declaring `s32 t[10]` for a 9-entry table changed the whole function.
- **Template member functions are not inlined, even tiny ones.** They come out weak at the end of the unit's `.text` (`RPSportsStateMachine.h`).
- **After adding a source file, rerun `python configure.py`.** Until then ninja has no target for it.
- **Pass the full mangled name to `match.py diff` for destructors.** A bare `__dt__` can resolve to another class's weak destructor.

## Habits found on 2026-12-22 (Sports Common, engine and Bowling round 2)

Grouped by the units they came from. Most were seen in one or two functions only, so treat them as things to try, not rules.

### Sports Common base classes and scenes

- new T(f()) allocates before it calls f(). If the original calls f() first, put its result in a local.
- for (i = 3; i >= 0; i--) over a small member array gets unrolled; do { ... } while (--i >= 0); keeps the loop.
- ut::Color(u32) stores one word; Color(r, g, b, a) stores four bytes.
- Two by-value temporaries in an if/else had swapped stack slots when written in the function; moving the if/else into an inline member fixed it. The same block in two functions is a hint for this.
- if (x != 1) { switch } else { ... } puts the else block last in both code and string pool; use the string order to choose the branch sense.

### Layout buttons and cursors

- A loop containing a call is not unrolled. Four straight copies mean four written statements (often an inline helper).
- Alternating lfs/stfs when copying a Vector2f parameter: the parameter is a non-const reference and the fields are assigned one by one. With const& MWCC loads both before storing.
- Two list loops in different saved registers: one iterator declared before the flag and reused by both loops fixed RPSportsLayoutCursorBase::Calc.
- li rX, 0 after a call instead of before it: put the call's result in a local first, then `valid = result && active;`.
- A flag built with li 0/li 1 and then tested: an inline IsActive() returning `a && b` creates it. Testing two getters in the `if` gives direct branches.

### Fitness explain and result scenes

- Strings or constants pooled too early point to an inlined member defined at the end of the file; MWCC generates the out-of-line copy first and the linker strips it. A second local copy of a member is another sign.
- play(); setFrame(x); stop(); keeps both frame stores. reset(); setFrame(x); stop(); loses the first.
- A by-value struct result stored twice on the stack came from a static inline helper with a named VEC2 local.
- A `const char* const` scalar is not folded; it is loaded from .sdata2.
- match.py diff: lines that differ only as LBL against a static's name are not real differences. Check report.json.

### RP Utility

- const can move loads above the prologue. If the original has stwu first, make the method or pointer parameter non-const.
- `bne L; blr; L:` right after a beqlr is one `if (a || b) return;`.
- The order of int-to-float locals sets the stack slots.
- A member stored last in a constructor may be assigned in the body, not the initializer list.

### Menu frame

- const on a member function can change scheduling: `return !mpX->Foo(n);` loaded mpX before the stw r0 only when the method was const.
- Template member functions come out in declaration order; the order of their definitions has no effect.
- `return a && b;` gives li r3,0; bnelr. `if (a && b) return true; return false;` gives separate branches.
- `f32 m = c; m = cond ? m : -m;` loads the constant once; `cond ? c : -c` loads it twice.
- `if (a != X && a != Y) return;` gives two compares; ==||== or a switch gives a range check.
- A function that uses about three or more static arrays addresses them from the pooled ...data.0 base; with two it uses separate lis.
- A small inline setter that stores y then x gives the "0x4 before 0x0" store order for a returned Vector2f.
- `EGG::Vector2f p = pos;` on a by-value parameter gives the callee-side stack copy.
- `if (f() == 0)` and `if (!f())` can give different branch layouts.
- stop() before setFrame(x) gives the sth before the stfs.

### Title scene

- i = N - 1; do { ... } while (--i >= 0); keeps the loop even when N is 1; a for loop is flattened at N = 1. One shared int i across the loops fixed the counter register.
- BOOL x = a && !b; and `BOOL x = FALSE; if (a && !b) x = TRUE;` give the same instructions but different saved registers. Try both.
- Halved screen sizes: `int halfW = width >> 1;` with the cast at the use, static_cast<s16>(-halfW). s16 locals changed the register order.
- match.py can say MATCH while the hash fails: changing one function's loop shape can make MWCC inline it into another function of the file. Re-diff every function in the unit after an edit.
- A derived destructor with two beq in a row and a call to the grand-base destructor means the base destructor is inline in its header.

### Player and score

- An empty `case 0: break;` shows up as beqlr (or a beq to the end) in a switch; without it the compare tree differs.
- A call the original keeps out of line inside a switch: DECOMP_DONT_INLINE on the callee's declaration.
- If the original calls score.GetValue(i) before GetData(), read the value into a local first.
- If the original reloads a member before a setter, split the getter and setter into separate statements.
- `int newI = (int)(10*level); int oldI = (int)(10*old); s16 d = oldI - newI;` fixed a swapped subf.
- `RPSportsScore tmp; tmp = rNew;` keeps more of a temporary's stores than a copy-construct.
- const on a method also lets MWCC skip reloading a member after stores through the hidden return pointer. A by-value return that reloads this->m after writing the result needs a non-const method. (Dropping const fixed 6 functions in RPSportsPlayer and RPSportsScore.)
- `mr r0,r3` before each clrlwi: hold each getter result in a u8/u16 local before passing it on.
- Sort loops without an entry check are do/while; a reference `T& rI = p[i]` in the outer loop fixed RPSportsScore::Sort.

### Player number select

- Template members are emitted in the class's declaration order, not definition or first-use order. A member used only by a later-emitted member comes out after it.
- A small struct returned through a hidden pointer means the type has a destructor (EGG::Vector2f). VEC2 comes back in registers.
- An unused `EGG::Vector2f p = pos;` copy is kept in the output; the same copy as VEC2 is dropped.
- An inline helper that picks a value and is used as a call argument should be one local with if/else and a single return. Early returns or a ternary load the call's object too early.
- `x = f(); if (x != -1) flag = false;` needs the local; testing the call directly gave a branch-free subfic/or sequence.
- In `a = (a + n) % n; b = (b + m) % m;`, swapping the two statements fixed the scratch registers.
- A float pooled before the constants of the unit's lowest function came from a small member defined at the end of the file and inlined elsewhere.

### Wipe and 3D text

- `if (a != (last = b)) { prev = last; }` loads a first. Plain `a != b` followed by `prev = b` loads b first.
- Where an inline `!x() && y == 1` test sits can change registers; moving it from the callee's class to a manager method fixed RPSportsWipeText3D::Calc.
- Function-local, non-const `static const char*` tables: MWCC knows stores through `this` do not alias them, so their loads move above member stores. File-scope tables do not behave this way.
- `return cond ? true : false;` around an inline `a || b` getter materialises the bool.
- Declaring members before the first virtual function put the vptr last here. (This contradicts the round 1 habit about `RPSportsBuildTimeViewer`; the cause is not known yet.)
- A non-const int* parameter forces reloads between stores; const int* does not.
- Caching a member float in a local before several inline blends fixed Fade::UserDraw.
- Passing `f32 zero = 0.0f;` to a VEC2 constructor delays the constant load.
- Declaring pointers before an index and assigning them later changes the callee-saved register order.

### Player tag layouts

- An inline member getter can fix saved registers when a direct field read does not: mgr->GetInfo() fixed RPSportsLytPlayerTag::SetShow (24 lines to 0).
- Declaring `int i;` at the top of the block, before the other locals, swapped the counter with a pointer local.
- An index computed twice came from two separate locals in separate scopes.
- `a + f() + 50` with the sum in r3 came from a separate `int base = a + f();`.

### Training menu and results

- Constants follow function generation order, so a helper that is always inlined and then stripped can still place a constant or string first.
- By-value and temporary objects sit lower on the stack than named locals. Moving code into an inline helper swaps them (GXColor, RPSportsScore, VEC3).
- Passing nw4r VEC2 to a const EGG::Vector2f& parameter makes a hidden temporary; the member type has to match.
- `for (;;) { if (p->kind < 0) break; p++; n++; }` keeps the test at the top; a while loop is inverted.
- `if (a || b) return true; return false;` differs from `return a || b;`.
- A static array of structs with a constructor is filled in __sinit, in field order.
- Discarded int-to-float conversions still use a stack slot.
- Calling a getter in each condition, not through a local, changed register choice.

### Mail manager

- Reading a singleton or member pointer through an inline getter, instead of the global or field directly, changes its register priority. This fixed swaps in four functions.
- `T* p = static_cast<T*>(voidArg)` moves a parameter to a different saved register; where the local is declared then decides r29 or r30.
- `cond ? Enum_A : enumVar` as an argument only matched when the variable had the enum type.
- Passing a string literal through an inline Append(buf, str) loads the literal (r4) before the buffer (r3); a direct wcscat call does the reverse.
- A non-static `const s32 arr[]` local loads all its words up front; static const does not.
- `1 - f(x)` gives subfic; `f(x) ? 0 : 1` gives cntlzw/srwi.
- `T& r = arr[i];` inside a loop changed register allocation and compare operand order compared with repeated arr[i].x.
- `a() > b()` can make MWCC call b() first.
- `cmpwi r3, 0` after a call that loads a byte means the function returns BOOL/int. A u8 return gives clrlwi.
- `Step& r = *p; p++; r.id = id;` stores through the old pointer; `p++->id` does not.
- `BOOL w = !cond; if (w) return; Set(id, w);` reuses the tested value as the stored zero.

### Fitness layouts

- Strings inside an inline function go to their own @STRING@ object, not the unit's pool. If the target uses the pool, the code was written out in each place.
- An unused `static const char*` still puts its string in the pool, and the linker strips the pointer. Making the pointer itself const moved it to .sdata2 and broke the match.
- An unused `static const char* const` table adds its strings without shifting .data offsets; a non-const table shifts them.
- `T x = f();` inside an inline helper puts the temporaries low in the stack frame; written directly in the function, they sit higher.
- getFrameCtrl()->getEndFrame() and getEndFrame() give different register allocation.
- `(p + n)[k]` gives one base plus offsets, while p[n + k] recomputes each index.
- `u16 sum += u16 call` gives an unmasked add; an int sum adds clrlwi.
- `T x; x = f();` can drop the struct-return copy that `T x = f();` keeps.
- `u16 >= const` gives cmplwi; casting to int gives cmpwi.

### Base scene

- Repeating arr[i] on a local array in two calls is loaded once and gets different registers than a named local.
- Nested call arguments (`f(GetB(p), GetA(p))`) allocate differently from named locals.
- Holding the inner call of g(f(x)) in a local first can change whether MWCC auto-inlines the function.
- Helpers the linker stripped still leave traces: their strings share the pool and their constants set the .sdata2 order. Write these as plain members, not `inline`.
- `for (...; no++, i++)` and `i++, no++` order the increments differently.
- `mgr->A(mgr->B())` keeps the instance in a register; two separate GetInstance() calls through a local reload it.
- `1.0f == member` inside an inline bool getter gives the original load order; returning the float from a getter does not.

### Mii figures and remote entry

- match.py does not check string contents. One wrong letter in a pane name ("Menber" is the game's spelling) only showed up in the SHA-1.
- A template member defined outside its class pools its strings with the file. Defined inside, they get separate symbols.
- `const` on a local array changes how often a loop bound is reloaded.
- Brace-initialised _VEC2 arrays are copied from .rodata; VEC2(x, y) elements load each float.
- Temporaries in the function body and in inlined helpers get different stack slots. If only the slots differ, move the code in or out of the helper.
- `a().f() < b().f()` evaluated the right side first; use two locals for left first.
- Declaring one shared `u16 i` at the top fixed the registers in one LoadResource.
- Moving a loop into an inline member, or swapping an inline helper's parameter order, swaps saved registers.
- `for (i = N; i < N + 1; i++) if (x) return true; return false;` keeps the branch; a plain if becomes cntlzw.
- `if (a >= 0 && a < MAX) { ... } return false;` gave the original branch layout where early returns did not.

### Player select

- `b ^= true` on a bool gives xori/neg/or/srwi.
- Two-entry pointer tables in .sdata2 may be split in symbols.txt.
- An index in an enum-typed local keeps li/mulli; an int local folds it.
- `const` on an inline getter can stop reuse of an already loaded member.
- Wrapping a call argument in an inline member getter changes saved-register order.
- `int b = 5; if (x) b = 6; return b;` keeps the branch; a ternary gives cntlzw.
- `pos.set(x, y)` evaluates y first. Out-pointer bools in an inline helper get reversed stack slots.
- `return A() || IsEnd();` with IsEnd() a nested inline gives li 1 then li 0; writing both tests out reverses it.
- In an inline, `if (a && b) return true; return false;` gives li 1; b; li 0, while `return a && b;` gives li 0 first.
- `s32 index = num - 1; arr[index]` gives add rX, num, this; `arr[num - 1]` gives add rX, this, num.
- An s32 local for a u8 getter result puts clrlwi at the assignment; a u8 local delays it.
- An inlined helper's strings join the unit's pool only if it is not declared `inline`.
- When only saved registers rotate in a loop inside a large state dispatcher, move that state's body into an inline member. This took RPSysPlayerSelectScene::Calculate from 40 differing lines to 0.

### RP Kernel windows and pause menu

- `mFlags = mFlags | a | b` on a TBitFlag reuses the value the preceding `if` loaded; setBit() and set() reload it.
- `if (a) return; if (b) return;` and `if (a || b) return;` differ as `beq` against `bne; b`. Each form was right somewhere.
- Moving a whole loop into an inline member fixed swapped saved registers when moving only its body did not.
- An auto-inlined helper marked `inline` pools its strings separately. Without the keyword, and defined at the end of the file, they go first in the shared pool.
- `x == i` against `i == x` decides the subf/subfic/neg operand order.
- Read a member into a local before a switch if the original loads it once ahead of all the cases.
- In if/else blocks that set a member and a local, store the member first, with the local declared at the top of the function.
- A redundant `if (n != 0)` around a `for` adds a second `beq`. The loop alone already gives `beq; b`.
- A non-const pointer parameter (u8*, not const u8*) fixed register order in ProcessTagRuby.

### Near-done engine units

- A file's vtables come after all its jump tables in .data. A vtable in the middle suggests two source files.
- A class with only implicit virtuals emits a weak vtable and destructor wherever its constructor is inlined. Declaring the destructor out of line stops that.
- `int` and `s32` (long) count as different types when MWCC reuses a common subexpression. Mixing them makes it recompute a value.
- `int s = f(); if (s >= 0) { switch (s) ... }` gives the `cmpwi cr1` / `blt cr1` form.
- An inlined bool function with one `bool r = false; if (...) r = true; return r;` uses a single result register; `return a && b` used two.
- Moving a repeated loop into a helper function can fix the loop counter's register. Put the helper in the .cpp: in a header, its strings go to .data.
- Writing results straight to the output struct, with no locals, fixed getSpinQuat.
- Reading one member through the pointer and the rest directly fixed an r5/r6 swap in KCol Init.
- Declaring all locals at the top of the function cut CheckSphere from 36 to 18 lines.

### Skill and fitness graphs

- A const inline getter forces a member reload where a direct read reuses the register (fixed CalcResultAge).
- `idx++, i++` in the for header is not the same as `i++, idx++`.
- In an inline that returns a color, declaring the f32 rate local before the color copy fixed DrawTriangle.
- `(a + b) / 2.0f` on VEC3 matched where `* 0.5f` did not.
- `end = p->pos` (struct assignment) and a Point& reference fixed register order. `start.x = c ? a : b; up.x = down.x = start.x;` gives the odd frsp copy.
- An inlined helper can give other registers than the same body written out twice.
- An early return on `!a || !b || c == TRUE` gives `bne; b end`, which nested ifs do not.
- `Month& r = arr[i]` inside each loop fixed most of MergeMonths.
- Strings in a header's inline functions leak into the string pool of every file that includes it. Keep such constructors in the .cpp.

### RP System

- An implicit destructor and an in-class `virtual ~X() {}` are emitted in different orders among the weak functions. Object diffs still say MATCH; only the hash catches it.
- Moving a whole loop into an inline member fixed a saved-register swap that about 90 other variants did not (resetOldData).
- A leftover `u32 size = 0; if (size > 0) {...} else {...}` compiles away but changes register allocation.
- `u8 v = f(); p->g(v);` loads p after the call; `p->g(f())` loads it before.
- An enum compare gives cmpwi; a u32 variable or cast gives cmplwi.
- Setting struct fields one by one gives immediate stores; `= {...}` copies from .rodata.
- s32 loop counters instead of u8 or int fixed saved registers in two functions.
- To evaluate a reference argument before a call, pass it through an inline helper.
- Struct swap `temp=a; a=b; b=temp` matches the interleaved byte copy.

### Bowling sequences

- Trivial inline getters as arguments change register order, and fixed the last swaps in six functions.
- bool against u8 shows in the asm. `!x` stored to a u8 gives extrwi, to a bool gives srwi. An inlined helper result passed to a u8 parameter adds clrlwi; bool to bool does not.
- An inline setter taking a computed bool evaluates the bool first and gives it the higher register; a named local swapped the two.
- A one-line inline wrapper around a call changes inlining depth: the callee was no longer called directly.
- Write flags as one expression (`flag = !a && !b`), not `flag = 0; if (...) flag = 1`.
- In inline bool helpers, an early `return true;` then `return a || b;` fixes pointer/flag register pairs.
- A function returning MTX34/VEC3 by value, assigned directly, gets a low stack slot; named locals get high slots in declaration order.
- An int result avoids the normalising code that bool adds.

### RP Graphics

- `x / 2.0f` gives `fmuls f0, f0, fHalf`; `x * 0.5f` swaps the operands.
- A color set in the member initializer list as `mColor((GXColor){0, 0, 0, 128})` gives interleaved lbz/stb pairs. A body assignment does not.
- Weak inline virtuals come out in class declaration order, not vtable order. Vtables come out in reverse order of class declaration, so include order matters.
- Explicit inline destructors on the light and fog managers gave the original order. Implicit ones came out swapped.
- A non-inline function that is inlined everywhere still places its weak callees and static tables, even though the linker strips it.
- A template base's constructor is not auto-inlined. `const u16` on its parameter fixed a store order.
- A local for `frame - (int)frame` before the call fixed argument scheduling.
- After resizing a symbol, delete the stale `gap_...` line that dtk wrote to symbols.txt, or the split fails.

### Bowling director and cameras

- `* const` on a local pointer set through inline getters swapped two saved registers into place; reordering declarations did not.
- A `const` pointer parameter can fix prologue scheduling.
- A constructor on a struct nested in arrays shows up as loops in a static local's guarded init.
- A struct of only bools copies byte by byte.
- A dead float computation in an `if` body keeps the test.
- Loading a constant or factor into a local first fixes load order.
- Declaration order of float locals at function top picks the saved FP registers.
- For two interleaved curve lookups, compute both frame values first and access the table directly, not through a pointer local.
- VEC3 locals: assign by component and declare in reverse for the stack order. Returning VEC3 from an inline member writes straight to the result.
- `BOOL` instead of `bool` for a stored comparison changes register allocation.
- Wrapping a large inline in another inline can stop nested inlining.

## Habits found on 2026-12-22 (Bowling round)

Also things to try, not rules.

### Director, sequences and camera data

- Units without deferred inlining: with it, a GXColor initializer comes first in .sdata2. If the original has it between two functions' floats, the unit was probably compiled without it. Use `-pragma "defer_codegen off"` and put the source in address order.
- The first non-inline virtual declared decides which file emits the vtable. Moving the destructor's declaration changes the file but not the slots.
- Vtables come out in reverse order of class declaration, so include order matters.
- `std::sinf(x)` and `(f32)std::sin(x)` give the same instructions but different float registers.
- The order of float locals decides the registers. In calculateCameraPose, start pitch, start yaw, end pitch, end yaw, then pitch before yaw went from 22 lines to 0.
- A function that fills a struct through its first pointer argument often returns it by value. MWCC only builds it in place if the class has a constructor.

### Near-done units and collision

- `const` on a pointer parameter (or a const method) moves loads above stores and changes saved registers. It fixed RPBowRemote and both KCol searches.
- A const local pointer lets MWCC reuse a loaded field across a store to a local array (pFace in fn_80334EFC).
- `f32 x = a - b; rel.x = x;` for one component only can fix all float registers (75 lines to 0, together with the const pFace).
- `x = expr; return x;` forwards the stored global across a later call; `return (x = expr);` does not.
- RandI/RandF: the old note that they need optimization_level 3 is outdated. With the calcRand change, `(std::rand() * RandU16()) % max` matches at normal -O4.
- An empty unrolled construct loop in a constructor means the array's element itself holds an array of class objects.
- A local array with an initializer inside a loop hoists its .rodata address differently from copying a named const global.
- `add r0, r0, r4` for offset plus base needs integer addition, `offset + (u32)base`.
- A lone `blr` "function" after a tail call (`bctr`) can be the caller's dead return. Check for references.
- Loop bounds re-read from memory: write the member expression in the loop condition, not a local.
- RPSysLytAnmObj::play() replaces hand-written setFrame/setFlags/setEnabled blocks.
- An inline taking `const PinStatus&` reuses the loaded count; non-const reloads it.
- A local `const Struct arr[4] = {...}` gives the lwzu word copy. An unused `VEC3 v(0, 0, k)` leaves partial dead stores.
- Copying a float parameter to a local can fix mr scheduling.

### Pins, rigid bodies, objects and player

- Inline depth changes saved-register choice. Moving code into or out of a small inline can fix a register-only diff.
- Reusing one variable (`s = 1.0f / len; c = s * a; s *= b;`) fixed 64 lines in fn_80327F0C.
- A `const` pointer parameter can move a load earlier (fn_8031EFE4).
- Constants hoisted out of a loop: naming only the loop limit as a local before the loop fixed their load order.
- `T a[] = {T(), T(), T()}` constructs and destroys each element separately, with no array helper calls.
- A string passed through an inline helper inside a loop gets hoisted. Pass it directly to keep it in the loop.
- `const int&` in an inline keeps a reload from memory on each pass; a plain int gets hoisted.
- A VEC3 inside an inline getter takes a lower stack slot than the caller's temporaries (renderEntities).
- An unused static const string table is still emitted, and it shifts string offsets.
- `for (i = 0; i < 1; i++)` gives `add rD, index, base` operand order.
- `color.r = color.g = color.b = 0` stores b, g, r.
- Static const objects go ahead of literals in .sdata2.
- Duplicated strings from an inline in a shared header: give the original's string labels their weak `@STRING@...` names in symbols.txt, or .data grows and the hash fails.

### Lanes and lane collision

- Small inline getters change register allocation a lot. GetPinVecs(PIN(i)), GetVecRadius(pVecs, k), GetObstacle(mgr, i) with IsActive(pObstacle), and GetBallSize() each closed a gap that reordering did not. Try them first when only registers differ.
- `const f32& rReach = reachSq[k];` declared before the distance math fixes the order of loop pointers.
- Naming `f32 reach = a + b;` before the vector math fixes float registers.
- Computing speeds before the relative velocity can fix a whole block.
- Bind a returned Vector3f to a VEC3 local to get the original's temporary and word copy.
- Pass temporaries to a pointer parameter through a small const-reference helper. This keeps left-to-right evaluation and the low stack slots.
- Declaring test-line structs in reverse order of use gives rising stack addresses.
- Constants go to .sdata2 in order of first use in an expression. Naming a subexpression moves its constants ahead of the outer factor.
- `v *= 1.0f / dist` and `VEC3Scale(&v, &v, 1.0f / dist)` allocate registers differently.
- `match.py diff` does not refresh build/.../src/*.o. Build the object with ninja before comparing raw objects.

### Scene, opponents and swing analyzer

- Const matters for reloads. MWCC does not merge a load made through a const pointer with the same load through a non-const one. If the original reloads a field for no clear reason, make one access const (three places in fn_8031C3F8).
- Try dropping `const` from a pointer or reference parameter when only scheduling differs. It took fn_8031C3F8 from 92 to 4 lines and finished CalculateNpcThrowVelocity. A const_cast in the body did not help there.
- Copy a member to a local in a wrap loop (`int num = size; while (i >= num) i -= num;`). It fixed register order across the whole function (547 to 287 lines).
- Assign whole VEC3s between members (`a[i] = b[i].v`) for the original lfs/stfs copies; copying field by field reloads the base pointer each time.
- A plain (non-inline) helper that is inlined at its only call still places its constants in .sdata2.
- Read y and z into locals before `atan2(z, -y)` when the argument order is off.
- By-value struct arguments and returns explain the stack order of temporaries.
- Calling a function directly, not through an inline getter, put a kept pointer above the string base register (OnLoadResource, 62 to 15 lines).
- A struct holding the array (RPBowWall) changes the shape of the array constructor loop.

### Controls

- An extra `beq` in a derived destructor means there is an intermediate class. A vtable stored there identifies it.
- The nesting level of inlined constructors changes the saved registers around a neighbouring `new`.
- A `const f32&` to a table element fixes the `add r3, r0, r4` form inside loops.
- `x / 2.0f` and `x * 0.5f` give different operand orders.
- `const` table sizes defined at the end of the file stay loaded from memory.
- A class passed by value shows up as an extra word-by-word copy on the stack.
- If a by-value helper also takes a flag, read the flag inside the helper. As a parameter it is loaded too early.
- Argument load order at a call can reveal the parameter order, even between int and float registers.
- Copying a pointer such as pHolder to a local before an inlined setter fixed its registers.
- `long` and `int` indices give different code: with `long`, `idx + 1` folds into the load offset.

## Habits found on 2026-12-22 (Tennis round)

Also things to try, not rules.

### Player movement

- `f32 x = p->x; x = __fabsf(x);` fixed an f1/f2 swap that `f32 x = __fabsf(p->x);` did not.
- Holding a u16 getter's result in a `u32` local before a float division fixed two swapped saved registers. A `u16` local or a direct call did not.
- Load the second factor into its own local after the call (`t = TanDeg(..); near = p->mNear; near * t`) to fix float registers.
- `const VEC2& r = table[i]; f(r.x, r.y)` gives `lfsux`. Indexing twice does not.
- A struct of two VEC3 in an aggregate initializer builds stack temporaries and copies them word by word. A plain VEC3 array stores directly.
- If a store sits late in the original, look at which helper owns it. Moving the store out of an inlined helper fixed two functions.
- Two locals in an inlined body get the opposite stack order from the same body written directly.
- `f32 a = x - y; a -= k;` keeps both subtractions in the same register.
- A constant that appears early in `.sdata2` but is used late can reveal a stripped function.

### Layouts

- `s32` (long) and `int` give different code. A `s32 i` loop index made `&mButtons[4 + i]` match where about 40 `int` forms failed. `s32 chan` fixed a register swap.
- Declaring `const char*` locals once outside a loop, then assigning them inside and again after it, fixes string registers.
- Swapping two independent declarations can fix a single moved `addi`.
- If the original calls small functions that ours inlines, and the vtable order is also wrong, suspect two source files.
- An empty inline virtual is emitted (weak) next to the function that calls it, even though the call is virtual.
- `x = NULL;` in the constructor body can follow any order. The init list always follows member order.
- Name tables: a local `const char* const names[]`, one shared `int i`, and `do { } while (--i >= 0)`.
- An inline flag test such as `IsClosed()` must be non-const, or the flags load again.
- `VEC3 pos; pos.x = ..;` and the constructor load in different orders.
- Whether a function is auto-inlined depends on its statement count: if/else instead of ternaries stopped it.

### Icons, audience and replay

- An extra named local can push a function over the auto-inline limit and keep the call.
- `a() | b()` calls `b` first.
- `T data;` declared before the node pointer swaps their registers when the result is unused.
- Constant load order before a loop follows first use, so reordering field writes fixes it. A step kept in a plain `f32` local loads before the loop's other constants; `const f32` or a literal does not.
- `*(p + i - 1)` folds the constant into the load offset; `p[i - 1]` does not (outside loops).
- A BOOL local passed to a `bool` parameter gives `or/srwi/rlwimi`; passing the call directly gives `rlwinm/rlwimi`.
- Bubble sort needs nested `do/while (--i >= 1)`; a `for` gives `mtctr/bdnz`.
- `x *= b / y; y = b;` without a ratio local fixes a float register swap.
- Moving a loop body into an inline item method fixed a register-only difference.
- Arrays or colours split across several `lbl_` symbols give label-only diffs; merge the symbols.

### Sequences

- Inline getters change register order: `pMain->GetLayoutManager()->GetLytPosSelect()` allocates differently from reading the member directly. When only registers differ, add the getter first, then permute the declarations.
- Hoisting a declaration to the top of the function and assigning it later also changes the order.
- `a->SetSplit(b->IsVersus())` loads `a` before the call. If the original loads it after, store the result in a local first.
- `(x == 1) | (x == 2) | (x == 3)` gives the branch-free cntlzw chain. `||` becomes a range check.
- `if (p0->kind == 1 || p1->kind == 1)` loads the second value late. If the original loads both first, use two locals.
- A GXColor literal returned by value from an inline function gives each use its own .sdata2 constant.
- A loop inside an inline helper can get other registers than the same loop written in place.

### Court objects, sound and swing analyzers

- Inline limits: `#pragma inline_max_size(N)` at the top of the .cpp can explain a constructor whose pool or list helpers stay calls. Pragmas around a single function have no effect with `-inline deferred`; what counts is the state at the end of the file.
- If weak destructors come out in the wrong order, define the owner's destructor inside its class.
- `do {} while (--p >= begin)` stops pointer fill loops from unrolling, and `while (--i >= 0)` avoids mtctr/bdnz.
- `mfcr; extrwi.` before a branch is an inlined `bool IsGreater(f32, f32)`. With `cntlzw; srwi` added, it is `cond ? 0 : 1` passed to an inlined function, or `return !IsGreaterEqual(a, b)`.
- A double `cntlzw; srwi` is `BOOL a = x == 0; int b = !a;`. One expression folds.
- `f32 s = 1.0f; s -= t;` instead of `1.0f - t` swaps two float registers.
- `-width` gives `fneg` only from a non-const local. A `const f32` becomes a second constant.
- The order of float locals sets the load order and the registers.
- A stripped or auto-inlined member still places its constants in .sdata2 at its own position in the file.
- A reference to a member (`VEC3& rPos = p->mPos`) avoids reloading the pointer for each store.
- A random seed can be a function-local static inside a static inline function.

### Base classes, managers and the main class

- An explicit `virtual ~X() {}` puts the destructor at the end of `.text` with the other inline virtuals. An implicit one comes right after the normal functions.
- Weak inline virtuals and virtual tables follow class declaration order in reverse, so include order matters.
- A constant used only by an inlined constructor whose stores are overwritten still takes a `.sdata2` slot. It can point to default values in a base or argument struct.
- If the original reuses one compare for a check and the assert after it, the check is inside the same class. A getter called from outside reloads the member.
- `mr r3, rX; b end; li r3, 0` at the end means the function returns directly, not through an inlined wrapper.
- A member loaded only just before the call means the inline helper reads the member itself. Passing it as an argument loads it early.
- Two switch cases that only `break` get merged. Use `return` in one of them if the original keeps both.
- An unused `static const char*` at file scope keeps its string in the pool.
- `-inline deferred` emits functions in reverse source order.
- `T* p; while ((p = Next()) != NULL)` tests at the bottom; declaring `p` in the condition tests at the top.
- `size.x / 2.0f` loads the size first; `0.5f * size.x` loads the constant first.
- Local declaration order sets register numbers separately from assignment order.
- Small functions after a destructor thunk belong to the next unit.

### Avatar and Mii manager

- Declaring a pointer without a value before another one, then assigning it later, swaps their saved registers.
- The declaration order of f32 locals at the top of a function decides the saved float registers.
- A `T* const` local fixed registers when the value came from an inline getter with a cast.
- `(a == b) | (flags & x)` gives the combined `rlwimi.` test. `||` gives two branches.
- A loop body moved into an inline function changed the registers of its counter and index.
- A named `pEnd` local stops the compiler from computing `p + num` again in a nested loop.
- A step-2 counter variable turns array accesses into moving pointers. An index computed from `i` gives base plus offset.

### Rules and training sequences

- A const inline getter in a declaration (`GetSequenceManager()->GetRuleX()`) changes the register order. Reordering the declarations often does nothing until the getter is there. A getter on the last read of a chain (`mpData->GetPlayer()`) can also fix a single register.
- `do { } while (--i >= 1)` and the equal `for` loop gave different registers for the other locals.
- If a product is stored in a local before it goes to an inline rounding helper, `fmuls` and `fadds` stay separate and the constants keep their order. If it is passed as an expression, they can fuse into `fmadds`.
- The position of a destructor in `.text` shows how it was written. Implicit destructors come out in another order than explicit `{}` ones, and an inline destructor in the class can land after the implicit ones.
- The include order sets the order of the weak vtables in `.data`.
- A BOOL built with `neg; or; srwi` means the condition was negated into a variable. A plain `cmpwi` means the value was stored directly (`isWait = IsPlaying()`).
- `if (a) return; if (b) return;` gives `beq`. `if (a || b)` gives `bne; b`.
- `mask & x->getTrigger()` and `x->downTrigger(mask)` swap the operands of `and.`.
- Zeros at the end of a unit's `.rodata` can be the next unit's 32-byte alignment. Use `align:32` in `splits.txt`.

### Player

- MWCC reused a member load across blocks only when both reads were at the same inline level. A nested inline helper made it read again. Storing the inline result in a local before the `if`, with the rest of the condition written out, fixed it.
- Members of a class template come out in reverse declaration order. The exception is the members before the first one that uses a template member not used yet: those come out first, in declaration order.
- Overloads with the same name are grouped, so a function that is out of place has another name.
- Vtable order followed the include order.
- Thunk order follows the base class declarations, so an explicit base destructor moves the destructor thunk.
- `a = b = -1.0f` put -1.0f before the 0.0f of the condition around it. Two statements fixed the order.
- A stored `1.0f - t` declared before `t` fixed registers. A small inline getter fixed the loop registers in another function.
- Making a call through a small inline function changed the argument load order.
- An `int` argument is ambiguous between `u32` and `unsigned int` overloads. A typed variable or constant picks one.

### Ball, swing and controllers

- A loop body moved to a `static inline` helper that takes `const f32&` fixed all registers in one function. It also made the caller small enough to be auto-inlined elsewhere.
- Stack slots go in reverse declaration order: the last declared local gets the lowest address.
- `x = a; x *= b;` instead of `x = a * b;` fixes `fmuls` operand order and registers.
- Declare one pointer before another and assign it later to swap their registers.
- A local for one float argument swaps the load order of two float arguments.
- Read back the member just stored, not the local, to avoid a second load.
- `VEC3& r = *mpTrail;` before member copies avoids pointer reloads.
- `if (n <= 10) { if (n < 10) ... }` gives one compare with `bgt` and `bge`. `n < 10`, then `n == 10`, does not.
- `do { } while (--i >= 0)` is not unrolled; the matching `for` loop is.
- Inline random code: change the static directly and read it again in the caller. A local copy does not match.
- `!x || x == 1` keeps two compares; `x == 0 || x == 1` is merged into one.
- Constants at the start of `.sdata2` that no function explains suggest a stripped function at the end of the source.
- An 8-byte POD struct returned by value has no extra stack copy; `VEC2` adds one.

### Target and wall

- Reads through a `const T*` parameter are assumed not to alias stores, so they are hoisted. If the original reloads after each store, use a non-const pointer.
- An extra inline layer can swap two saved registers back to the original order.
- A 2D distance kept in a VEC3 leaves a 12-byte slot; VEC2 gives other slots.
- `f32 d = 34.0f; d *= d;` gives an `fmuls` before the loop.
- A literal in an auto-inlined member goes to the string pool. In an `inline` one it becomes a weak `@STRING@` object.
- A static inline `AddScaled(&dst, x, scale)` loads the scale first.
- Explicit empty `case 0: case 1: break;` gives the extra `bge`.
- `bool a = s == 0; bool b = s == 1; return a | b;` gives `cntlzw`/`cntlzw`/`or.`.
- An `int` local for a u16 count gives `cmpwi`, not `cmplwi`.
- `x += 160.0f; int c = x * 0.25f;` puts 160 before 0.25 in .sdata2. As one expression they come out reversed.

### Cameras

- Copying a changed variable into a new block-scoped local, instead of reusing it, fixed most saved registers in one function.
- `pManager->mpPlayers[i]` instead of the inline getter swapped two saved registers.
- Declaring a pointer first and assigning it after the object it comes from swapped r30/r31.
- Float locals for both `VEC3Scale` factors, declared before the calls, fixed the registers. Inline expressions did not.
- A separate local stops `fmadds`/`fmsubs` fusion: `f32 square = x * x; square - 1.0f`.
- Name a `pow` result used as a divisor (`f32 distSq = std::pow(dist, 2.0);`). It fixed a saved float register and the constant order.
- `int i = ...; a[i]` gives `lfsx` + `add`. `a[expr]` gives `lfsux`.
- An f32 local holding 0.0f, cast to int, keeps the `fctiwz`. A literal folds.
- Take the object pointer into a local before a call with a by-value colour literal. This loads the object first.
- Brace-initialise an aggregate such as `RPUtlDir` so its members are evaluated in order.
- `mBaseDir = mDir = DIR_IDENTITY` stores the loaded words twice.

### Inline limit pragma

- `#pragma inline_max_size(N)` acts on functions defined inside a class too, not only on automatic inlining. Its effect is not monotonic near the limit, so test neighbouring values before trusting a range.
- `inline_max_size(512)` gives the same code as no pragma in the five Tennis pool units, so 512 may be the default.
- No single value fits every Tennis pool unit (256 breaks RPTnsBallManager), so treat this pragma as a diagnostic: it shows which helpers the original did not inline. Do not mark a unit Matching because of it without the owner's approval.

## Habits found on 2026-12-22 (Golf, Baseball, Boxing and shared code round)

Grouped by what the diff shows. Each one fixed at least one function. They are things to try, not rules.

### Const and parameter types

- Check const on pointer and reference parameters early. It fixed functions that were 18 to 241 lines off.
  - The original stores before it loads: the parameter is probably not const (`RPUtlMath::SlerpMtx`, `RPUtlMath::LerpBasis`, `RPSportsKokeshiMgr::CalcMtx`).
  - Loads sit above stores: it probably is const (`RPUtlLytFrameCursor::SetTarget`).
- A const pointer parameter can change the caller too. The compiler may keep an extra walking pointer for `f(&arr[i])`. `T& r = arr[i]; f(&r);` removed it in `RPGolBallManager::CalcModel`. After such a change, compare every caller, also in units that are not linked.
- A const getter groups its three float loads. A non-const one mixes `lfs` and `stfs`.
- `const f32&` on an inline helper keeps the load order of its argument. `T* const` forces a copy.
- A getter that returns an enum instead of an int can change registers in the caller. A local that holds the result may need the enum type (`RPSportsLytTrainingResult::SetupTexts`).

### Load and store order

- `mCurrentId = 0; mpCurrent = mpCameras[mCurrentId];` keeps the store before the load. `mpCameras[0]` moves the load up.
- `b->x = b->y = value` avoids reloading the pointer.
- Calling through getters keeps a loaded pointer. Direct member access reloads it.
- An inline setter with two members groups their loads.
- `v.x = ..; v.y = ..; v.z = ..;` runs in x, y, z order. `VEC3(x, y, z)` loads its arguments from last to first.
- Reading a member into a local before an `if` moves the load above the first branch.
- `f(3, c ? EnumA : EnumB)` keeps a branch and sets the other arguments first. Plain integers become branch-free.

### Swapped registers

- Bind a reference to an array slot before the other array accesses of the loop.
- Fetch a singleton through an inline getter, or without one. Try both.
- Declare an index before the loop flag. One counter declared at the top and shared by all loops can fix callee-saved registers.
- Declare a pointer before another one and assign it later to give it the higher register.
- Move a small `if`/`else` or `switch` that picks a value into a static inline.
- A redundant `static_cast` on an inline getter's result can free the first register.
- `x = x % N` and `x %= N` differ. So do `high = toss; high += k;` and `high = toss + k;`.
- `x / 4.0f` puts `x` first in `fmuls`, `x * 0.25f` puts the constant first.
- `x = StepUp(x, step, max)` with a named sum inside the inline fixes a capped add.
- One expression instead of `+=` steps fixes `fmadds` registers. A sum in its own local prevents `fmadds`.
- Compare with r14 to r31 masked as well. A register shift can hide the best shape in the raw line count.

### Copies

- `RPUtlVec3` to `RPUtlVec3` copies with `lwz`/`stw`. Through `const VEC3&` it copies with `lfs`/`stfs`.
- A user copy constructor that assigns x, then y, gives float copies. A struct with an inline destructor is copied member by member.
- A struct that holds one float copies with `lwz`, a plain `f32` with `lfs`.
- `MTX34 m = MTX34(f());` makes an extra matrix copy. `MTX34 m = f();` does not.
- If a loader copies several members at once, they are one struct (`RPBoxBoxer`, 0x244 to 0x260).

### Booleans, branches and loops

- `if (a || b) return true; return false;` differs in size from `return a || b;`.
- `a == X || a == X + 1` becomes a range test only through a local copy.
- `!u8` stored in a `bool` gives `srwi`, in a `u8` it gives `extrwi`.
- An inline is called, not expanded, inside `?:`.
- `while (--i >= 0)` gives `subic.` and `bge`. An empty `do { } while (++i <= N - 1);` survives, an empty `for` is removed.
- Empty `case` entries add an extra `blt` or `bge`.
- An extra live register at the end can mean that the function returns the value.

### Stack slots

- Aggregates inside an inline helper take their slots in the opposite order. Two nested helpers move a temporary to the lowest slot.
- An uninitialised vector takes its slot from the place of its declaration.

### Constants, strings and vtables

- Stripped functions still count. An unused or always-inlined member sets the order of constants, strings and weak destructors.
- Strings are pooled in code generation order, so with deferred inlining the last function comes first.
- Constants used by one function should be function statics. This also changes how loads are scheduled.
- A file-level constant between the floats of two functions in `.sdata2` means that the unit was built without deferred code generation (`-pragma "defer_codegen off"`, `RPBowPlayer`).
- Vtables come out in reverse order of the class definitions. A class nested after the state members puts its vtable before the state vtable.
- Implicit and explicit inline destructors are emitted in opposite orders.
- The unit with the first virtual function that is not inline in the class gets the vtable.

### Inlining

- A constructor inlined into another one stops expanding calls when the result passes the inline limit (512). Accessors on a list node add cost even when the code does not change. This fixed three Tennis pool units without a pragma.
- One extra local in a callee can stop it from being inlined.
- Boxing is built without `-inline deferred` (`cflags_rp_box`): only functions defined earlier in the file are inlined. A few units need it, with constructor-first order: `RPBoxBoxer`, and `RPBoxObjManager` improves with it. Decide per unit with `extra_cflags`.

### Method

- `diff` hides data values, so a reversed table still looks like a match. Check tables by value.
- `unit` does not compare the instructions of stripped functions. Use `diff` to count matches.
- `--matching` skips units that are not linked. After a header change, also run `unit` on those that have source.
- After marking a unit as matching, run `configure.py` before `--matching`, or the unit is not counted.
- Stop after about 30 variants. About 6,400 generated forms of `RPBoxCurve::Calc` found nothing. Searching the declaration order and the assignment order separately did (see the 2026-12-23 section).

## Habits found on 2026-12-23 (Boxing, Baseball, Golf and shared code round)

### Try these three first

1. **The last function of a file.** With `-inline deferred`, the last function can compile differently. A function with floats after it changes the result, an empty one does not. The original often had a function there that the linker removed. `RPUtlDirMath::Hermite` was right all along and matched this way after about 80 failed variants.
2. **Declare first, assign later.** Put all locals of a float formula in one list, then assign them. Declaration order and parameter order pick the registers. Assignment order picks the order of the instructions. Search the two separately. This solved `RPBoxCurve::Calc`.
3. **`const` on a pointer or reference parameter.** With `const`, loads may move ahead of stores. Without it, they keep their order. `const` on a member function can also swap two instructions at its start.

Check a suspected assembly function before you write one: if the original folds constants (`1.0f - 0.0f`), it was C++.

### Getters and inline helpers

- An inline that reads members directly gets other registers than one that gets them as arguments. Read a member of a member, or a member used as a lerp ratio, through a getter.
- A getter that returns by value gives the local a high saved register. A direct member or a reference getter does not.
- Pass the object to an inline test, not its members, to fix swapped saved registers.
- The parameter order of an inline decides the load order. Arguments load from right to left. Locals passed to it load in order. A setter `(p, x, y)` loads `y` before `x`.
- `a ? b : c` in an inlined getter evaluates the call's arguments before its receiver. `if`/`return` does not.
- A sign helper that returns the `?:` differs from the `?:` in place. One inline that maps and clamps differs from `Clamp(Map())`.
- `Lerp(const f32& from, const f32& to, f32 t)` fixes registers and prevents `fmsubs`.
- `if ((inMax -= inMin) == 0.0f)` in an inline keeps a constant subtraction from being folded.
- Repeated getter calls in `a == 4 || a == 3` prevent the range test.
- Plain member assignments can keep a helper out of line where setters get it inlined.
- `table[1]` loaded before `table[0]`: pass both through an inline wrapper.

### Order and registers

- Saved registers often follow the declaration order, highest first. `x`, `y`, `z` declared in reverse swap their float registers.
- `x *= a; x += b;` differs from one expression. `x *= c;` as its own statement flips the operand order.
- `x * -length` at the use differs from a negated local. `value = -value; value = -f(value);` reuses one register.
- `x / 2.0f` and `x * 0.5f` give different operand orders in `fmuls`.
- Compute a dot product just before its use. Evaluate a local before a random call to fix load order.
- Compute a varargs value into a local before `GetInstance()->FormatFixed(...)`.
- One long chained assignment gives extra `frsp` copies.
- Bind `const MTX34&` first to group the loads of a matrix column. References to fields of a nested struct keep their addresses in registers.
- `const GXColor c = X;` keeps a by-value colour in one register.

### Booleans, branches and loops

- `bool r = false; if (a || b) r = true; return r;` gives `li 0`, then `li 1`. `return a || b;` gives the reverse.
- `bool ^ 1` gives `extrwi` and `xori`. `!bool` gives `cntlzw`. `bool` instead of `BOOL` for a stored compare changes the saved register.
- `(a < 0) & (b > 0)` gives `mfcr` and `and.`. `static_cast<u16>(bitfield) != 0` keeps `neg`, `or`, `srwi`.
- `if (x)` on a float gives `fcmpu x, 0`. `0.0f == x` swaps the operands.
- `cond ? enumA : enumB` keeps a branch. With ints it has none. `cond ? 0 : 1` as a table index differs from `!=`.
- Identical branches are merged. A store that is overwritten in each keeps them apart.
- An empty final `case` moves the pivot of a `switch`. Empty `case 0: case 1:` before `case 2` adds a `bge`.
- A `u32` loop counter with an `int` index local fixes unrolled `%` loops.

### Copies and stack slots

- `RPUtlVec3 a; a = b;` copies floats, `RPUtlVec3 a = b;` copies words. `v = w; v.y = k;` differs from the constructor with three arguments.
- Two `VEC3` locals and one 24-byte struct get different slots. The declaration order of `VEC2` locals sets their slots.
- An unused constant `VEC3` local leaves dead stores on the stack.
- A local array filled by a loop differs from an initializer list.

### Constants, data and classes

- A stripped member function still puts its constants at its own place. An always-inlined member defined last puts its constant first in `.sdata2`.
- A `(GXColor){...}` literal goes to `.sdata2` where its function is generated. `.sbss` follows the definition order of the statics.
- An unsized `static const u8 X[]` is read with `@ha` and `@l`.
- Loads of a function-local `static f32` move ahead of stores, file-level ones do not. A function-local `static f32` that is never written behaves like a constant but stays in `.sdata`.
- In `.rodata`, an object is aligned to 8 bytes only if its size is a multiple of 8. A table that lands 4 bytes late may be two objects.
- Members stored before the vtable pointer belong to a base class. The order of class definitions can set the vtable order.

## Habits found later on 2026-12-23 (engine, libraries and second look at the sports)

Short notes from the agents. Each was seen to work at least once; test before you trust one.

- **Look at structure first.** A second agent that tried inline helpers, class members and nested classes solved functions that many register variants had not.
- **Destructors.** A destructor of 0x40 bytes calls no base destructor, so every base destructor is empty and visible in the header. Do not write it out in a .cpp: units that derive from the class lose their match.
- `VEC3Scale(&v, &v, s)` instead of `v *= s`.
- Calls nested as arguments, without a pointer local.
- `x * 1.0f + y` survives only when the scale is an inline parameter.
- `a[i++].x` split into two statements.
- An unused blend still adds its constant to `.sdata2`.
- Literals bound to `const u8&` go to `.sdata`.
- Any small function after the last one can be enough (Wind).
- An inline helper reading `m.m[row][col]` fixes sum order where `_00` fields do not.
- In a const member, pass members straight to the inline, not through locals.
- Test a singleton's object directly, then fetch it again as an argument of an inline helper holding the rest.
- Put a whole block in an inline member taking the object.
- Put a repeated "if longer, update" block in one inline with output pointers.
- Inline parameter order sets the pointer registers.
- By-value inline getter on a member read fixes saved registers.
- A tunable as a function-local `static f32` loads before the stores but stays in `.sdata`, after the file-scope statics.
- `T* const p = ...` in place can fix registers.
- `VEC3 v; v = expr;` differs from `VEC3 v = expr;`.
- A non-inline function at the end puts its constant first in `.sdata2`, inline does not.
- Separate "old" and "new" variables for a register value (VIConfigure).
- `u32 reg = HW; reg &= ~x; HW = reg;` differs from `HW &= ~x`. u16 local for a hardware read saves a mask.
- One result variable instead of early returns avoids the compare-to-boolean idiom.
- An inline returning the switch value keeps branches.
- Extra named locals keep a bl (auto-inline limit).
- Fill loop from 1 with `src[i - 1]` unrolls differently.
- Uninitialised statics come out in reverse order, `= 0` ones in order.
- A folded `| 0` leaves a nop.
- Return u32 and cast to u16 inside if callers do not re-mask.
- An empty case before default moves the switch pivot.
- A macro orders product factors differently than an inline.
- `f32 x = 0.0f` before an if/else that sets it. `default: continue;` in a switch that picks a pointer.
- Flat `a + b + c + K` versus `(c + K)`.
- Reading a field through another pointer type forces a reload.
- One `Particle*` reused for first element and loop.
- `f32 t = i * rate; f(t)` stops repeated evaluation in an inlined callee.
- Getter with `const T* p = &arr[i]; return p->x;` makes later stores recompute the base.
- Const reference to a returned object removes the zero check before a loop.
- A destructor declared after another virtual puts its thunk first.
- Array of structs copies in a loop, separate members unroll.
- `(flags & BIT) != 0`, `? true : false` and plain differ.
- `X* p = &arr[i]` or an enum limit gives full unrolling.
- Saved FPRs follow the declaration order of constant locals.
- Small getters defined after their callers are not inlined. u32 return instead of u8 removes the caller's `clrlwi`.
- A TEV block with its GXColor in an inline helper fixes stack slots.
- `u32 offset` changes add order in index math. `li r3, 1` kept to the end means the function returns a value.
- `VEC3 v(a, b, c)` evaluates the last argument first.
- Assert strings of different headers come out in reverse include order.
- Weak inlines come out in reverse order of use per calling function.
- Small shared inline called from both branches fixes FP registers.
- An if assignment before a call keeps the branch before the argument loads, a ternary does not.
- Inlined calls expand breadth first; moving a loop into or out of an inline rotates saved registers.
- A non-inline member of a primary class template defined outside the class stays out of line and lands after the callers.
- Overloads of one virtual name are emitted together.
- Reversed temporary stack slots mean the code sits in a shared inline.
- A guard byte plus `addic.`/beq on an address is a function-local static with a constructor.
- Reusing a float parameter as scratch keeps its saved register.
- `x >= 0 ? 1 : 0` becomes `mfcr`, enum values keep the branches.
- Vtables in `.data` are in reverse class declaration order, nesting moves them. `virtual ~X();` plus `inline X::~X() {}` outside makes vtable and destructor weak.
- Constructors of VEC3 members count toward the auto-inline limit, _VEC3 avoids that.
- Matrices declared first mean one function, not a helper.
- An unused local converting int to float leaves its stores.
- An empty case placed first leaves a dead b. `if (x)` on a float versus `x != 0.0f`.
- Cast parameter assigned to a local inside the case, not at the top. `if (x) return 2; return 1;` gives addi, ?: adds `clrlwi`. int counter avoids the `clrlwi` of UINT16 in unrolled loops. `y = ++x->id` uses one add for both stores.
- `a = b = 0` stores b first.
- A loop in an inlined helper can get other registers than the same loop written out.
- An inlined helper evaluates its argument once; if the asm reloads it, the code was written out.
- Reading a table through a local pointer changes the index order.
- Copying a field to a local before compare and store changes registers.
- A variable known to be constant reuses its register, a literal adds an li.
- Overwritten stores are removed after scheduling, within a limited reach, so a few odd zero stores can be the rest of a longer series; writing the whole series restores the order of the constant loads.
- A pointer local to the enclosing struct, used twice, gives a real addi for a member address, while a pointer to the member itself is propagated away.
- `T* const p = Inline(x);` in a loop gives p its own, later register.
- Named `zero` and `one` float locals set constant registers and load order.
- `if/else` instead of `?:` changes s64 registers.
- A struct copy `a = *p` keeps the struct on the stack, a pointer array goes to registers.
- A stripped non-static function that uses a static first moves it to the front of .bss.
- In asm blocks the declaration order sets float registers, so use one variable per register.
- An `extern const` defined at the end of the file is loaded by name.
- Vec2 locals fix the operand order of fmuls.
- Casting a local array to `u32` for a call lets its address be hoisted out of the loop.
- `int count` against `u32` stops `count * 4` being shared with pointer arithmetic.
- `x == FALSE` or `?:` can give different code from `!x`.
- `read ? 5 : 5` leaves a dead compare.
- A static with `= 0` can come first in .bss.
- `-pragma "pool_strings off"` with `-sdata2 0` gives unpooled strings in .rodata.
- `#pragma section RW ".sdata" ".sbss" data_mode = far_abs` puts a variable in .sbss with full addressing.
- With `-inline deferred`, C functions are emitted in reverse order and asm functions in source order.
- `while ((p = f()) == NULL)` puts the test at the bottom, `while (TRUE)` with a break keeps it at the top.
- `p[0] + (UINT16)(p[1] << 8)` gives clrlslwi, `STREAM_TO_UINT16` gives slwi.
- `8 + a + b` and `a + b + 8` use different temporaries.
- `p[i]` in a loop increments i before the pointer, `*p; p++` does the reverse.
- `p != (T*)NULL` gives cmplw with a zero register, plain `p != NULL` gives cmpwi.
- A template virtual defined in the class is emitted after its first user; defined outside without `inline`, it moves to the vtable group near the end.
- An inline member that uses a template member can change the order of that template's functions, even with no caller.
- The grouping of a sum with constants decides load and add order.
- A `const int` local set from `sizeof` can leave a stray constant object, so use `sizeof` directly.
- Reading `GetInstance()` again inside a member inline, for one element pointer, keeps that address apart from `this` and the array.
- One result variable set in `if`, `else` and a nested `if` stops its 0 from merging with an earlier constant 0.
- By-value getters for int members raise the saved registers of those locals, so use them only on some locals.
- A reference to the needed member instead of the object pointer changes the saved register order.
- Nesting one more inline can move `this` to r31.
- `x = Approach(x, target, t)` by value gives other float registers than `LerpTo(x&, ...)`.
- To find what sets the saved registers, delete blocks one at a time and watch the order change.
- `const` on getters and parameters fixed three functions in three files at once (RPTnsPole, RPTnsSwing, RPUtlModelRigid): try it first.
- Set a value in its own `SetSpeed` inline, not as a parameter of `Set`, to fix the load order of 0.0f and the value.
- A non-const matrix reference parameter makes copies go one component at a time.
- A count from a member inline, then reading the index member again, fixes the order before a loop.
- A default colour argument that calls an inline getter shares one stack slot.
- An inline that takes the params struct and stores into it fixes float registers.
- Compute a derived maximum in an inline without arguments first, then read the static into a local.
- `f32 step = 1.0f; mTimer += step;` fixes the register pair of `+= 1.0f`.
- `const u16` locals used several times keep evaluation before the stores.
- Class order in a header and include order set the vtable order in `.data`.
- Passing `(GXColor){...}` directly puts its constant at the function's place in `.sdata2`.
- Weak assert strings follow the header order of their inlines, even when the assert folds away.
- Try the constness of the method first; the `C` in our symbol names is a guess.
- `static_cast<Vector3f&>(member)` instead of an inline cast helper removes the guard before a loop.
- Moving a whole switch case into an inline helper fixes float registers.
- `__fabsf` and `nw4r::math::FAbs` allocate registers differently.
- A function that is always inlined but not declared inline still places its constants.
- `L""` in an `inline` function gives a separate copy per use.
- Assert strings follow the setter order in the class, and setters defined outside the class come first.
- Reading a member directly instead of through a local can free a saved register.
- `% 8` inside an inlined helper, in a u8 local, schedules differently from `% 8` at the call.
- In `a >> s | b << (8 - s)` the operand order changes the schedule.
- The width of a parameter (u8 or u32) changes the order in which constant arguments load at the call.
- Reusing a parameter as a counter and then as a pointer can give the original registers.
- `T* const p = X::GetInstance();` at the top of a function fixed three rotated saved registers.
- Reading a member directly instead of through its const getter can fix a swap, and the reverse too, so try one member at a time.
- `Helper(..., p->GetTeam(), winner)` with `team == winner` inside loads `winner` before the call.
- A getter on an earlier local can fix the register of a later one.
- `x = a; x = x / b;` on one local gives other registers and load order than `x = a / b`.
- `EGG::Vector3f` instead of `nw4r::math::VEC3` for a local makes the compiler keep the addresses of y and z in registers.
- A random sign in its own local flips the operands of fmuls.
- A loop moved into a helper that takes the array pointer changes the counter and pointer registers.
- A small getter returning `u8` changes the register of the result.
- An output that is never read can come from a helper that writes straight through its pointers.
- Sharing one index and one key pointer between branches fixed a whole function.
- A named local for a repeated member load moves the load earlier.
- A const flip that makes the score worse can still be right: `Plane3f::project` went from 22 to 26 with the flip alone and to 0 with one more local, so retry a few body forms under each plausible flip.
