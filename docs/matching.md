# Matching functions

This guide covers the loop for matching one function at a time, the helper script, and the MWCC habits that came up while matching Bowling code.

## The loop

1. Pick a target: `python tools/match.py todo --unit RPBowScene --max 0xC0`. Add `--by-percent` to see near-matches first.
2. Look for a template: `python tools/match.py twins --dir Pack/RPSports/RPBowScene`. It lists unmatched functions whose instruction sequence equals a matched one. A matched twin often only needs new offsets or callees.
3. Read the original: `python tools/match.py asm <unit> <function>`. It prints one basic block per line. Use `python tools/match.py consts <unit> <label>...` for float constants. For a larger function, get a first draft with `python tools/match.py m2c <unit> <function>`. m2c fills in float constants and demangled callee names, but it does not know field names or which calls are members.
4. Write the source and check it: `python tools/match.py diff <unit> <function>...`. It rebuilds the unit and stops with the compiler error if the build fails.
5. When only scheduling or registers differ, write the candidate rewrites into a small Python file (see below) and run `python tools/match.py try <unit> <function> <file>`. It builds each variant, prints its diff count and keeps the best version in the source file.
6. After a batch, run `ninja`, then `build/tools/dtk.exe shasum -c config/RSPE01_01/build.sha1` and `ninja progress`. The hash must still say `OK`.

A variants file defines `OLD`, the exact text to replace (it must occur once in the unit), and `VARIANTS`, a dict from a name to the replacement text:

```python
OLD = "    if (pData->flag == 0) {\n"
VARIANTS = {
    "not": "    if (!pData->flag) {\n",
    "switch": "    switch (pData->flag) {\n    case 0:\n",
}
```

`match.py diff` ignores addresses and label names, so it can say `MATCH` when only a data reference differs. The report (`build/RSPE01_01/report.json`, written by `ninja`) is the final word.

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
- **Diagnostics, not fixes:** `#pragma optimization_level 3` makes `RPUtlMath::RandI` and `RandF` match except one `mullw` operand order, so their difference comes from the -O4 optimizer, not the code shape. `#pragma scheduling off` makes the tail of `SlerpMtx` match but breaks its prologue.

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
