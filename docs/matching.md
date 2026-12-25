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

It changes the body at random in ways that should keep its meaning, and goes on from the best forms: the order of declarations and statements, new or removed locals, types and `const`, references against pointers, operand order, `if`/`else` against `?:`, early returns, loop forms, getters against members, getters by value or by `const` reference, reset calls before an init, `a = b = 0`, counters in the `for` header, and the changes of `match.py flips`. The score is the number of differing lines, plus a strong penalty for lines that differ without register names. The source is never changed. The best form is printed as a diff at the end.

- Give the full symbol when a name has overloads.
- `--helper [Class::]Name` also changes an inline function that the target calls. Its other callers are checked too.
- `--also FUNCTION` scores another function of the unit together with the target, and `--also callers` takes all open functions that call a `--helper`. Use it when a shared inline is wrong for more than one function.
- `--save FILE` writes the best body, and `--start FILE` goes on from it. The start must be preprocessed text as `--save` writes it: macros and `#define` constants are not known there. Another `--seed` gives another search.
- The diff shows the preprocessed text: macros are expanded, and new locals have the type `__typeof__(...)`. Write the real type.
- "it breaks" means that a form is better here but another function of the unit stops matching. The change is printed, but such forms are not kept.
- `perm_inline(x)` in the result means that x is better as the return value of an inline function. Find out which one.
- `x = 0;` or a whole-struct copy right before other stores is a dead store: the compiler removes it only after it has ordered the instructions. The original may have a reset or a copy there. If not every member is stored again, the copy changes the meaning unless the result matches.
- A match is only a hint. Some changes assume that getters have no side effects, so check that the form means the same. Then write it as a person would, and check it with `match.py diff` and `match.py unit`. Do not commit a form that nobody would write.
- After a match the search goes on for up to 30 seconds and takes needless changes back.

It reaches about 80 to 220 variants per second with `-j 2` for functions up to about 1.5 KB, 15 to 40 for very large ones, and fewer when the PC is busy. For that it preprocesses the unit once, cuts what the function does not need (only as long as its code stays the same) and puts many variants into one file as renamed copies of the function (`tools/copies.py`). The first run for a function takes up to a minute longer for the cutting; the result is kept in `build/permute/`. It first checks that copies give the same code as the function alone, and it compiles every new best form alone before it reports it. "one variant per file, which is slower" means that copies are not possible, for example for an operator or a body inside its class. A change of a shared declaration also gets its own file. The search stops when less than 6 GB of memory is free. C units work too: there the search leaves out references and other C++ forms and keeps declarations at the start of their block.

For your own list of forms, use `python tools/try_many.py <unit> <function> <variants.py>`. It takes the file of `match.py try`, or whole functions when `OLD` is missing, and also puts many variants into one compile. Loops in the file can build hundreds of combinations. It never changes the source, groups variants with the same code, and compiles the best ones alone. Put more than about 1000 variants through the search queue.

To search many functions without watching, use `python tools/permute_batch.py --time 300`. It takes the open functions from `report.json` (or `--list FILE`), one after another, and writes `results.json`, the best bodies and the printed diffs to `build/permute/batch/`. You can stop it at any time: the next run goes on where it stopped. `--dry-run` shows the list, `--results` shows the scores.

## Trying other compilers and flags

`python tools/compiler_sweep.py <unit> [function] [--flags]`

It compiles the unit with every GameCube and Wii compiler under `build/compilers` and shows the lines that differ for each open function. "lost" counts the functions that match now and would stop matching. `--flags` also tries single flag changes with the unit's own compiler. A row marked `LEAD` matches an open function and loses nothing. Names of data symbols are not compared, so check a lead with `match.py unit`. The objects go to `build/sweep/`.

## Tracing the compiler

When only registers or the instruction order differ, stop guessing and look inside the compiler. Three tools do that: `tools/mwcc_trace.py` shows what the compiler did, `tools/mwcc_sim.py` answers what-ifs about registers, and `tools/mwcc_sched_sim.py` answers what-ifs about the instruction order.

`mwcc_trace.py` compiles the unit once, as a child process under the Windows debug API, and reads the compiler's memory at fixed places. It needs no install. It never changes the source or the build folder. One trace takes a few seconds. It works for GC/3.0a5.2 only, for C and C++ units.

```
python tools/mwcc_trace.py <unit> --list
python tools/mwcc_trace.py <unit> <function> [--class gpr|fpr] [--pcode] [--json FILE]
python tools/mwcc_trace.py <unit> <function> --sched [--run before|after] [--grep RE]
python tools/mwcc_trace.py <unit> <function> --frontend [--grep RE] [--full] [--log FILE]
python tools/mwcc_trace.py <unit> [function] --inline [--full] [--grep RE]
python tools/mwcc_sim.py FILE [--class fpr] [VREG=KEY ...]
python tools/mwcc_sim.py --check <unit>
```

`<function>` is the plain name, the qualified name (`RPBoxBoxer::BlendMgr::Calc`) or the mangled name. Overloads need `--nth N`. `--src FILE` compiles your own copy with the unit's flags.

### Registers (the default)

It prints each colouring pass: flags (CR), floats, then integers. One line per virtual register, in the order they were coloured.

- `vreg` is the number of the value. `->` is the register it got. `value` is the variable's name, or for a temporary the instruction that first sets it.
- `deg` is the number of registers it interferes with. The neighbours are listed at the end of the line. `r0-1 r3-12` are real registers it may not take.
- `lvl` is the simplify sweep that removed it. Inside one sweep the highest number is coloured first.
- "merged by a register copy" lists values that share a register with another because of an `mr`. They still count as neighbours.
- A class that spilled is coloured again. The last pass of a class is what reaches the object.

How to read it: find the values that got the wrong register. Look at which of them was coloured first. A value takes the lowest free volatile register (r0, r3 to r12; f0 to f13), else the lowest saved register already in use, else it opens a new one from r31 or f31 down. So two swapped registers nearly always mean that two values are coloured in the wrong order, and that means their numbers are in the wrong order.

Then test the idea before touching the source. Save the trace with `--json calc.json` and run `python tools/mwcc_sim.py calc.json 44=118.5`. This replays the colouring with r44 numbered between r118 and r119 and prints the registers that change. If the result is the original's registers, look for a source form that gives the value that number. Named locals and parameters get the lowest numbers, in declaration order. Temporaries get theirs in the order the instructions are made.

Facts the replay model rests on, checked on 844 passes of 8 units (`mwcc_sim.py --check <unit>` repeats the check):

- Simplify goes through the values in rising number, again and again. It removes a value whose degree is below the number of registers of the class (29 integer, 32 float). Removing a value lowers the degree of all its neighbours.
- When nothing can be removed, the value with the lowest cost / degree goes. Of equal ones the highest number goes.
- Colouring runs in the reverse order of removal.

### Instruction order (`--sched`)

The scheduler reorders the instructions inside each basic block. It runs twice: before colouring and after colouring. The run after colouring gives the order in the object. The run before colouring decides which values are alive at the same time, so it changes registers.

Per block it prints a table in the order the scheduler received the instructions. `out` is the place it gave each one. `waits for` lists the earlier instructions it depends on and why: `raw` (it reads what that one writes), `war` (it overwrites what that one still reads), `waw`, the same with `mem-` for a load and a store that may touch the same memory, `serial` and `branch`. Loads and stores show what they touch in braces.

Then it prints one line per pick with the ready list and the rule that decided. The rules, checked on 44,581 picks with none unexplained:

- The machine model takes two instructions per cycle. An instruction is ready when nothing it waits for is left and its inputs are computed.
- Of the ready ones the first in program order wins, unless a later one beats it. In this order: it is due now (`late` <= cycle) and the other is not; more instructions wait for it alone; its `hgt` is greater. Before colouring only, a lower opcode class also wins.
- `held:` lists instructions that wait for nothing and whose inputs are computed, but that the machine model did not let start in that cycle. The reason is one of these:
  - Its unit is taken. There is one load/store, one float, one system and one branch unit, and two integer units. Multiplies and divides go to the first integer unit only and keep it for their whole latency.
  - It is an integer instruction, exactly one integer unit is free, and it uses the result of the instruction in the other unit or of an integer instruction that left its unit when this cycle began. With both units free it may start. The result of a load does not hold it.
  - It is a store and the store before it is still in the second load/store stage.
  - Six instructions are in flight. They leave in the order they started, at most two per cycle, one cycle after they are done. So a multiply or divide also holds back what comes long after it.
- A cycle in which nothing starts prints no line.

How to read it: find the two instructions that are swapped. If one of them `waits for` something the other does not, the cause is that dependence. A `war` or `waw` on a register is a colouring question: the instruction cannot move above the last use of the register's old value. So "two `li` swapped" can be a register problem. In `getDevConfig` the trace shows that the two `li` are swapped because two earlier temporaries have r7 and r8 the other way round. If nothing holds either back, the incoming order decided, and that comes from the source order.

Blocks with one or two instructions are not scheduled and are not shown. Use `--grep` to keep the blocks you need: big functions print a lot.

### Order what-ifs (`mwcc_sched_sim.py`)

This runs the compiler's own scheduler again on one block, with a change of your choice. Save the trace first. Blocks and instructions have the numbers of the trace.

```
python tools/mwcc_trace.py <unit> <function> --sched --json f.json
python tools/mwcc_sched_sim.py f.json 95 --swap 3,4
python tools/mwcc_sched_sim.py f.json 95 --insert "17=mr,17,>18"
python tools/mwcc_sched_sim.py f.json 95 --want "26<27<18"
python tools/mwcc_sched_sim.py f.json 95 --want "26<27<18" --all --object <mangled name>
python tools/mwcc_sched_sim.py --check <unit>
```

- What-ifs: `--order`, `--swap`, `--move`, `--drop-dep I,J`, `--latency I=N`, `--replace I=OPCODE`, `--insert AFTER=OPCODE[,I][,>J]`. The inserted instruction reads the result of `#I`, and `#J` reads its result. Without `>J` it is dead. The number after the last instruction is its own.
- `--want "5<3"` asks for the smallest change that emits #5 before #3. It tries another incoming order, then one instruction replaced, then one copy (`mr` or `fmr`) added at every place, then one other instruction added. It stops at the first kind that works. `--all` tries all kinds.
- "another incoming order: 0" is final when no `--time` note follows. Then moving statements cannot help as long as the instructions stay the same.
- A dead `mr` is a real possibility, not only a probe. It takes a slot in the run before colouring and is gone from the object. `getDevConfig` had one.
- What leaves a dead instruction there: the back end removes dead code once before its own optimizer and once more after the first scheduling run. So only something that dies inside the back end's optimizer takes a slot. Known sources, seen by dumping the instructions between the passes:
  - A local array that the back end turns into registers. Each store to it becomes an `mr`, and the ones nobody reads stay. It takes a `const` initialised array, or an array written through a pointer that moves (`*p++ = f();`, also in an inline). With `p[0]`, `p[1]`, a struct or a single variable the front end removes the store first.
  - A counted loop of one pass around a call (`for (i = 0; i < 1; i++)`, or counting down). The loop goes away and the `li` of the counter stays, in the block before the loop.
  - The same memory read twice, when the back end merges the loads (`RPBoxPosition::CalcMove`).
  - No trace: an ignored call result (its `mr` goes in the first removal), an unused local of any type, an inline's ignored return value, an empty `if`, an unused inline parameter.
- The front end does not fold a local of an enum type that is set to a constant. The back end folds a plain use of it, but not a shift by it.
- `--object` lets the compiler finish the unit with the change and compares the function with the original. Use it: the order before colouring also changes the registers, and the second run moves instructions again. 0 lines mean that the change explains the whole difference.
- `--check` replays every block of a unit and compares it with the first run and with the tool's model of the scheduler. It gave no fault on 7,659 blocks (61,232 picks) of 6 units.
- It says what must change in the compiler's instructions. It does not say which source gives that. It changes one instruction at a time, and an inserted load or store touches no memory that another instruction uses.

### The optimizer (`--frontend`)

Use it when the difference comes from before any instruction exists: a value propagated or not, a common subexpression, loop counters merged, a loop unrolled.

The compiler still holds the code that logs its intermediate code after each optimizer phase. The tool switches it on for one function. It prints the first phase in full and then, for each phase that changed something, the phase's own notes and a diff. Phases that changed nothing are listed in one line.

- A flowgraph node is a basic block. The lines are `index: operation operands`. Operands are the indices of earlier lines. `@123` is a compiler temporary. `EASS` is an assignment and `EINDIRECT` a read through an address.
- Notes say what was done: `Found propagation at 93 from 91`, `Removing dead assignment 12`, `Replacing common sub at 40`, `Found induction variable the old way: i`.
- The phase names say where to look: `IRO_CopyAndConstantPropagation`, `IRO_ExpressionPropagation`, `IRO_DeadStore`, `IRO_CommonSubs`, `IRO_LoopUnroller`, `IRO_DoStrengthReduction`, `IRO_SplitLifetimes`.

A large function prints thousands of lines. Use `--grep` with a variable name to keep the blocks that mention it, or `--log FILE` to save the raw log and search it.

### Limits

- The trace explains a result. It does not find the source form.
- The replay keeps the traced neighbours. A source change that also changes what is alive at the same time needs a new trace.
- The traced compile runs without sjiswrap. Strings with non-ASCII text may differ. Registers and order do not depend on them.
- The addresses inside the compiler are for GC/3.0a5.2 only. The tool checks the code bytes at start and stops if they differ. They come from the Wii Play decompilation (`Nikman800/wiiplay`, CC0).
- `--frontend` counts functions in the order the optimizer handles them. Check the name it prints.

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

## Habits by symptom

Each habit fixed at least one function. Many were seen in only one or two, so treat them as things to try, not as rules. Two entries can contradict each other: each form was right somewhere. A name in brackets is a function or unit where the form worked. Most `fn_` names are Bowling functions.
Add a new habit to the section of its symptom, not at the end and not by date. Merge it with an entry that says the same.

Look up what the diff shows in this table, then read that section only.

### What you see -> what to try

| What you see | What to try | Section |
| --- | --- | --- |
| The instructions match, only r14 to r31 differ | A getter, the declaration order, `T* const`, the loop in an inline | [Swapped saved registers](#swapped-saved-registers) |
| Saved registers rotate inside a loop | Move the loop or its body into an inline helper | [Move the loop or block into an inline](#move-the-loop-or-block-into-an-inline) |
| Only r0 or r3 to r12 differ | Declaration order of pointers, the parameters of a helper | [Swapped volatile or argument registers](#swapped-volatile-or-argument-registers) |
| Only float registers differ | Declare first and assign later, name a value or stop naming it | [Swapped float registers](#swapped-float-registers) |
| A load sits above a store, or a store above a load | `const` on the method or parameter, a local for the load | [A load or store too early or too late](#a-load-or-store-too-early-or-too-late) |
| Stores are in another order | Chained assignments, setters, constructor bodies | [Stores in the wrong order](#stores-in-the-wrong-order) |
| An extra or missing `mr`, `fmr` or `frsp` | A local for the value, a loop copy, `if` before the test | [An extra or missing move, copy or reload](#an-extra-or-missing-move-copy-or-reload) |
| A member is loaded again, or not again | Cache it in a local or reference, `const` getters | [A member or pointer is loaded again](#a-member-or-pointer-is-loaded-again) |
| An extra `clrlwi`, `extsh` or `neg`/`or`/`srwi` | `bool`, `u8`, `BOOL` or `u32` as return or local type | [Masks and conversions](#masks-and-conversions) |
| Two instructions swapped before a call | Arguments are evaluated last to first; use locals or field-by-field fills | [Arguments of a call](#arguments-of-a-call) |
| Swapped operands of `add`, `subf`, `and.` or `fcmpu` | A pointer local, an index local, the order of the compare | [Operands of add, subf, and and compares](#operands-of-add-subf-and-and-compares) |
| Swapped operands of `fmuls`, `fadds` or `fmadds` | `x / 2.0f` against `x * 0.5f`, products in their own local | [Floats](#floats) |
| The function is too long or too short | Inlining, folded constants, index math, dead code | [The function is too long or too short](#the-function-is-too-long-or-too-short) |
| A call is inlined, or a call remains | The inline limit, `DECOMP_DONT_INLINE`, wrappers | [Inline functions and getters](#inline-functions-and-getters) |
| A loop is unrolled, or its test is in another place | `do`/`while (--i >= 0)`, `for (;;)`, a guard | [Loop form and counters](#loop-form-and-counters) |
| Pointers and counters step in another order | Counters in the `for` header, a pointer in the body | [Counters and walking pointers](#counters-and-walking-pointers) |
| Another branch shape, `cntlzw`, `mfcr`, a range test | `if` against `?:`, `\|` against `\|\|`, empty cases | [Switch, conditions and booleans](#switch-conditions-and-booleans) |
| `lwz`/`stw` where the original has `lfs`/`stfs`, or the reverse | Copy the whole struct or field by field, copy constructors | [Structs and copies](#structs-and-copies) |
| Only `r1` offsets differ, or stores to the stack that nobody reads | Move code into or out of an inline, declaration order, unused locals | [Stack slots](#stack-slots) |
| `match.py unit` reports ORDER, EXTRA or MISSING functions | Source order, destructor form, key function, template members | [Virtual tables, destructors and function order](#virtual-tables-destructors-and-function-order) |
| `match.py unit` reports `.rodata`, `.data` or `.sdata2` differences | A stripped function, `inline` strings, includes, statics | [Data and section order](#data-and-section-order) |
| All functions match but the hash fails, or a name is unknown | `symbols.txt`, weak strings, stale objects | [Linking a unit](#linking-a-unit) |
| Nothing helps | Structure first, then combined searches | [Where to start](#where-to-start) |

## Where to start

### Try these first

- **Look at other matching decompilations.** For library code (MSL, the SDK, NW4R, EGG) and for the RP engine, another public project may already match the function. `doldecomp/forecast` and `Nikman800/wiiplay` are CC0 and use our compiler, GC/3.0a5.2. Wii Play has our versions of NW4R, EGG and the RP engine. Forecast's libraries are later versions, so only some files fit. Find a file with `gh search code "<name>" --json repository,path` (about 10 searches a minute) and read it with `gh api repos/<owner>/<repo>/contents/<path> -H "Accept: application/vnd.github.raw"`. Check in their `configure.py` that the unit is `Matching`, port the form with our names, and name the project in a source comment. Never use leaked source or game files, and do not run their scripts. This gave `__strtold`, `ef_disc`, `ef_cylinder`, `Window::DrawFrame` and `ModelBoundingInfo::calc` in minutes each, after thousands of failed forms. Their notes on functions that do not match (`docs/NONMATCHING.md` in Wii Play) are leads too. The owner has not confirmed this rule yet: see "To review" in HANDOFF.md.
- **A getter that returns a named local.** `static inline T* GetX() { T* p = <expression>; return p; }` gives the value its saved register before values that are read in place, in source order. A getter that returns the expression does nothing. The original most likely had an assertion between the two lines. Two such getters matched `RPTnsPole::CollideBall` after 25,000 forms. It does not help when only volatile registers differ.
- **A static of the function, not of the class.** A global that only one function reads and writes can be a function-local static (`RPGrpModelRfl::DrawGX`).
- **A named `int` local for a row index.** `int set = i == mCurrent;` and then `mModels[set][i]` moved the element address below the loop's walkers. A reference, a pointer or the expression in place did not (`RPBowField::Draw`). Check the function order of the unit as well: `Update` was in the wrong place there.
- **`const`.** Run `match.py flips`. With `const` on a pointer or reference parameter, loads may move ahead of stores. Without it, they keep their order. `const` on a member function can also swap two instructions at its start. The `C` in our symbol names is a guess, so try the constness of the method itself first. `const` on getters and parameters fixed three functions in three files at once (`RPTnsPole`, `RPTnsSwing`, `RPUtlModelRigid`). See [const and references](#const-and-references).
- **A const flip that makes the score worse can still be right.** `Plane3f::project` went from 22 to 26 with the flip alone and to 0 with one more local. Retry a few body forms under each plausible flip.
- **Look at structure before registers.** A second agent that tried inline helpers, class members and nested classes solved functions that many register variants had not.
- **Is it the last function of the file?** With `-inline deferred`, the last function can compile differently. A function with floats after it changes the result, an empty one does not. Any small function after it can be enough (Wind). The original often had a function there that the linker removed. `RPUtlDirMath::Hermite` was right all along and matched this way after about 80 failed variants.
- **Declare first, assign later.** Put all locals of a float formula in one list, then assign them. Declaration order and parameter order pick the registers. Assignment order picks the order of the instructions. Search the two separately. This solved `RPBoxCurve::Calc`.
- **Check a suspected assembly function before you write one.** If the original folds constants (`1.0f - 0.0f`), it was C++.
- **Declared but undefined members.** Search the header before inventing a name. `RPBowPlayer::SetDrawGroup` and `SetVisible` were already declared for `RPBowPlayer::SetDrawGroup` and `RPBowPlayer::SetVisible`.
- **Check guessed signatures of the callees.** If a call loads a float and an integer argument in the wrong order, the parameter order of the callee is wrong. Floats and integers use separate registers, so a wrong order still links and other callers can still match. Look at every `extern "C"` function with a guessed signature first (`RPBowScene::OnUserDraw`).
- **Move whole statement groups before you change expressions.** A group on the wrong side of a call looks like many small differences.
- **Search a helper that you wrote by hand.** `permute --helper` on a new inline can solve what a search of the function alone does not (`RPBoxBoxer::VF_0x18`). If the result shows `perm_inline(x)`, write a real inline and try a local for its result.
- **Look for the same algorithm in code that matches.** Compare with the shared `RPUtility` and `egg` code, the other games and near copies in the same library before you try register forms. `TestPrism` in the shared code gave `RPBowKColTestTriangle` in minutes after 60 failed forms.
- **Several open functions in one unit often share one wrong helper.** Judge each change on all of them at once. One corrected helper matched five report handlers in `WPADHIDParser`.
- **Try two changes at a time.** Changes that do nothing or make the diff worse alone can match together: a type and a getter (`PlaceMiis`), two getters (`CollideBoxer`, `RPBowObjManagerLoadResource`). A search from a worse form can also find what the search from the best form does not.
- **Remove odd casts first.** A cast that only reaches the right element can mean that the wrong array is indexed. A plain index into the whole array matched `WPADiRetrieveChannel` after 13,000 search variants.
- **Go back to the plainest form after each new getter or helper.** `do` loops, `const` pointers and early declarations are often leftovers of register tries, and they can block the match (`SetTrainingMedal`).

### How to search

- **Search changes in combination.** In `RPUtlMapData::Relocate` the `int` parameter alone and the declaration orders alone were each worse than the base; together they matched. A script that applies every combination of declaration order and parameter type and prints the diff count finds these quickly.
- **Stop after about 30 variants by hand.** About 6,400 generated forms of `RPBoxCurve::Calc` found nothing. Searching the declaration order and the assignment order separately did.
- **Compare with r14 to r31 masked as well.** A register shift can hide the best shape in the raw line count.
- **To find what sets the saved registers,** delete blocks one at a time and watch the order change.
- **Diagnostics, not fixes.** `#pragma scheduling off` makes the tail of `SlerpMtx` match but breaks its prologue. `#pragma optimization_level 3` made `RPUtlMath::RandI` and `RandF` match except one `mullw` operand order, which showed that the difference came from the -O4 optimizer. Both match at -O4 since `calcRand` stores the seed and then returns it: `(std::rand() * RandU16()) % max`. They do not need level 3.
- **The colouring model.** Most of what follows comes from the notes of the Wii Play decompilation (`tools/LEVERS.md` in `Nikman800/wiiplay`), which traced the compiler, and it held in every case here. Read those notes when a function differs only in registers.
  - Each value has a virtual register number. Values are coloured from the highest number down. A callee-saved value takes the lowest register already in use that is free, else it opens a new one from r31 down. A volatile value takes the lowest free one, and r0 goes to the first value that can take it.
  - The function's own named locals and parameters have the lowest numbers, so they are coloured last. Strength-reduction walkers of loops come above them. Locals of inlined functions and compiler temporaries come above the walkers, so they are coloured first.
  - Work from a table: write the register of each value in the original and in ours, derive the order the original needs, and move only the value that is wrong.
  - To colour a value earlier: make it the result of a small accessor inline, or a named local inside an inline. To colour it later: make it a plain local of the function. A local declared at function scope and assigned inside a loop or block is coloured last of all (`RPBowLytCountNagitaoshi::Calc`).
  - A value that the original keeps below the loop walkers may be a common subexpression, not a local: remove the named pointer and bind `T& x = member[i];` inside each loop. Common subexpressions are coloured in program order (`RPSportsLytBwgGlfScorecard::Calc`).
  - Loop walkers step in the order their indexed expressions first appear in the body. A `T&` binding counts as the first appearance.
  - A local that is assigned once from a load is merged into the load, so moving its declaration does nothing. A second use, an enum type (`static_cast<E>(...)`), `T* const`, or an out-reference makes it a real value.
  - When a compare has the right instructions but swapped operands or a hoisted load, check the types first: `RPBoxArm::Calc` matched once the getters returned the enum instead of `int`.
  - A long-lived value with exactly one neighbour too many is put off and takes the top register. Moving one integer local from an inline into the calling function fixed it in `RPBowCtrlDrawDebug`; forms inside the inline did not.
  - A value whose neighbours are expression temporaries can be coloured early. In `RPBowCtrlDrawDebug` one float value in the first loop shifted ten registers: the fix was no local for it in the function, and named locals for the steps inside the inline it came from.
  - Where temporaries get their number, measured with `tools/mwcc_trace.py` on `RPBowObjManagerCreate` (`RPBowObjManager`), from coloured first to coloured last: locals of inlines, by inline level; then the temporaries made when expressions are lowered, in source order (the result of a `new` with a non-inline constructor, the result of an inline call that has no named local); then elements of local arrays and members of local structs; then loop temporaries (walkers and hoisted constants, last loop first); then a second web of a reused local; then the function's named locals.
  - So a scalar kept in a local array with constant indices, or in a member of a local struct, is not a stack slot: the optimizer makes it a temporary of its own, coloured after every expression temporary and before the hoisted loop constants. No local and no inline reaches that place. `RPBowObjManagerCreate` matched with the three databases in `RPSysMiddleDB* pDBs[MII_SOURCE_NUM]`, next to the `counts` and `locations` arrays. Try an array when several parallel values sit beside arrays with the same index.
  - The result of `new T(args)` with a non-inline constructor is always such an expression temporary: no local, inline, `T* const` or reference around it gives it another number. Values that must come after it have to be expression temporaries too, or later ones.
  - In an inlined copy of a function, temporaries of assigned parameters are numbered above the copy's locals, and the locals rise in declaration order. To put a parameter's value below a local, copy it into a local that is declared before that one (`RPGolKCol::VisitColumn`).
  - A value with 29 or 30 neighbours changes its place when one neighbour gets another number. Then the numbering of a value next to it is what you need to change.
  - A pointer that skips a free volatile register may be an argument of the next call. Check which argument register it sits in. An unused argument of a function like `sprintf` leaves no instruction (`RPBowCtrlDrawDebug`).
  - A store to a global ends a shared temporary, and the value is loaded again. A named local survives the store.
  - A shared subexpression needs the same const-ness of the pointer on both sides. `RPBoxCtrlCpu::Think` got a second `fneg` until its pointers were `const`, like the ones in the inline.
- **Arguments of a call and the scheduler.** An argument that comes from a value of its own is set up before arguments that are built in their register. The compiler folds `&local` into the call when the pointer is set in the same block, and keeps it as a value when it is set before a loop or branch that holds the call (`RPBowBallModel::Draw`).
- **The compiler schedules twice from optimization level 2 on,** before and after register colouring. In the first run an instruction that depends on nothing (`li`) goes ahead of a store. Where the original has plain source order instead, no C form reaches it (`DBInitInterrupts`, which matches only at level 0 or 1).
- **Merged loop counters.** Of two counters with the same step the back end removes the one with the larger start and reads it as the other plus the difference. The optimizer log (`mwcc_trace.py --frontend`) never shows this. The public compiler decompilation `doldecomp/mweppc` calls the pass `combineinductionvariables`. Its file is for GC 2.x, so the conditions below were read from the 3.0a5.2 compiler and tested. Both counters stay when:
  - **the loop is a do-while and its body has a branch** (an `if`, or a null check after `new`). The same body in a `for` or `while` loop merges, and so does a do-while without a branch. Look for this first: it costs no instruction.
  - the larger counter is the variable of the loop test, is read after the loop, or is read after its own increment inside the loop.
  - the start of one is not a known constant, or the larger one is set in two places before the loop.
  - the steps differ, or a counter is incremented in two places or in a conditional block.
- **How saved registers are coloured,** as seen in round 5: a named local of an inline function first, then the function's temporaries, then its own locals after the hoisted loop constants, in declaration order. Each takes the lowest free register that is already open. Registers open from r31 down. A `u32` local that takes a `u32` inline result goes to the very front, an `int` one does not.
- **How volatile registers are coloured:** values made during code generation come before named locals, and named locals go from the last declared to the first. A local that is set once and used once in one block, with no store between, counts as a made value. A second use or a store in between makes it a real local.
- **Index types and walking pointers.** For `p[i * 2]` with an `s32` counter the compiler makes a walking pointer. With an `int` counter it does not: the conversion from `int` to the index type stops the folding. A `(u32)` cast on an index gives base plus scaled index. The compiler makes counters for `i * 2` and `i * 2 + 1` by itself, so separate even and odd counters in the original need no variables in the source (`RPTnsMiiManager::CreateVs`).
- **A local set to a constant address inside a loop** (`int* p = array;`). The optimizer (`IRO_PullOutInvariantAssignments`) moves it before the loop, ahead of the walking pointers. So the walker becomes `mr walker, p`. It skips a loop whose last block does not hold the exit test (tested), or with two jumps back to its start (a `continue` in a `while (TRUE)` loop). Then the back end moves the assignment out after the walkers, and the copy goes the other way (`mr p, walker`). In that case later uses of the same address as a call argument also become `mr` from `p`, unless two paths join in between (an inner loop or an `if` that sets a flag).
- **`mr base, walker` before a loop that reads both `a[i * 2]` and `a[i * 2 + 1]`.** Bind the entries to references (or pointers) at the top of the loop body, before any branch: `int& rFirst = a[i * 2]; int& rSecond = a[i * 2 + 1];`. The back end folds the odd address into `stwx`/`lwzx` with one shared base, set after the walking pointer. The array passed as an argument stays an `addi`. Writing `a[i * 2 + 1]` out in each branch gives one base per branch instead. The order of the references sets the order of the walking pointers and counters (`RPTnsMiiManager::CreateVs`).
- **The search needs memory.** `match.py permute` stops when less than 6 GB is free. With many agents it stops within a minute, so run searches alone.
- A line that does nothing is a good test, not good source. If `x[i] ? 1 : 0;` or a self-assignment fixes the registers, the original mentions that value there in some natural way.

## Swapped saved registers

Two long-lived values (r14 to r31) have each other's register, or a group of them is rotated. Try in this order: a getter, the declaration order, the loop in an inline, the types.

### How MWCC hands them out

- **Saved registers are assigned across the whole function.** Reordering declarations in an earlier inlined loop moves a later loop's registers, so a later loop can't always be fixed alone. Within one loop, a user variable declared later gets the higher register.
- **Declaration order sets the saved-register order of user variables, not of compiler temporaries.** Declaring one long-lived local before or after another swaps them, but temporaries such as `i * 4` and `&array[i]` keep their own place.
- **One extra value kept across a call can push other variables to the top saved registers.** Fixing the order of a global load (`sInstance` after the call, as in the original) let the loop variables drop back to the bottom registers.
- **Non-overlapping loops in one function seem to share saved registers in pairs** (inferred from `RPBowField::Draw`). Changing loop 1 reorders loop 2's values among themselves.
- Saved registers often follow the declaration order, highest first. `x`, `y`, `z` declared in reverse swap their float registers.
- Local declaration order sets register numbers separately from assignment order.
- **The order a value is first created in the source decides its register.** In `RPBowSound`'s random step, computing the new seed into a local, then reading the count, then storing the seed gave the original registers. A load can't move past the global store, so the read has to sit before the store in the source. An LCG seed like `nw4r::snd::Util::CalcRandom`'s must be `u32`; as `int` the two shifts fold into one `srwi`.

### Declaration order

- **Declare one pointer without a value before another, and assign it later.** This swaps their saved registers; the one declared first gets the higher one. In `RPBowObjManager::setPlayerHand` the original kept the holder in `r30` and a Mii pointer in `r31`: declaring `RPSysKokeshi* pReal; RPSysKokeshi* pReflection;` first and assigning them after the holder fixed it. It also works for a pointer declared before an index, and for a declaration hoisted to the top of the function. Assigning a pointer after the object it comes from swapped r30 and r31.
- **Where a local is declared can pick its saved register.** In `RPBowObjManager::updateVisibility`, a pointer assigned after two loops took the second loop's counter register (`r30`). The original reuses the loop pointer's register (`r31`). Declaring the pointer at the top and assigning it later fixed it. Also try dropping a cast-only local such as `pList` and casting at each use: that swapped the argument registers into the right order.
- Declaring a pointer first and setting it with `if`/`else` changes the saved registers too.
- **Counters.** Declare an index before the loop flag. `int i;` at the top of the block, before the other locals, swaps the counter with a pointer local. One counter declared at the top and shared by all loops can fix callee-saved registers.
- One shared `u16 i` declared at the top fixed the registers in one `LoadResource`.
- `T data;` declared before the node pointer swaps their registers when the result is unused.
- **Declare a loop-body local outside the loop.** `int start;` above the `for` changed register allocation a lot (`RPUtlAccComplementerFillSpikes`, 47 to 19 differing lines). `&a[n]; n++;` and `&a[n++]` also give different register orders (`AddKey`).
- **An inline copy of a lookup can need another declaration order** than the out-of-line function with the same body (`RPUtlMapData::Relocate` needed `u16 i;` first).
- `const char*` locals declared once outside a loop, then assigned inside it and again after it, fix string registers.
- Copying a changed variable into a new block-scoped local, instead of reusing it, fixed most saved registers in one function.
- **Test a field, then load it into a block-scoped local** (`if (p->a[i] >= 0) { int s = p->a[i]; ... }`). This gave a different register for `s` than loading first and testing the local. A block-scoped `int h = p->head;` in an `else` fixed the address order there too.
- Pointer locals declared at the top and assigned later get low volatile registers in declaration order. `bool x;` declared at the top and assigned later gives other saved registers than `BOOL x`, with the same instructions.
- Locals shared by two loops, declared once at the top, can fix saved registers. One of them can have another width than its neighbours (`__parse_dpd_data`).
- Declare float locals in reverse order of use, then assign them (`SetStance`).

### Pointer locals and `T* const`

- **Pointer locals change register order.** If the original loads a global's address into a high register before the loop counter, read the global through a local pointer (`BowlingPhysicsData* pData = &gBowlingPhysicsData;`). The same trick fixed a table lookup: two row pointers (`p0 = &table[i]`, `p1 = &table[i + 1]`) instead of indexing twice.
- **Pointer locals and saved registers.** An initialized pointer local (`RPUtlKclHeader* pKcl = pOwner->pKcl;`) placed the load early, as the original does. A pointer local to a global took a new saved register; using the global directly did not.
- **`T* const p` instead of `T* p`** changes saved registers where reordering declarations does not. It worked for a pointer set through inline getters (two registers swapped into place), for a value from an inline getter with a cast, and for `T* const p = X::GetInstance();` at the top of a function (three rotated registers).
- `T* const p = Inline(x);` in a loop gives `p` its own, later register.
- **A pointer kept in one register across several loops** is a named local (`Row* pRows = mRows;`), which adds the extra saved register (`RPSportsLytBwgGlfScorecard`).
- `T* p = static_cast<T*>(voidArg);` moves a parameter to a different saved register. Where the local is declared then decides r29 or r30.
- Copying a pointer such as `pHolder` to a local before an inlined setter fixed its registers.
- Bind a reference to an array slot before the other array accesses of the loop.
- **Index a member array at every use instead of through a reference.** `Row& r = mRows[row];` took a different saved register than `mRows[row].x` (`RPSportsRecordLyt::Calc`).
- `Month& r = arr[i]` inside each loop fixed most of `MergeMonths`.
- `T& r = arr[i];` inside a loop changes register allocation and compare operand order, compared with repeated `arr[i].x`.
- Repeating `arr[i]` on a local array in two calls loads it once and gives other registers than a named local.
- A reference to the needed member instead of the object pointer changes the saved register order.
- Read a pointer through its owner each time instead of keeping it in a local.
- **Locals found together and used together can be a two-element array.** A text box and its drop shadow matched as `RPSysLytTextBox* pRecordText[2];` (`RPSportsLytBwgGlfScorecard::Init`).
- Sharing one index and one key pointer between branches fixed a whole function.
- **A `pAnm` local that only lives in r3 can still shift other registers.** In `RPBowLytCountNagitaoshi::Calc`, using `pAnm->play()` instead of the hand-written calls moved almost every saved register. In `RPBowLytCount::Calc` it changed nothing.
- In an unrolled loop each pass gives its pointer local its own register, and the last pass gets the register of unnamed temporaries. If the last pass of the original has a middle register, the same variable is used again after the loop (`AXFXReverbHiExpCallback`).
- For a rotated register, list the register of each use next to ours for several forms. The pattern shows which uses share a variable.

### Getters

- **Add an inline getter where the code reads a member directly.** When only registers differ, try this first, then permute the declarations: reordering often does nothing until the getter is there. It works in declarations (`GetSequenceManager()->GetRuleX()`), as call arguments, for singletons and member pointers, and for chains (`pMain->GetLayoutManager()->GetLytPosSelect()`). `mgr->GetInfo()` fixed `RPSportsLytPlayerTag::SetShow` (24 lines to 0). Trivial getters as arguments fixed the last swaps in six Bowling sequence functions, and getters for a singleton or member pointer in four mail manager functions. In the lane code, `GetPinVecs(PIN(i))`, `GetVecRadius(pVecs, k)`, `GetObstacle(mgr, i)` with `IsActive(pObstacle)`, and `GetBallSize()` each closed a gap that reordering did not. A getter on the last read of a chain (`mpData->GetPlayer()`) can fix a single register.
- **The reverse also happens: drop the getter or the local.** `pManager->mpPlayers[i]` instead of the inline getter swapped two saved registers. Reading a member directly, not through its const getter or a local, can fix a swap or free a saved register. Calling a function directly, not through an inline getter, put a kept pointer above the string base register (`OnLoadResource`, 62 to 15 lines). Fetch a singleton with and without a getter, and try one member at a time. Either change can also move the registers of unrelated saved locals.
- **Fetching a pointer through a static inline helper can move it to a higher callee-saved register.** `pRound = GetRound(ctx, p, r);` with `static inline const T* GetRound(...) { return &ctx->mRounds[p][r]; }` put `pRound` above the two walker pointers, as in the original. Moving the declaration or indexing a row pointer did not (`RPBowLytScore::Calc`).
- **By-value getters raise registers.** A getter that returns by value gives the local a high saved register. A direct member or a reference getter does not. For `int` members, use them only on some of the locals.
- A getter on an earlier local can fix the register of a later one.
- Calling a getter in each condition, not through a local, changes the register choice.
- `getFrameCtrl()->getEndFrame()` and `getEndFrame()` give different register allocation.
- A small getter that returns `u8` changes the register of the result.
- A getter that returns a local can fix the registers of a loop.
- Pass the object to an inline test, not its members, to fix swapped saved registers.
- A redundant `static_cast` on an inline getter's result can free the first register.
- A getter that returns an enum instead of an int can change registers in the caller. A local that holds the result may need the enum type (`RPSportsLytTrainingResult::SetupTexts`).
- A typed getter that returns a local, plus a `static_cast` where it is used, fixes index registers. The same getter without the cast changes the instructions (`RPBowCameraCalcPlay`). A getter that returns `void*`, cast at each use, fixes index and table registers in inlined helpers.
- Reading a member directly instead of through its getter changes registers of unrelated saved locals, and the reverse.
- Read two values through typed getters of the object that owns them, both together. One getter alone often does nothing.
- An index local as `s32` or `u32` instead of `int`, plus one getter that takes this index, swaps the loop counter with the `index * size` offset. Use the getter for only one of the two accesses (`PlaceMiis`).
- A getter that returns from an `if` gives other saved registers than the same getter with `?:`. If the change breaks callers that pass a second getter as an argument, read that value into a local first (`RPSportsPlayer::GetData`).
- An `s32` index plus a constant into the enclosing array (`devices[10 + i]`) gives other registers than an index into the sub-array (`WPADiRetrieveChannel`).

### Move the loop or block into an inline

- **Move the loop, or only its body, into an inline.** The same loop gets other registers in a helper than written in place, so this is the strongest tool for saved registers that rotate in a loop. Try each kind of helper:
  - A `static inline` free function for part of the body fixed `RPBowSequenceEditor::Update`, `RPBowNPCManager::linkNpcLanes`, `RPBowLaneManager::updatePinModels` and both Bowling count `Calc`s. Declaration order alone did not.
  - A free function that takes the member arrays as parameters fixed `RPSportsLytPlayerChange::Calc`, where many reorderings all landed on the same 284 lines. A member inline did not work there.
  - A whole loop in an inline member fixed `resetOldData` after about 90 other variants, and a case where moving only the body did not help. It cut `RPSportsPlayerIntroLyt::Calc` from 270 to 194 lines.
  - One state's body of a large dispatcher in an inline member took `RPSysPlayerSelectScene::Calculate` from 40 lines to 0.
  - A search loop with a swapped pointer and counter: `FindIdx` in `RPSportsLytButtonList`.
  - An inline item method for the loop body, or a helper that takes the array pointer, changes the counter, index and pointer registers.
  - The parameter order of the helper swaps saved registers too.
  - Put the helper in the .cpp. In a header, its strings go to `.data`.
  - Inlined calls expand breadth first, so moving a loop into or out of an inline rotates the registers.
- A loop body moved to a `static inline` helper that takes `const f32&` fixed all registers in one function. It also made the caller small enough to be auto-inlined elsewhere.
- **A member inline can place a local where a static inline cannot.** Moving the open/close state machine into `inline void X::CalcState(const Ctx*)`, with `playerIdx` computed inside, gave `playerIdx` the original's register. Passing it in as a parameter did not.
- **A pointer set in both branches of an if/else** took a lower saved register than the loop's `j*4` temporary. A static inline helper that returns the pointer (`return pOut;` from both branches) fixed it. It also gave `addi rX, r1, off` in each branch for a pointer to a local matrix.
- Move a small `if`/`else` or `switch` that picks a value into a static inline.
- **Wrapping a static-inline loop call, and the code after it, in a member inline** can move a later value off the loop variable's register (`RPBowLytCountNagitaoshi::Calc`, 16 lines to 4). How much a helper call such as `play()` disturbs allocation depends on the inline structure around it.
- **Hoist an inlined lookup's loads into the caller.** If the lookup's header and count land in the wrong saved registers, read them in the caller into locals declared before the loop and assigned at the top of each pass, and pass them as parameters. Locals declared inside the loop did worse (`RPUtlMapData::Relocate`).
- **Inline depth changes the saved-register choice.** Moving code into or out of a small inline can fix a register-only diff. An extra layer can swap two registers back, and one more level can move `this` to r31.
- The nesting level of inlined constructors changes the saved registers around a neighbouring `new`.
- Where an inline `!x() && y == 1` test sits can change registers. Moving it from the callee's class to a manager method fixed `RPSportsWipeText3D::Calc`.
- Nested call arguments (`f(GetB(p), GetA(p))`) allocate differently from named locals.
- Nest calls as arguments, without a pointer local.
- Move a whole `case` body, both branches included, into an inline member next to its siblings, and use the plain setter inside. An inline for only the loop did not work (`RPBoxLifeRing::Calc`).
- The same math twice in one call: a helper that is called twice can match where shared locals do not (`internalDrawLite`).

### Types and value forms

- **`int` and `s32` (`long`) are different types.** Mixed comparisons create conversion temporaries, and a common subexpression is computed again instead of reused. A `s32 i` loop index made `&mButtons[4 + i]` match where about 40 `int` forms failed. `s32 chan` fixed a register swap. `s32` loop counters instead of `u8` or `int` fixed saved registers in two functions. Changing a local from `s32` to `int` can move it many registers (`RPSportsLytBwgGlfScorecard`). With `long`, `idx + 1` folds into the load offset.
- **An `int` parameter on a small inline predicate** (`static inline bool InGroup(const Object&, int g)`) can reorder the caller's loop registers and `li` setups. `int`/`s32` and `u32` differ.
- A `u16` local passed to an `s16` parameter takes a different saved register than `int`, with the same `extsh` at each use.
- Halved screen sizes: `int halfW = width >> 1;` with the cast at the use, `static_cast<s16>(-halfW)`. `s16` locals changed the register order.
- Holding a `u16` getter's result in a `u32` local before a float division fixed two swapped saved registers. A `u16` local or a direct call did not.
- `BOOL x = a && !b;` and `BOOL x = FALSE; if (a && !b) x = TRUE;` give the same instructions but different saved registers. Try both.
- `BOOL` instead of `bool`, or the reverse, for a stored comparison changes the saved register.
- **A ternary on a `bool` field colors registers differently from negation.** `int playerIdx = ctx->flag ? -1 : 0;` gave `playerIdx` the original's register; `-ctx->flag` did not. With the field typed `u8`, the ternary added a `neg`/`or`/`srwi` step that turns the byte into 0 or 1; typing it `bool` removed that (`RPBowLytScore::Calc`).
- `flag ? TRUE : FALSE` instead of `!= 0` can swap long-lived registers.
- `a = b = FALSE;` sets both the order and the registers of two flags.
- **`x = a; if (c) x = b;` and `x = c ? b : a;`** give the same branches but other registers for the value and the loop pointers around it. In an inline helper's loop, declaring the value local outside the loop swapped it with the counter.
- `if`/`else` instead of `?:` changes the registers of `s64` values.
- A leftover `u32 size = 0; if (size > 0) {...} else {...}` compiles away but changes register allocation.
- An inline setter that takes a computed bool evaluates the bool first and gives it the higher register. A named local swapped the two.
- In inline bool helpers, an early `return true;` then `return a || b;` fixes pointer and flag register pairs.
- A dead read of a local can mean that the local is reused later.
- Reusing a parameter as a counter and then as a pointer can give the original registers.
- A named local for one inline argument can fix the registers of a whole loop.
- An inline setter that takes `const f32&`, for a local whose address is taken, can improve the registers of a loop.
- Copy a member to a local in a wrap loop (`int num = size; while (i >= num) i -= num;`). It fixed the register order across a whole function (547 to 287 lines).
- **Change one loop's form.** Rewriting only one loop as `do`/`while` moves its pointer register (`RPBowLytScore::Calc`). `do { } while (--i >= 1)` and the equal `for` gave different registers for the other locals. Try loop forms one at a time.
- In inlined recursion, one more integer conversion (`u32` against `s32`, or `reinterpret_cast<u32>(p) + offset` against `p + offset`) changes registers on all levels.
- An enum local for an index moves the registers of the object it was read from. A flag may need `u32` instead of `int` (`CollideBoxer`). `u32` instead of `int` for a local of an inline can rotate three saved registers.
- Write a repeated expression out at each use instead of naming it. The compiler shares it as a temporary, and temporaries get other registers than named locals (`read_kpad_dpd`).

## Swapped volatile or argument registers

Registers r0 and r3 to r12 differ, and the instructions are right.

- Pointer locals declared at the top and assigned later get low volatile registers in declaration order.
- **Passing a value already loaded as a parameter,** instead of reading the member again inside the helper, fixed an r4/r5 swap.
- Reading one member through the pointer and the rest directly fixed an r5/r6 swap in KCol `Init`.
- Writing results straight to the output struct, with no locals, fixed `getSpinQuat`.
- In `a = (a + n) % n; b = (b + m) % m;`, swapping the two statements fixed the scratch registers.
- `x = x % N` and `x %= N` differ. So do `high = toss; high += k;` and `high = toss + k;`.
- Separate "old" and "new" variables for a hardware register value (`VIConfigure`).
- `u32 reg = HW; reg &= ~x; HW = reg;` differs from `HW &= ~x`. A `u16` local for a hardware read saves a mask.
- `8 + a + b` and `a + b + 8` use different temporaries.
- Copying a field to a local before a compare and a store changes registers.
- A variable known to be constant reuses its register. A literal adds an `li`.
- The parameter order of an inline sets the pointer registers.
- A non-const pointer parameter (`u8*`, not `const u8*`) fixed the register order in `ProcessTagRuby`.
- `end = p->pos` (struct assignment) and a `Point&` reference fixed register order. `start.x = c ? a : b; up.x = down.x = start.x;` gives the odd `frsp` copy.
- For a table lookup with several indices, put each index in its own enum local. The order of the declarations matters, and one local alone may not help (`RPBoxGlove::CalcMotion`).
- When an inline fills a struct and returns it by value, give each member its own typed local. Declare the locals in reverse member order before the struct, assign them in member order, then copy them in. This fixed three rotated registers (`RPBsbDrawManager::CalcState1`).
- Two levers can hide each other. In `getDevConfig` a pointer read declared before the initialised local arrays gave its address temporary the right number, but made the diff worse (18 to 72 lines). `const` on the arrays then fixed the rest. When a trace shows the wrong value moving to the right place, keep that form and vary the others on top of it.
- Assigning through `ut::Color&` instead of `u32&` swaps two offset registers. `const T& x = getter()` instead of a copy can fix registers too.

## Swapped float registers

### Declaration and assignment order

- **Float registers follow the declaration order of the locals.** Declaring `dz`, `dy`, `dx` first and assigning them later reversed their numbers. A local declared at the top can change its register even when it is assigned much later. In `calculateCameraPose`, start pitch, start yaw, end pitch, end yaw, then pitch before yaw went from 22 lines to 0. Declaring all locals at the top cut `CheckSphere` from 36 to 18 lines. Constant locals follow the same rule. The order also sets the load order.
- **Where a constant local is declared can pick its float register.** Declaring the three axis `VEC3` locals right before the first statement that uses them (after unrelated zero-vector copies) gave the original `f0`/`f9` split for 1.0 and 0.0. Declaring them earlier swapped registers with a nearby product.
- In an inline that returns a color, declaring the `f32` rate local before the color copy fixed `DrawTriangle`.
- A stored `1.0f - t` declared before `t` fixed registers. A small inline getter fixed the loop registers in another function.
- Named `zero` and `one` float locals set constant registers and load order.
- In asm blocks the declaration order sets float registers, so use one variable per register.

### Name a value, or stop naming it

- **Float temporaries change register numbers.** A named temp for a quotient (`f32 slope = a / b;`) put the result in a new register. Writing the divide inside the larger expression (`(z1 - z0) * (a / b)`) reused the source register, as the original did.
- `f32 x = a - b; rel.x = x;` for one component only can fix all float registers (75 lines to 0, together with a const `pFace`).
- Naming `f32 reach = a + b;` before the vector math fixes float registers.
- `const f32& rReach = reachSq[k];` declared before the distance math fixes the order of loop pointers.
- Computing speeds before the relative velocity can fix a whole block.
- Load the second factor into its own local after the call (`t = TanDeg(..); near = p->mNear; near * t`).
- Float locals for both `VEC3Scale` factors, declared before the calls, fixed the registers. Inline expressions did not.
- Name a `pow` result used as a divisor (`f32 distSq = std::pow(dist, 2.0);`). It fixed a saved float register and the constant order.
- Reusing one variable (`s = 1.0f / len; c = s * a; s *= b;`) fixed 64 lines in `RPBowRigidMakeRotation`.
- A new local instead of a reused variable sets several float registers.
- Reusing a float parameter as scratch keeps its saved register.
- `x *= b / y; y = b;` without a ratio local fixes a swap.
- **Read a field into a local before scaling it.** `f32 x = p->f; p->f = x * k;` puts `x` in `f1` and `k` in `f0`; `p->f *= k` gives the opposite.
- **A negated argument.** `VEC3Scale(&out, &n, -depth)` matched. `depth = -depth;` followed by passing `depth` put the result in a new register.
- `x * -length` at the use differs from a negated local. `value = -value; value = -f(value);` reuses one register.
- `f32 x = p->x; x = __fabsf(x);` fixed an f1/f2 swap that `f32 x = __fabsf(p->x);` did not.
- `f32 a = x - y; a -= k;` keeps both subtractions in the same register.
- `f32 s = 1.0f; s -= t;` instead of `1.0f - t` swaps two float registers.
- `f32 step = 1.0f; mTimer += step;` fixes the register pair of `+= 1.0f`.
- `f32 frame = GetFrameStep(); step = frame * step;` keeps the load of the constant first.
- `x = a; x = x / b;` on one local gives other registers and load order than `x = a / b`.
- **Non-const locals with equal values share a register.** In `RPBowCtrlDrawDebug`, `y0 = 200.0f` and `w = 200.0f` both used `f21`. Making the locals `const` folded the sums into new constants instead.
- `(b - a) * p->rate` written twice gives other registers than one local for the rate, with the same single load.
- A new local instead of a reused variable changes several float registers at once.
- A constant loads too early: two uses may share one variable that should be two. Also put a calculation where its result is used (`CalcFollow`).
- A float local and a hoisted constant have swapped registers: bind the local as `const f32&` (`ef_animcurve`).

### Helpers and types

- **Moving an int-to-float conversion into a `static inline` helper** (`FromFixed(int v) { return v / 64.0f; }`) changes float registers even when the instructions are identical.
- A small shared inline called from both branches fixes float registers.
- Moving a whole switch case into an inline helper fixes float registers.
- An inline that takes the params struct and stores into it fixes float registers.
- `x = Approach(x, target, t)` by value gives other float registers than `LerpTo(x&, ...)`.
- `Lerp(const f32& from, const f32& to, f32 t)` fixes registers and prevents `fmsubs`.
- A subtraction in an inline `GetDiff(a, b)` fixes float registers. Inlines that take `const VEC3&` fix paired-single registers.
- `std::sinf(x)` and `(f32)std::sin(x)` give the same instructions but different float registers.
- `__fabsf` and `nw4r::math::FAbs` allocate registers differently.
- `v *= 1.0f / dist` and `VEC3Scale(&v, &v, 1.0f / dist)` allocate registers differently. The second form was right more than once.
- **A local `f32 v[3]` array, not a `VEC3` indexed through an `f32*`,** fixed a swapped float register pair (`RPUtlMath::ClampComponent`).
- `f32 s = r * x; r = s;` on the parameter of an inline gives other registers and another load order than `r = r * x`.
- A subtraction in an inline `GetDiff(a, b)`, or inlines that take `const VEC3&`, can fix float and paired-single registers.
- The original can mix a `Lerp` inline with blends that are written out. In `RPBowCameraCalcPlay` the distance and height use the inline, the pitch and field of view do not.
- In a distance test, use an inline that writes through an out pointer (`Dot(&d[1], &rel, pEdge)`), then a separate `d[3] -= height` (`RPBowKColTestTriangle`).
- Float registers of two `VEC3Dot` calls swapped: put the first call in an inline that also does the projection.
- A helper takes a vector by `const&` and the caller then reads the members directly: they are loaded again. Pass the later use through a `const&` helper too (`collideVelocity`).
- An inline that reads its own input from `this` gives another load order than one that takes it as an argument (`RPBoxCtrlCpu::StateWatch`).
- Several `AddScaled` calls instead of one long sum for each component can fix the order of a whole block (`RPBoxCameraNormal::CalcFollow`).

## A load or store too early or too late

### Loads move above stores, or do not

First check `const`: see [const and references](#const-and-references).

- **Reads through a `const T*` parameter are assumed not to alias stores,** so MWCC hoists them and keeps loaded values. When the original reloads after each store (strict load/store pairs), make the parameter, or the method, non-const. `RPUtlCollisionChecker::TestPoint` went from 121 differing lines to a match; also `RPSportsStaticMem::GetPhysicalEvent`. The same goes for `int*` against `const int*`.
- A `const u8*` for a read pointer that walks lets its loads move across stores.
- `mCurrentId = 0; mpCurrent = mpCameras[mCurrentId];` keeps the store before the load. `mpCameras[0]` moves the load up.
- **Two loads before two stores need temps.** `f32 a = p->x; f32 b = p->y; g[0] = a; g[1] = b;` gives load, load, store, store. Direct assignments reload `p` between the stores, because the store may alias it.
- Alternating `lfs`/`stfs` when copying a `Vector2f` parameter: the parameter is a non-const reference and the fields are assigned one by one. With `const&` MWCC loads both before storing.
- A const getter, or an inline setter with two members, groups its loads. A non-const getter mixes `lfs` and `stfs`.
- **Function-local statics load early.** MWCC knows that stores through `this` do not alias a function-local static (a non-const `static const char*` table, or a `static f32`), so its loads move above member stores. File-scope ones do not behave this way. A function-local `static f32` that is never written behaves like a constant but stays in `.sdata`, after the file-scope statics.
- **Constants that a split puts in the wrong unit.** `RPSportsUtlModelRigid` reads `.sdata2` floats that the split assigned to `RPUtl_801C4B7C`, so both were one translation unit and the splits are now merged. Until every function was written, `extern const f32 lbl_...;` used directly in each expression (no local copy) matched. Extern loads are not hoisted like literals, so switch to literals as soon as the unit is complete.
- **Stores that are overwritten later are removed only after scheduling, within a limited reach.** So a whole-struct copy or a reset call before the single stores moves loads and stores. A few odd zero stores can be the rest of a longer series; writing the whole series restores the order of the constant loads.
- Overwritten stores remain when the whole matrix column is read first.
- Fields copied as one-word structs keep stores that are overwritten later.
- If a store sits late in the original, look at which helper owns it. Moving the store out of an inlined helper fixed two functions.
- By-value inline getters used as call arguments load before the whole statement, last argument first. Getters that return a reference load in place, first argument first. One class can have both kinds, so test each getter alone against the linked units.
- `const f32&` getters act like direct member access. By-value float getters copy, which changes load order and registers.
- A `const u8*` for a read pointer that walks lets its loads move across stores.
- One read through the scene's pointer and one through a local, each cast to another struct, fixed a load order.
- An unused getter call leaves a load that the next block reuses.
- An overwritten store is removed only after the instructions are ordered. So a whole-struct copy or a reset before single member stores changes the order and leaves no other trace.
- The same is true for a store that does nothing. It can be the only form that matches (`MergeMonths`, `Rope::Calc`, `RPBowScene::OnReset`). Do not commit such a form without the owner's yes, and mark it as a guess.

- **A global read twice can leave one load and still change the block.** One read before a loop and one after it are not merged by the optimizer. The back end turns the second load into a dead `fmr`, which takes a slot in the first scheduler run and is gone in the object. In `RPBoxPosition::CalcMove` a second `GetFrameStep()` after the loop put everything in the right order. `--sched --run before` shows such copies.

### Loads around branches and calls

- Reading a member into a local before an `if` moves the load above the first branch.
- A named local for a repeated member load moves the load earlier.
- An enum local set from a cast moves a member load earlier, or fixes registers around a table lookup.
- Read a member into a local before a `switch` if the original loads it once ahead of all the cases.
- **Declaring a pointer local early moves its load early.** `VEC3* pFace = &pKcl->pNormals[i];` next to `pVertex`, before the vectors it is used with, matched the original's load order.
- **A reference to a global taken at the top** (`const Vector3f& z = Vector3f::zero;`) moves the `lis`/`addi` of its address to the top of the function.
- **A reference local to a member taken before an inlined call that rewrites it** (`MTX34& rInv = mInvMtx; UpdateMtx(); f(rInv, v);`) sets up that argument (`addi r4`) before the result pointer (`addi r3`).
- **A member loaded only just before the call** means that the inline helper reads the member itself. Passed as an argument, it is loaded early. This also goes for a flag next to a by-value argument.
- An inline helper that loads a member argument too early: take that parameter by `const&` to delay the load.
- Passing `f32 zero = 0.0f;` to a `VEC2` constructor delays the constant load.
- `if (p0->kind == 1 || p1->kind == 1)` loads the second value late. If the original loads both first, use two locals.
- **An inline helper that picks a value and is used as a call argument** should be one local with `if`/`else` and a single return. Early returns or a ternary load the call's object too early.
- An `if` assignment before a call keeps the branch before the argument loads. A ternary does not.
- **Inside a loop, declaration order decides where a constant init is scheduled.** `int on = 0;` declared before the call's result local put `li on, 0` before the call (`RPSportsLytPlayerChange::Calc`).
- `li rX, 0` after a call instead of before it: put the call's result in a local first, then `valid = result && active;`.
- `x = expr; return x;` forwards the stored global across a later call. `return (x = expr);` does not.
- Move whole statement groups across a call before changing the expressions.
- Constants hoisted out of a loop: naming only the loop limit as a local before the loop fixed their load order.
- **Constant load order before a loop follows first use,** so reordering field writes fixes it. A step kept in a plain `f32` local loads before the loop's other constants. `const f32` or a literal does not.
- Loading a constant or factor into a local first fixes load order.
- A string passed through an inline helper inside a loop gets hoisted. Pass it directly to keep it in the loop.
- `const int&` in an inline keeps a reload from memory on each pass. A plain `int` gets hoisted.
- Casting a local array to `u32` for a call lets its address be hoisted out of the loop.
- A local array with an initializer inside a loop hoists its `.rodata` address differently from copying a named const global.
- Compute a derived maximum in an inline without arguments first, then read the static into a local.
- A count from a member inline, then reading the index member again, fixes the order before a loop.
- Compute a dot product just before its use. Evaluate a local before a random call to fix load order.
- Set a value in its own `SetSpeed` inline, not as a parameter of `Set`, to fix the load order of 0.0f and the value.
- **Loads in the prologue.** `const` can move loads above it. If the original has `stwu` first, make the method or pointer parameter non-const. `return !mpX->Foo(n);` loaded `mpX` before the `stw r0` only when the method was const.
- `const u16` locals that are used several times keep their evaluation before the stores.

### Stores in the wrong order

- **Chained assignments store from right to left.** `a = b = 0` stores `b` first, and `color.r = color.g = color.b = 0` stores b, g, r. Write `a = 1.0f; b = 1.0f;` for source order (`RPSysKokeshiHead::Reset`, `RPUtlAccComplementerInit`). `a = b = -1.0f` also put -1.0f before the 0.0f of the condition around it; two statements fixed the order.
- A small inline setter that stores y then x gives the "0x4 before 0x0" store order for a returned `Vector2f`.
- **Constructors.** The initializer list always follows member order. A member stored last, or in any other order, is assigned in the body (`x = NULL;`).
- A template base's constructor is not auto-inlined. `const u16` on its parameter fixed a store order.
- `play(); setFrame(x); stop();` keeps both frame stores. `reset(); setFrame(x); stop();` loses the first.
- `stop()` before `setFrame(x)` gives the `sth` before the `stfs`.
- In `if`/`else` blocks that set a member and a local, store the member first, with the local declared at the top of the function.

## An extra or missing move, copy or reload

### Register moves (`mr`, `fmr`, `frsp`)

- A byte that is read through a base address keeps that address numbered below the byte's temporaries. Reading it back through a later pointer (`reinterpret_cast<Head*>(pValue) - 1`) frees the address and changes the order of the whole block. This solved the three curves in `ef_animcurve` after thousands of other forms.
- `mr r0, r3` before each `clrlwi`: hold each getter result in a `u8`/`u16` local before passing it on.
- Copying a float parameter to a local can fix `mr` scheduling. A local for `frame - (int)frame` before the call fixed argument scheduling.
- **Assign a min/max result before the inner test.** `depth = dy; n.x = 0; if (depth <= dz) ...` put the `fmr` before the branch (`RPUtlBoxShape::TestPoint`).
- **A swap right after inline-helper results** (`da = Dot(); db = Dot(); t = db; db = da; da = t;`): MWCC merges the swap temp with the helper's return value and adds an `fmr`.
- **`frsp` on copied floats means a loop copy.** When the original stores a vector and then copies it with `frsp` on each forwarded value (the box reset in `RPSportsUtlModelRigid::Collide`, the transpose in `UpdateMtx`), write the copy as a `for (i < 3)` loop over `operator()(i)` or `m[i][j]`.
- One long chained assignment gives extra `frsp` copies.
- **Plain negation can still give `fneg` plus `frsp`.** `-x` on an `f32` passed to a `VEC3` constructor matched `fneg`/`frsp`. `-1.0 * x` and casts through `f64` did not.
- **`__fabs` on an `f32` difference stays double.** To get one `fabs` + `frsp` that is reused, assign `static inline f32 AbsF(f32 x) { return __fabs(x); }` to an `f32` local. Locals for loaded float operands can also shift float register numbers; reading fields in place may be needed.
- **Separate calls sharing a `bool` local can match where a loop does not.** Four `SetVisible(b)` statements gave the original's early register copies; a `for` loop gave one `mr` per call.
- `mr r3, rX; b end; li r3, 0` at the end means that the function returns directly, not through an inlined wrapper.
- `BOOL w = !cond; if (w) return; Set(id, w);` reuses the tested value as the stored zero.
- **Reload through a local when the original keeps the tested value.** `LaneContext* pLane = pRoot->pLaneA; if (pLane != NULL) { pLane->Call(); ... }` keeps the pointer in `r3` for the first call.
- An extra `ps_mr` in a vector `+=` can come from later code in the same block. A named local for the argument of the next `cos` call removed it.
- An `int` local converted to `u32` (the return of an inline, or a second local) adds a copy that later disappears. It can move the vtable load ahead of `mr r3, r4` (`RPBoxArm::TouchArm`).
- **The same value written twice inside one block mostly leaves no copy.** Measured on small functions with `--sched --run before` (key addresses of the form `p + idx * size`):
  - An `int` against a `u32` operand in the multiply: the optimizer keeps two multiplies, the back end merges them, no `mr` is left. An `mr` of the address stays only when both results are changed in place afterwards (`+ 12` and `+ 4`).
  - A `u16` operand: two multiplies and an extra mask. `idx * size + size` against `(idx + 1) * size`: one multiply, no copy.
  - A byte read through a pointer to const and through a plain pointer: two loads stay. With only another type (`u8*`, a key struct, `s8`, `bool`): one load, no copy.
  - What does leave an `mr`: an inline that returns a pointer into a local that is changed later (a walker), an `int` local assigned to a `u32` or `u8` local, a `const int&` bound to a byte, a value written through `*p++` into a small local array. The instructions of the same block read the source of the copy, only later blocks read the copy.

### A member or pointer is loaded again

- **Cache a member pointer in a local** (`RPSysLytAnmObj* p = mpAnmObj;`) to stop a reload before each inline setter. Put a call's result in a local before loading another singleton (`s32 id = getBootScene(); creator->change(id);`) to get the original load order (`RPSysBootScene`).
- **References and chains avoid reloading the pointer for each store:** `VEC3& rPos = p->mPos`, `VEC3& r = *mpTrail;` before member copies, or `b->x = b->y = value`.
- Calling through getters keeps a loaded pointer. Direct member access reloads it.
- **`end += p->GetSize()` through a `const int&` getter reloads the field.** `end += p->size` reused a register that already held it.
- A `const` inline getter can force a member reload where a direct read reuses the register (`CalcResultAge`).
- The reverse also happens: an inline flag test such as `IsClosed()` must be non-const, or the flags load again. An inline that takes `const PinStatus&` reuses the loaded count; non-const reloads it.
- MWCC reused a member load across blocks only when both reads were at the same inline level. A nested inline helper made it read again. Storing the inline result in a local before the `if`, with the rest of the condition written out, fixed it.
- If the original reuses one compare for a check and the assert after it, the check is inside the same class. A getter called from outside reloads the member.
- Read back the member just stored, not the local, to avoid a second load.
- If the original reloads a member before a setter, split the getter and setter into separate statements.
- Caching a member float in a local before several inline blends fixed `Fade::UserDraw`.
- Reading a field through another pointer type forces a reload.
- A getter with `const T* p = &arr[i]; return p->x;` makes later stores recompute the base.
- `mFlags = mFlags | a | b` on a `TBitFlag` reuses the value the preceding `if` loaded. `setBit()` and `set()` reload it.
- `mgr->A(mgr->B())` keeps the instance in a register. Two separate `GetInstance()` calls through a local reload it. Reading `GetInstance()` again inside a member inline, for one element pointer, keeps that address apart from `this` and the array.
- Test a singleton's object directly, then fetch it again as an argument of an inline helper that holds the rest.
- **A local entry pointer shared with an inline helper** (`Entry* pEntry = &a[i]; IsVisible(pEntry); pEntry->...`) computes the address once. Passing `&a[i]` to each use recomputes it.
- A named `pEnd` local stops the compiler from computing `p + num` again in a nested loop.
- **An inlined helper evaluates its argument once.** `f32 t = i * rate; f(t)` stops repeated evaluation in the callee. If the asm reloads the argument, the code was written out.
- **MWCC forwards stored member values, but not out of a loop.** In the `RPSportsUtlModelRigid` constructor the original copies a transposed matrix with loads from the source matrix it had just filled with constants. Named fields, `m[i][j]`, an inline helper and raw `f32*` casts all got the constants forwarded into the copy. A nested `for (i) for (j) pDst->m[i][j] = pSrc->m[j][i];` loop, which MWCC unrolls later, kept the loads.
- Loop bounds read again from memory: write the member expression in the loop condition, not a local.
- `const` on a local array changes how often a loop bound is reloaded.
- **Declare a table's last index inside the branch.** `if (idx >= n - 1) { int last = n - 1; return t[last]; }` keeps `n` (a `const` global) in a saved register across calls and recomputes `last` each time. Declaring `last` before the test made MWCC keep `last` instead, and writing `t[n - 1]` folded the `- 1` into the offset.
- An index computed twice came from two separate locals in separate scopes.
- `f32 m = c; m = cond ? m : -m;` loads the constant once. `cond ? c : -c` loads it twice.
- A call to `sqrt` in one branch makes the compiler load a member again after the branches join. If the original keeps it in a register, the source has a local copy.

### Masks and conversions

- **`bool` against `u8` shows in the asm.** A getter that returns a `bool` field compiles to a plain load; returning a `u8` adds a normalize. Make the field `bool` when callers compare it with `cmpwi`. `!x` stored to a `u8` gives `extrwi`, to a `bool` `srwi`. An inlined helper result passed to a `u8` parameter adds `clrlwi`; `bool` to `bool` does not. An `int` result avoids the normalising code that `bool` adds.
- A `BOOL` local passed to a `bool` parameter gives `or`/`srwi`/`rlwimi`. Passing the call directly gives `rlwinm`/`rlwimi`.
- `neg`/`or`/`srwi 31` right after a call that returns `bool` comes from `f() != 0` or `f() ? 1 : 0`.
- A `BOOL` built with `neg; or; srwi` means that the condition was negated into a variable. A plain `cmpwi` means that the value was stored directly (`isWait = IsPlaying()`).
- `cmpwi r3, 0` after a call that loads a byte means that the function returns `BOOL` or `int`. A `u8` return gives `clrlwi`.
- **Return `u32` instead of `u8`** to remove the caller's `clrlwi`. Return `u32` and cast to `u16` inside if callers do not mask again.
- `u16 sum += u16 call` gives an unmasked add. An `int` sum adds `clrlwi`.
- An `s32` local for a `u8` getter result puts `clrlwi` at the assignment. A `u8` local delays it.
- An `int` counter avoids the `clrlwi` of `UINT16` in unrolled loops.
- `extrwi rX, rX, 16, 15` before an unsigned int-to-float conversion is `(u16)(u16Value / 2)`. A plain `/ 2` or `/ 2u` gives `srwi` alone.
- `static_cast<u16>(bitfield) != 0` keeps `neg`, `or`, `srwi`.
- `p[0] + (UINT16)(p[1] << 8)` gives `clrlslwi`. `STREAM_TO_UINT16` gives `slwi`.
- **`s16` fields change a struct's default copy** from `lhz` to `lha`. To get `lha` in one function without breaking a copy elsewhere, keep the field `u16` and cast to `s16` at the use (`RPUtlMotionRecorder`).
- Masks passed as parameters to an inline join, `(a & maskA) | (b & maskB)`, are dropped only after the instructions are ordered. Literal masks fold too early. This changes order and registers even when a mask has no effect (`WPADHIDParser`). `x = 0; x |= v;` is a quick test for it.
- If float constants load a few instructions too early or too late, the number of dropped operations before them is wrong. An inline that returns `int` instead of `s16` removes one.

## Two instructions in the wrong order

### Arguments of a call

- **Call arguments, also of inlines and constructors, are evaluated last to first.** `Convert(screen, pos.x, pos.y, &pos.x, &pos.y)` loads `y` before `x` (`RPUtlDohGraphSun::Calc`). `VEC3 v(a, b, c)` evaluates `c` first, `pos.set(x, y)` evaluates `y` first, and a setter `(p, x, y)` loads `y` before `x`. Locals passed as arguments load in their own order. A 12-float matrix filled through an inline setter (`SetPinMtx(mtx, a, b, ..., l)`) loads `l` first into the highest float register and stores in field order, with no extra stack temporary. The `MTX34` constructor gives the same load order but adds a 0x30-byte temporary to the frame (`RPBowSequenceEditor::Update`).
- **Fill a vector field by field when the original loads in x, y, z order.** `VEC3 d; d.x = ...; d.y = ...; d.z = ...;` matched where the three-argument constructor swapped float registers (`RPUtlBoxShape::TestPoint`, `RPUtlCollisionChecker::SetBox`). It took `RPUtlCollisionChecker::TestSegment` from 232 to 42 differing lines and removed a saved float register. `VEC2` likewise, also when read from a table. Loading x, y, z into `f32` locals before the constructor fixes a load order instead (`RPUtlMotionRecorder::GetMtx`).
- Read `y` and `z` into locals before `atan2(z, -y)` when the argument order is off.
- A local for one float argument swaps the load order of two float arguments.
- A call argument loaded before an earlier argument's call was copied into a local first.
- To evaluate a reference argument before a call, pass it through an inline helper.
- **Object against argument.** `u8 v = f(); p->g(v);` loads `p` after the call; `p->g(f())` and `a->SetSplit(b->IsVersus())` load the object first. If the original calls `score.GetValue(i)` before `GetData()`, read the value into a local first. Compute a varargs value into a local before `GetInstance()->FormatFixed(...)`. For a by-value colour literal, take the object pointer into a local before the call to load the object first.
- `a ? b : c` in an inlined getter evaluates the call's arguments before its receiver. `if`/`return` does not.
- `f(3, c ? EnumA : EnumB)` keeps a branch and sets the other arguments first. Plain integers become branch-free.
- `new T(f())` allocates before it calls `f()`. If the original calls `f()` first, put its result in a local.
- Passing a string literal through an inline `Append(buf, str)` loads the literal (r4) before the buffer (r3). A direct `wcscat` call does the reverse.
- Making a call through a small inline function changed the argument load order.
- `Helper(..., p->GetTeam(), winner)` with `team == winner` inside loads `winner` before the call.
- A static inline `AddScaled(&dst, x, scale)` loads the scale first.
- `table[1]` loaded before `table[0]`: pass both through an inline wrapper.
- Argument load order at a call can reveal the parameter order, even between int and float registers.
- The width of a parameter (`u8` or `u32`) changes the order in which constant arguments load at the call.
- **Address-of-local arguments are scheduled in argument-register order** (`addi r3`, then `r4`, then `r5`) when nothing else reads them. `addi r4` comes first only when another instruction reads r4, such as `mr r5, r4` when one local is both source and destination (`nw4r::math::FRUSTUM::Set`). The order comes from the scheduler: inline wrappers, pointer locals and argument expressions don't change it (`RPBowBallModel::Draw`).
- **Load order for a few reads into an out pointer.** `GetColumn` loads row 0, then row 2, then row 1. Locals read in z, y, x order (`f32 z = ...; f32 y = ...; f32 x = ...;`) then stored x, y, z matched.
- Bind `const MTX34&` first to group the loads of a matrix column. References to fields of a nested struct keep their addresses in registers.
- Brace-initialise an aggregate such as `RPUtlDir` so that its members are evaluated in order.
- **An argument loads too early or too late before a call that takes floats and integers: test the parameter order of the callee.** Floats and integers use separate registers, so a wrong mix still passes the right values and the callee still matches, but the caller evaluates the arguments in another order. The order within the floats and within the integers is fixed; try every way to interleave them. This solved `SetStance` and `FindStance` (`FindSlope`), `OnUserDraw`, and `internalDrawStandard` (`GXSetFog` takes the color last). The mangled name in `symbols.txt` changes too.
- Locals for float arguments can be leftovers. Write the expressions in the call (`FindStance`).
- Swapped `f1` and `f2` in the arguments of a constructor: let the getter return `const f32&` (`RPUtlStableValue::GetValue`).

### Operands of add, subf, and and compares

- **`add` operand order.** `add r5, r6, r30` (entry pointer first) needed a pointer local, `GXColor* pColors = pEntry->colors; pColors[idx] = c;`. Indexing `pEntry->colors[idx]` directly reversed the operands.
- **An inline getter can flip the index `add` operands.** In `RPBowSequenceStandardUpdateNextPlayer`, `p->ballTypes[GetPlayer()]` gave `add r5, r0, r5`. Moving the lookup into `static inline int GetBallType(void* p, int player)` gave the original `add r5, r5, r0`. Try this before treating index order as blocked.
- `s32 index = num - 1; arr[index]` gives `add rX, num, this`. `arr[num - 1]` gives `add rX, this, num`.
- `for (i = 0; i < 1; i++)` gives the `add rD, index, base` operand order.
- `add r0, r0, r4` for offset plus base needs integer addition, `offset + (u32)base`. A `u32 offset` changes the `add` order in index math.
- A `const f32&` to a table element fixes the `add r3, r0, r4` form inside loops.
- Reading a table through a local pointer changes the index order.
- `a + f() + 50` with the sum in r3 came from a separate `int base = a + f();`.
- `int newI = (int)(10 * level); int oldI = (int)(10 * old); s16 d = oldI - newI;` fixed a swapped `subf`.
- `x == i` against `i == x` decides the `subf`/`subfic`/`neg` operand order.
- `mask & x->getTrigger()` and `x->downTrigger(mask)` swap the operands of `and.`.
- In `a >> s | b << (8 - s)` the operand order changes the schedule.
- `% 8` inside an inlined helper, in a `u8` local, schedules differently from `% 8` at the call.
- **The right side of a comparison or `|` can run first.** `a() > b()`, `a().f() < b().f()` and `a() | b()` call `b` first. Use two locals for left first.
- `if (a != (last = b)) { prev = last; }` loads `a` first. Plain `a != b` followed by `prev = b` loads `b` first.
- `1.0f == member` inside an inline bool getter gives the original load order. Returning the float from a getter does not.
- **A float test as a plain condition flips the `fcmpu` operands.** `if (send != 0.0f)` and `0.0f == send` give `fcmpu cr0, f0, f1` (constant first). `if (send)` gives `fcmpu cr0, f1, f0`, which `RPBowSequenceStandardUpdateIntro` needed.
- For two interleaved curve lookups, compute both frame values first and access the table directly, not through a pointer local.
- Swapping two independent declarations can fix a single moved `addi`.
- `mSide == side`, with `side` a local set before the `if`, gives the reverse `cmpw` operands of `GetSide() == side`.
- An inline with the body `GetSide() == side` loads the argument first, the body `mSide == side` loads the member first.

## The function is too long or too short

### Is something inlined that should not be, or the reverse?

See [inline functions and getters](#inline-functions-and-getters) for the limit and the pragmas.

- If the original calls small functions that ours inlines, and the vtable order is also wrong, suspect two source files.
- Plain member assignments can keep a helper out of line where setters get it inlined.
- **Replace hand-written animation calls.** `setFrame(getStartFrame())`, `setFlags(0)`, `setEnabled(1)` is `RPSysLytAnmObj::play()`, and `play((s16)(getFrameMax() - 1.0f))` is `playFromEnd()`.
- Identical branches are merged. A store that is overwritten in each keeps them apart.
- `MTX34 m = MTX34(f());` makes an extra matrix copy. `MTX34 m = f();` does not.
- An unused local that converts an int to a float leaves its stores, and discarded conversions still use a stack slot.
- A dead float computation in an `if` body keeps the test.
- An unused getter call leaves a load that the next block reuses.
- `read ? 5 : 5` leaves a dead compare. A folded `| 0` leaves a `nop`.
- An output that is never read can come from a helper that writes straight through its pointers.
- An extra live register at the end, or `li r3, 1` kept to the end, means that the function returns a value.
- **Empty functions that return their argument.** A function that is only `blr` may be `T* f(T* p) { return p; }`, not `void f() {}`. Check how callers use `r3`.
- A lone `blr` "function" after a tail call (`bctr`) can be the caller's dead return. Check for references.
- **A trailing `li rN, 0` before a call is a defaulted parameter.** Wii Sports' signature has one more argument than the mangled name suggests (`RPGrpModelAnm::Regist` and `RegistFromResFile` take a trailing `u32 = 0`).

### Index math folded into the offset

- **`mRows[n - 1].field`, `*(p + i - 1)` and `t[num - 1]` fold the `- 1` into the load offset.** For the original `subi` with `mulli` or `slwi`, give the index its own local: `int last = n - 1; mRows[last]`, or `int idx = num - 1; f32 x = t[tv][idx];`. `p[i - 1]` does not fold (outside loops).
- An index in an enum-typed local keeps `li`/`mulli`. An `int` local folds it.
- A `u32` index keeps base plus offset separate from the member offset. An `int` index folds them.
- `(p + n)[k]` gives one base plus offsets, while `p[n + k]` recomputes each index.
- `int i = ...; a[i]` gives `lfsx` and `add`. `a[expr]`, or `const VEC2& r = table[i]; f(r.x, r.y)`, gives `lfsux`. Indexing twice does not.
- `int count` against `u32` stops `count * 4` being shared with pointer arithmetic.
- A pointer local to the enclosing struct, used twice, gives a real `addi` for a member address. A pointer to the member itself is propagated away.
- `a[i++].x` split into two statements.
- `y = ++x->id` uses one add for both stores.

### Constants folded, or not

- **Inline setters fold a constant parameter.** If the original multiplies at run time, compute from the member just stored (`mFovY / 2.0f` in `EGG::Frustum::SetFovy`, which also fixed Bowling's `RPBowCameraSetReplayView`).
- **An inline helper parameter blocks int-to-float folding only through a local.** In `RPUtlLytFrameCursor::CalcAlpha` the original converts the constant 60 at run time (`li`, `xoris`, `lfd`). `CalcFade(mTimer, 60)` folded it into a float constant until the helper copied the parameter into a local first (`int d = den;`). A `0` passed the same way needs a local at the call site too, or MWCC reports a division by zero.
- `if ((inMax -= inMin) == 0.0f)` in an inline keeps a constant subtraction from being folded.
- An `f32` local that holds 0.0f, cast to int, keeps the `fctiwz`. A literal folds.
- One result variable set in `if`, `else` and a nested `if` stops its 0 from merging with an earlier constant 0.
- **`fctiwz` into a `u32`.** Cast the float to `s32` first. A direct `u32` conversion calls a runtime helper.
- **An integer times a float through the unsigned 2^52 conversion constant** came from a `u32 alpha = 255;` local multiplied by a float ratio (`RPSportsLytFader::Calc`).
- **Colors packed as 0xAARRGGBB.** `srwi 24` / `extrwi 8,8` / `extrwi 8,16` before four `stb` is an ARGB `u32` turned into a `GXColor`. The order of the four byte assignments sets the store order: `RPUtlLytBase` needed `a, r, g, b` in one helper and the four-int `ut::Color` constructor (`r, g, b, a`) in another.
- **Masking each color byte in an inline helper** (`(argb >> 16) & 0xFF`) let MWCC keep the four components in saved registers across four inlined calls.

## Loop form and counters

### Test at the top or at the bottom

- **Use `do`/`while` for loops without an entry check** (`RPUtlMotionKeyFrames` constructor, the `Clear` loops, sort loops). In `RPSportsScore::Sort`, a reference `T& rI = p[i]` in the outer loop fixed the rest.
- `for (;;) { if (p->kind < 0) break; p++; n++; }` keeps the test at the top. A `while` loop is inverted.
- `T* p; while ((p = Next()) != NULL)` tests at the bottom. Declaring `p` in the condition tests at the top.
- `while ((p = f()) == NULL)` puts the test at the bottom. `while (TRUE)` with a `break` keeps it at the top.
- A redundant `if (n != 0)` around a `for` adds a second `beq`. The loop alone already gives `beq; b`.
- **A loop guard written as `if (i < n)` after `u16 i = 0;`, around `for (; i < n; i++)`,** puts the counter's `li` before the guard and gives "two `beq` in a row" with the unroller's own check. A header local reassigned only inside that guard lets the zero-count path skip the reload.
- **Remove the zero check before a loop** with a const reference to a returned object, or `static_cast<Vector3f&>(member)` instead of an inline cast helper.

### Unrolled or not

- **`do { ... } while (--i >= 0);` stays a loop.** The matching `for` over a small array gets unrolled, or flattened when N is 1. It also avoids `mtctr`/`bdnz`; `while (--i >= 0)` gives `subic.` and `bge`. `do {} while (--p >= begin)` does it for pointer fills. A bubble sort needs nested `do`/`while (--i >= 1)`. An empty `do { } while (++i <= N - 1);` survives, an empty `for` is removed. Name tables go well with it: a local `const char* const names[]` and one shared `int i`, which also fixed a counter register.
- **Two unrollers, and the size of the body picks one.** The optimizer unrolls a small constant loop itself: each pass gets its own registers, and both conversions of one statement use one stack slot. Above a size limit (`--frontend` says `IsLoopUnrollable:No because loop size greater than threshold`) the back end unrolls it: both passes use the same registers. The size counts the expressions that are left after propagation, so wrapper inlines around a field do not add to it. `mBoxers[i].pBoxer->` written in each statement instead of a pointer local does (`RPBoxPosition::CalcMove`).
- **Small loops unroll on their own.** A 4-iteration loop over panes unrolls, so write a plain `for`. A `for (n < 256)` bubble sort with a `break` comes out unrolled by 2 with `mtctr 0x80` (`RPSportsRecordLyt`).
- A loop that contains a call is not unrolled. Four straight copies mean four written statements (often an inline helper).
- **Repeated `if (mode == N)` blocks are not a loop.** MWCC will not unroll `for (i...) if (mode == i)` into five compares. Write them out. A loop can also make the function small enough to be inlined into its caller.
- **Index arrays directly in an unrolled loop.** A `const VEC3& n = a[i];` reference made MWCC step a pointer from a new base. Writing `a[i].x` in the expression kept the original's offsets from `this` (`RPUtlDrawIsInView`).
- `X* p = &arr[i]` or an enum limit gives full unrolling.
- A fill loop from 1 with `src[i - 1]` unrolls differently.
- A `u32` loop counter with an `int` index local fixes unrolled `%` loops.
- Arrays of structs copy in a loop. Separate members unroll.
- **A `li r0, 1` / `li r0, 0` chain then `cmpwi r0, 0` is an unrolled loop.** Three `if (p[i] == NULL) return true;` checks give `cntlzw` for the last one. `for (int i = 0; i < 3; i++) { if (p[i] == NULL) return true; } return false;` in an inline helper gave the original flag chain (`RPUtlLytFrameCursor::IsPaneMissing`). It works with one element too: a `for (i < 1)` test in an inline gives the flag, a plain `== NULL` gives `cntlzw`.
- `for (i = N; i < N + 1; i++) if (x) return true; return false;` keeps the branch. A plain `if` becomes `cntlzw`.

### Counters and walking pointers

- **One counter or one per loop.** Separate `for (int i...)` counters per loop, instead of one shared `int i`, can fix the counter register in later loops. For two list loops in different saved registers, one iterator declared before the flag and reused by both fixed `RPSportsLayoutCursorBase::Calc`.
- **Loop walkers are created in the order in which their expressions first appear in the loop,** and the first one gets the highest register. If the original's first walker belongs to an array that your loop names last, the loop named it earlier, perhaps in code that was dropped. An unused local that holds the result of an inline getter (`int player = mpDatas[i]->GetPlayer();`) does that: the walkers are made between the two passes that remove it. The same member read directly is gone before (`RPTnsMiiManager::LoadResourceTraining`). `--frontend` shows it as `Found reduction in strength`.
- **Loop walkers are incremented in the order of the counters that drive them.** When two arrays indexed by the same `i` get their pointer increments in the wrong order, give the second array its own counter in the `for` header: `int j = 0; for (int i = 0; i < n; i++, j++)`. Incrementing `j` at the end of the body did not work.
- `for (...; no++, i++)` and `i++, no++` order the increments differently.
- **A step-2 counter turns array accesses into moving pointers.** An index computed from `i` gives base plus offset. `i++, even += 2` in the `for` header with `odd = i * 2 + 1` in the body gives a walking pointer for the even entries and base plus index for the odd ones.
- `p[i]` in a loop increments `i` before the pointer. `*p; p++` does the reverse.
- `Step& r = *p; p++; r.id = id;` stores through the old pointer. `p++->id` does not.
- One `Particle*` reused for the first element and the loop.
- **A loop pointer declared inside the body** (`T* p = &arr[i];`, with the other array indexed directly) gave the original's base register. An outer pointer stepped with `p++` did not.
- **Two loops written directly in the function, each declaring `T* p = &arr[i];` in its body,** make MWCC hoist one base address that both loops share (`addi r31, this, off; mr r24, r31`). If a later loop's value sits a register or two below the original's, the original may have used this shape instead of an inline helper with a walker passed in (`RPBowLytCount::Calc`). Check the original first: if it steps a walker (`addi rX, base, off`, then `+size` each pass), this shape is wrong (`RPBowLytCountNagitaoshi::Calc`).
- **Two walkers swapped in a loop that binds and then plays an animation:** load the element before the call and again after it (`p = a[k][i]; bind(p, panes[i]); p = a[k][i]; p->play();`).
- **A list address kept in a saved register.** When an inlined member search loop keeps `this + offset` in a saved register and the original recomputes `addi` on each pass, write the search as a free `static inline` function that takes the list by reference (`RPSysResourceManager::LoadCompressed`).
- **Calling a member through a static inline getter** (`GetPins(ctx)->isStanding(i)`) hoists the base address as a compiler temporary. A pointer local, a reference or a plain helper that takes the pointer kept the wrong order.
- **To scale an index before loading a loop bound** (`clrlslwi` first, then `lwzx base, idx` in the loop), pass `&array[idx]` to the inline helper and index `(*pp)[i]` there.
- `VEC3Normalize(&v[i], &v[i])` gives two loop pointers. `PSVECNormalize` called directly gives one.
- A const pointer parameter can change the caller too: the compiler may keep an extra walking pointer for `f(&arr[i])`. `T& r = arr[i]; f(&r);` removed it in `RPGolBallManager::CalcModel`. After such a change, compare every caller, also in units that are not linked.

## Floats

### Operand order of `fmuls` and `fadds`

- **`x / 2.0f` keeps `x` first, `x * 0.5f` puts the constant first.** Both compile to a multiply. The first operand also loads first. The same goes for `x / 4.0f` and `x * 0.25f`. `i / 32.0f` gives `fmuls f0, f0, fK`, as `RPBowCtrlDrawDebug` needed; `i * 0.03125f` loads the constant first.
- `t * 3.1415927f` compiles with the constant first (`fmuls f1, f0, f1`). `t * EGG::Math<f32>::pi()` keeps `t` first, as `RPUtlMathLibEase` in `RPUtlMathLib` needed.
- `x = a; x *= b;` instead of `x = a * b;` fixes operand order and registers. `x *= c;` as its own statement flips the operands. `x *= a; x += b;` differs from one expression.
- **Commutative float products compile the same either way.** `(a * b) * (c * d)` and `(c * d) * (a * b)` give identical code.
- **Hermite operand order.** `p.x * h00` instead of `h00 * p.x` fixed the `fmadds` operand order (`RPUtl_801C67B8`).
- `Vec2` locals fix the operand order of `fmuls`.
- A random sign in its own local flips the operands of `fmuls`.
- A macro orders product factors differently than an inline.
- **The grouping of a sum with constants decides load and add order:** flat `a + b + c + K` against `a + b + (c + K)`.
- An inline helper that reads `m.m[row][col]` fixes the sum order where `_00` fields do not.
- `(a + b) / 2.0f` on `VEC3` matched where `* 0.5f` did not.
- `f32 frame = GetFrameStep(); step = frame * step;` keeps the load of the constant first.

### `fmadds`, `fmsubs` and `fnmsubs`

- **A product or sum in its own local is not fused.** `x = a - 0.15f * b;` gives one `fnmsubs`. `f32 r = 0.15f * b; x = a - r;` gives the separate `fmuls` and `fsubs` that `RPBowSoundStartPinPin` needed. The same goes for `f32 square = x * x; square - 1.0f`, and for a product stored before it goes to an inline rounding helper, which also keeps the constant order. One expression instead of `+=` steps fixes `fmadds` registers.
- **An `fmadds` with the int-to-float value first:** read the other factor through a pointer local (`*pScale * n`). Swapping the operands changes nothing.
- **Scalar dot products.** `VEC3Dot` compiles to paired singles. If the original has `fmuls` then two `fmadds`, write the dot product out or use a scalar helper.
- **A dot product: written out or through a helper, depending on the function.** Writing `d.x * n->x + ...` matched `RPUtlCollisionChecker::NextSphere` and made `RPUtlCollisionModel::TestPrism` worse. A `const VEC3*` helper, a `const VEC3&` helper and a non-const pointer helper each compile differently.
- **Lerp with `t` first.** A lerp that keeps `fmuls 1.0, t` needs an inline `LerpT(t, a, b) { return a * (1.0f - t) + b * t; }`. Plain expressions fold the 1.0 (`RPUtlDohGraphSun::CalcVisibility`).
- A sign helper that returns the `?:` differs from the `?:` in place. One inline that maps and clamps differs from `Clamp(Map())`.
- `x = StepUp(x, step, max)` with a named sum inside the inline fixes a capped add.

### Constants in registers

- **Keep a non-const local for a repeated constant.** `f32 step = -192.0f;` keeps the constant in a register; `const f32` folds it and changes the code.
- `-width` gives `fneg` only from a non-const local (`f32 amp = 2.0f; ... + -amp`). A `const f32` becomes a second constant.
- **A multiply by 1 survives** with a non-const `f32 scale = 1.0f;`, or in `x * 1.0f + y` when the scale is an inline parameter.
- **An unfolded `x + 0.0f`.** MWCC folds a literal `+ 0.0f`. If the original adds a zero register (`fadds f0, f0, f27`), use a non-const `f32 zero = 0.0f;` local, and reuse it in the zero compares that share that register.
- `f32 d = 34.0f; d *= d;` gives an `fmuls` before the loop.
- **Constant floods spill through stack doubles.** A function that stores more distinct float constants than there are free float registers keeps the excess as `lfs`, `stfd` to the stack, later `lfd`, `stfs`. Those are the constants used last in source order. If the wrong fields show that pattern, reorder the assignments; do not add `f64` locals (`InitCameraTransformConstants`).
- **Keep `sin`/`cos` results in locals.** When the original saves a raw `sin` result (`frsp f18, f1`) and does the arithmetic only after the `cos` call, write `f32 s = sin(a); f32 c = cos(a);` and use them in the call. Putting the calls in the arguments makes MWCC finish each argument right after its call. A repeated angle constant also needs a plain `f32 a` local, or MWCC passes a folded double.
- `f32 x = 0.0f` before an `if`/`else` that sets it.

### Order of the constants in `.sdata2`

When the constants of a whole function sit in the wrong place, see [data and section order](#data-and-section-order).

- **Constants go to `.sdata2` in order of first use in an expression.** Naming a subexpression moves its constants ahead of the outer factor. `x += 160.0f; int c = x * 0.25f;` puts 160 before 0.25; as one expression they come out reversed. `pOut->w = 0.5f * s;` before `f32 inv = 1.0f / s;` gave the original order (`RPUtlMath::MakeVectorRotation`).

### Vector and matrix classes

- **EGG vector operators stay calls.** With the current `eggVector.h`, `Vector3f::operator+`, `-`, `*`, `/`, unary `-`, `cross` and `normalise` compile to calls, while `+=`, `*=`, `dot` and `squaredLength` inline, as the originals do. A weak copy of `operator/` lands in whichever unit first uses it (`__dv__Q23EGG8Vector3fCFf` in `RPSportsUtlModelRigid`).
- **`EGG::Plane3f(normal, point)`.** A plane copy of the normal with `lfs`/`stfs` followed by the dot product with the point comes from the `(normal, point)` constructor, not `(normal, normal.dot(point))`.
- `EGG::Vector3f` instead of `nw4r::math::VEC3` for a local makes the compiler keep the addresses of y and z in registers.
- Put ratios straight into the `VEC3` constructor.

## Inline functions and getters

### What the inliner measures (`--inline`)

`mwcc_trace.py <unit> [function] --inline` prints the inliner's decision for every call: its size, the limit, and `inlined`, `call` or `fixed` (no size can expand it). `--full` shows what each size is made of. The rules, read from the compiler:

- A function has an own size: about one for each statement and each expression node, as written. The size of a call is the callee's own size, plus the size minus 1 of every call in it, through all levels. It is expanded when that is at most 512 (`inline_max_size`).
- A callee with a body in the file counts in its caller's size even when it is too big to be inlined itself. So a small function that calls a big one three times can be over the limit.
- The limit is halved while the caller, fully expanded, is larger than 7000 (`inline_max_total_size`). No matched `Pack` unit gets there.
- Without the `inline` keyword a function is made inline only if it has at most 15 statements, with the return at its end, and at most 1024 bytes of locals (`inline_max_auto_size`). A function that takes or returns a class with a destructor by value, or takes `...`, is never made inline.
- Costs, for a guess: a getter instead of the member 1, a named local 2, `RP_ASSERT` 2, `GetMaterial(name)` instead of `GetMaterialIndex(name)` 7.

### What gets inlined

- **Deferred inlining.** The project builds with `-inline auto -inline deferred`, so a small function defined anywhere in the file can be inlined into a caller. Wrap a caller in `#pragma push`, `#pragma dont_inline on`, `#pragma pop` when the original keeps the call.
- **Boxing is built without `-inline deferred`** (`cflags_rp_box`): only functions defined earlier in the file are inlined. A few units need it, with constructor-first order: `RPBoxBoxer`, and `RPBoxObjManager` improves with it. Decide per unit with `extra_cflags`.
- Without deferred inlining, small getters defined after their callers are not inlined.
- **Keep one call out of line with `DECOMP_DONT_INLINE` on the callee's declaration.** This also works for a call inside a `switch`, and for a one-line getter that other units call. `#pragma dont_inline` on the caller turned a `_VEC3` copy into a call too (`RPUtlCollisionChecker::Next`), and around the getter's body it turned the body into a call (`RPSportsLytBwgGlfScorecardGetScreen`).
- **Auto-inlining has a limit on the statement count.** One extra named local, or `if`/`else` instead of ternaries, can push a function over it and keep the `bl`.
- **A constructor inlined into another one stops expanding calls when the result passes the inline limit (512).** Accessors on a list node add cost even when the code does not change; this fixed three Tennis pool units without a pragma. Constructors of `VEC3` members count too, `_VEC3` avoids that.
- **Wrappers change the inlining depth.** With a one-line inline wrapper around a call, the callee was no longer called directly. Wrapping a large inline in another inline can stop nested inlining.
- Holding the inner call of `g(f(x))` in a local first can change whether MWCC auto-inlines the function.
- An inline is called, not expanded, inside `?:`.
- **Template members.** Members of a class template are not inlined, even tiny ones. They come out weak at the end of the unit's `.text` (`RPSportsStateMachine.h`). A non-inline member of a primary class template that is defined outside the class stays out of line and lands after the callers.
- **A function body that the original inlines elsewhere.** If one function is a standalone copy of a body the original inlines in a second function, the two may need different source: a plain function for the first and an `inline` helper for the second (`RPUtlDrawLine` and `RPUtlDrawRect`). Their stack slot order differs.
- **A constructor body without a vtable store** means the real constructor is inline and calls a member such as `Reset()`; the caller stores the vtable (`RPSportsStaticMem::CreateInstance`).

### The inline limit pragma

- **`#pragma inline_max_size(N)` is a diagnostic: it shows which helpers the original did not inline.** Do not mark a unit Matching because of it without the owner's approval.
  - At the top of the .cpp it can explain a constructor whose pool or list helpers stay calls. Around a single function it has no effect with `-inline deferred`: what counts is the state at the end of the file.
  - It acts on functions defined inside a class too, not only on automatic inlining.
  - Its effect is not monotonic near the limit, so test neighbouring values before trusting a range.
  - `inline_max_size(512)` gives the same code as no pragma in the five Tennis pool units, so 512 may be the default.
  - No single value fits every Tennis pool unit (256 breaks `RPTnsBallManager`).

### How to shape a helper

- An inline that reads members directly gets other registers than one that gets them as arguments. Read a member of a member, or a member used as a lerp ratio, through a getter.
- In a const member, pass members straight to the inline, not through locals.
- Put a whole block in an inline member that takes the object.
- Put a repeated "if longer, update" block in one inline with output pointers.
- An inline that returns the `switch` value keeps the branches.
- **Inline random code:** change the static directly and read it again in the caller. A local copy does not match. A random seed can be a function-local static inside a static inline function.
- Float getters by value copy, which changes load order and registers. `const f32&` getters act like direct member access.
- `const f32&` on an inline helper keeps the load order of its argument. `T* const` forces a copy.

## const and references

- **Check `const` on pointer and reference parameters early.** It fixed functions that were 18 to 241 lines off.
  - The original stores before it loads: the parameter is probably not const (`RPUtlMath::SlerpMtx`, `RPUtlMath::LerpBasis`, `RPSportsKokeshiMgr::CalcMtx`).
  - Loads sit above stores: it probably is const (`RPUtlLytFrameCursor::SetTarget`).
- `const` on a pointer parameter (or a const method) moves loads above stores and changes saved registers. It fixed `RPBowRemote`, both KCol searches and `RPBowPlayerGetBallMtx`.
- **Try dropping `const` when only scheduling differs.** It took `RPBowAccAnalyzerUpdate` from 92 to 4 lines and finished `CalculateNpcThrowVelocity`. A `const_cast` in the body did not help there.
- **MWCC does not merge a load through a const pointer with the same load through a non-const one.** If the original reloads a field for no clear reason, make one access const (three places in `RPBowAccAnalyzerUpdate`). Reading it the same way both times shares the load.
- `const` on a method also lets MWCC skip reloading a member after stores through the hidden return pointer. A by-value return that reloads `this->m` after writing the result needs a non-const method. Dropping `const` fixed 6 functions in `RPSportsPlayer` and `RPSportsScore`.
- A const local pointer lets MWCC reuse a loaded field across a store to a local array (`pFace` in `RPBowKColTestPrism`).
- A non-const matrix reference parameter makes copies go one component at a time.

## Structs and copies

### Words or floats

- **How a struct is copied shows its type.** A default copy of a struct with array members copies in pairs; separate named members copy one by one. A by-value `return *pSrc;` gives `lwz`/`stw`, member-wise assignment gives `lfs`/`stfs`. `RPUtlVec3` to `RPUtlVec3` copies with `lwz`/`stw`, through `const VEC3&` with `lfs`/`stfs`.
- `RPUtlVec3 a; a = b;` copies floats, `RPUtlVec3 a = b;` copies words. `VEC3 v; v = expr;` differs from `VEC3 v = expr;`. `v = w; v.y = k;` differs from the constructor with three arguments.
- **Copy whole `VEC3`s between members** (`a[i] = b[i].v`) for the original `lfs`/`stfs` copies. Copying field by field reloads the base pointer each time. If the original reloads the source member instead of reusing a register, it is a whole copy too (`RPUtlLytFrameCursorCircle::UpdateFrame`).
- A user copy constructor that assigns x, then y, gives float copies. A struct with an inline destructor is copied member by member.
- **A nested struct with a user copy constructor** copies as `lfs`/`stfs`, but its implicit `operator=` copies `lwz`/`stw` words (`RPUtlLytFrameCursor::Target::Size`). `nw4r::lyt::Size` can't stand in there: its zeroing constructor makes MWCC emit an array loop.
- **A member-wise struct copy needs a non-POD struct.** A byte loop for a `char` array, `lfs`/`stfs` for floats and `lwz`/`stw` pairs for a nested POD struct came from a struct with an empty user constructor (`Target() {}`). Without it MWCC block-copies the struct or removes an unused copy. The empty constructor does not add a `__construct_array` call (`GetTargetScreenPos`).
- **A struct copy followed by `strcpy` and per-field `lfs`/`stfs` is a user `operator=`.** `Target tmp = mTargets[2]; mTargets[1] = tmp;` with an `operator=` that copies the name with `strcpy` and the floats one by one matched `CalcAlpha`.
- A struct that holds one float copies with `lwz`, a plain `f32` with `lfs`.
- A struct of only bools copies byte by byte.
- **`EGG::Matrix34f` copies in a loop,** giving paired `lfs`/`stfs` for a matrix copy (`RPSysKokeshiHead::SetMtx`).
- **A struct copy that skips a word.** If a default copy jumps over 4 bytes (in `RPBowChallengeDataManagerRestoreObstacles` the loop copied 0x4-0x424, then started again at 0x428), the skipped word is likely a vtable pointer (here `PhysicsBody` at 0x424 inside `ObstacleInstance`). Copying the real type did not match, so the match uses stand-in types. An empty struct in the gap still copies a byte, and an unnamed bitfield made it worse. A member type with `T& operator=(const T&) { return *this; }` matched.
- If a loader copies several members at once, they are one struct (`RPBoxBoxer`, 0x244 to 0x260).
- The struct swap `temp = a; a = b; b = temp` matches the interleaved byte copy.
- **Pointer locals used only for a struct swap** (`VEC3* pA = &a; tmp = *pA; *pA = *pB; *pB = tmp;`) keep the structs address-taken while dot products on them stay written out. Address-taken locals change integer CSE elsewhere (kept pointers, reloads).
- `mBaseDir = mDir = DIR_IDENTITY` stores the loaded words twice.
- A struct copy `a = *p` keeps the struct on the stack. A pointer array goes to registers.

### Initializers and arrays

- Setting struct fields one by one gives immediate stores. `= {...}` copies from `.rodata`.
- Brace-initialised `_VEC2` arrays are copied from `.rodata`. `VEC2(x, y)` elements load each float.
- A non-static `const s32 arr[]` local loads all its words up front; `static const` does not. A local `const Struct arr[4] = {...}` gives the `lwzu` word copy.
- **A `VEC3` array filled from temporaries gets the temporaries' stack slots and `frsp` copies.** Aggregate initialization builds the array in place. A struct of two `VEC3` in an aggregate initializer builds stack temporaries and copies them word by word.
- A local array filled by a loop differs from an initializer list.
- `T a[] = {T(), T(), T()}` constructs and destroys each element separately, with no array helper calls.
- An empty unrolled construct loop in a constructor means that the array's element itself holds an array of class objects.
- A constructor on a struct nested in arrays shows up as loops in a static local's guarded init. A struct that holds the array (`RPBowWall`) changes the shape of the array constructor loop.

### Colors

- **A local `GXColor` initializer is one 4-byte constant.** `GXColor white = {255, 255, 255, 255};` copies a 4-byte `.sdata2` object byte by byte. If `symbols.txt` splits that object into four 1-byte symbols, the diff shows `LBL+0x1` against a separate label. Merge them into one `size:0x4 align:4` symbol and run `configure.py` (`RPBowLayoutManagerUserDraw`). A loop that walks a pointer may also need `int i;` declared before the pointer to get the original register pair.
- `ut::Color(u32)` stores one word. `Color(r, g, b, a)` stores four bytes.
- **`ut::Color c; c.Set(255, 255, 255, 255);`** gives a stack color stored as `-1` and then four `0xFF` bytes, copied for a by-value argument. The four-argument constructor builds it in place (`RPUtlLytFrameCursorCircle::Reset`).
- A color set in the member initializer list as `mColor((GXColor){0, 0, 0, 128})` gives interleaved `lbz`/`stb` pairs. A body assignment does not.
- `const GXColor c = X;` keeps a by-value colour in one register.
- **A by-value `GXColor` parameter never arrives in `r3`.** If `r3` is split into bytes, the parameter is a `u32` 0xAARRGGBB. A `clrlwi 16` before `GXBegin` means the vertex count is an `int` (`RPUtlLytBase::beginDrawLine`).
- **A 4-byte POD struct returned in r3.** When a result is split into bytes stored one by one through r0, the callee returns a `GXColor` by value (`GXColor c = fn(); c.a = x;`). Make sure such C functions are declared `extern "C"`.
- A default argument passed by value (`GXColor color = WHITE`) shares one stack slot across calls and copies the constant once. A color local or a wrapper does not.

### Passing and returning by value

- **A struct return through a hidden pointer in `r3` needs a destructor.** `EGG::Vector2f` has one. `nw4r::math::VEC2` comes back in `r3`/`r4`.
- A function that fills a struct through its first pointer argument often returns it by value. MWCC only builds it in place if the class has a constructor.
- `T x; x = f();` can drop the struct-return copy that `T x = f();` keeps.
- `RPSportsScore tmp; tmp = rNew;` keeps more of a temporary's stores than a copy-construct.
- An unused `EGG::Vector2f p = pos;` copy is kept in the output; the same copy as `VEC2` is dropped. On a by-value parameter it gives the callee-side stack copy.
- Passing an nw4r `VEC2` to a `const EGG::Vector2f&` parameter makes a hidden temporary. The member type has to match.
- A class passed by value shows up as an extra word-by-word copy on the stack.
- A temporary built float by float, copied word by word to a second slot, then float by float into a member is a `VEC3` passed by value to an inline setter.
- Bind a returned `Vector3f` to a `VEC3` local to get the original's temporary and word copy.
- An 8-byte POD struct returned by value has no extra stack copy. `VEC2` adds one.

## Stack slots

- **Named locals get the highest slots, then temporaries in source order, and inline helpers come last.** A temporary or local inside an inlined function gets a slot below all of the caller's, so slot order reveals which code was a helper (`IsSamePane` in the cursor `SetTarget`). If a `VEC3` temporary sits lowest in the original although it is built first, move its expression into an inline helper (`CalcWalkPos` went from 80 differing lines to 8 that way). Also seen with `GXColor` and `RPSportsScore`.
- **Among named locals, the last declared gets the lowest address.** Declare structs in reverse order of use for rising addresses. For `VEC3` locals, assign by component and declare in reverse. Returning a `VEC3` from an inline member writes straight to the result.
- **If only the slots differ, move the code into or out of an inline helper.** Two by-value temporaries in an `if`/`else` had swapped slots until the block moved into an inline member; the same block in two functions is a hint for this. `T x = f();` or a `VEC3` inside a helper or getter sits low in the frame (`renderEntities`). A TEV block with its `GXColor` in a helper fixes the slots too.
- **By-value class arguments and returns get stack slots top-down in creation order.** If the first call's copy sits below the second's in the original, route the first call through a static inline helper. Constant locals in an inline helper also sit below the caller's.
- A function that returns `MTX34`/`VEC3` by value, assigned directly, gets a low stack slot. Named locals get high slots in declaration order.
- Pass temporaries to a pointer parameter through a small const-reference helper. This keeps left-to-right evaluation and the low stack slots.
- Locals and aggregates in an inlined body get the opposite stack order from the same body written directly. Two nested helpers move a temporary to the lowest slot.
- Out-pointer bools in an inline helper get reversed stack slots.
- A by-value struct result stored twice on the stack came from a static inline helper with a named `VEC2` local.
- The order of int-to-float locals sets the stack slots.
- An uninitialised vector takes its slot from the place of its declaration.
- Two `VEC3` locals and one 24-byte struct get different slots. The declaration order of `VEC2` locals sets their slots.
- A 2D distance kept in a `VEC3` leaves a 12-byte slot. `VEC2` gives other slots.
- A default colour argument that calls an inline getter shares one stack slot.
- Matrices declared first mean one function, not a helper.
- **Stores to an unused stack area mean constant or dead struct locals.** MWCC copies a constant local (such as `VEC3 axisX(1, 0, 0)`) into a member as constants, but still writes the local to the stack. If the original ends with stores of 1.0 and 0.0 to stack slots nobody reads, declare those locals. Their declaration order decides which constant lands in which register (in `RPBowPinStandUp` only X, Y, Z worked). An unused `VEC3 v(0, 0, k)` leaves partial dead stores. A `VEC2` filled field by field and never read does the same, and replaces `volatile` float stand-ins. Dead `f32` locals are removed.

## Switch, conditions and booleans

### Branch shape

- **Branch shape.** A `beq` to the body followed by `b` to the end came from `switch (x) { case 0: ... }`, not from `if (x == 0)`. A `subi`/`cmplwi` range test came from `i == 2 || i == 3`, not from a `switch`.
- **`if (a) return; if (b) return;` gives `beq`. `if (a || b) return;` gives `bne; b`.** Each form was right somewhere. `bne L; blr; L:` right after a `beqlr` is one `if (a || b) return;`. An early return on `!a || !b || c == TRUE` gives `bne; b end`, which nested ifs do not.
- **An early return placed at the end.** When the original puts `li r3, 0` after the body, write `if (cur != idx) { ...; return true; } return false;` (`RPUtlLytButton::StartAnm`).
- `if (a >= 0 && a < MAX) { ... } return false;` gave the original branch layout where early returns did not.
- `if (n <= 10) { if (n < 10) ... }` gives one compare with `bgt` and `bge`. `n < 10`, then `n == 10`, does not.
- `if (f() == 0)` and `if (!f())` can give different branch layouts. `x == FALSE` or `?:` can also differ from `!x`.
- `(flags & BIT) != 0`, the same with `? true : false`, and the plain test differ.
- An inline getter late in an `&&` chain adds partial flags. A direct member read does not.

### Range tests and combined tests

- **`x == 0 || x == 1` becomes one range test (`cmplwi x, 1`).** `a == X || a == X + 1` does so only through a local copy. To keep two compares, read the field through an inline getter each time (`GetMode() == 0 || GetMode() == 1`; this fixed the branch shape in `RPBowScene::OnReset`), or write `!x || x == 1`. `if (a != X && a != Y) return;` also gives two compares, while `==` with `||` or a `switch` gives the range check.
- **`|` instead of `||` is branch-free.** `(x == 1) | (x == 2) | (x == 3)` gives the `cntlzw` chain. `bool a = s == 0; bool b = s == 1; return a | b;` gives `cntlzw`/`cntlzw`/`or.`. `(a == b) | (flags & x)` gives the combined `rlwimi.` test.
- **`mfcr` means a float or sign comparison kept as a value.** `(a < 0) & (b > 0)` gives `mfcr` and `and.`. `x >= 0 ? 1 : 0` gives `mfcr`; enum values keep the branches. `mfcr; extrwi.` before a branch is an inlined `bool IsGreater(f32, f32)`. With `cntlzw; srwi` added, it is `cond ? 0 : 1` passed to an inlined function, or `return !IsGreaterEqual(a, b)`.
- `int s = f(); if (s >= 0) { switch (s) ... }` gives the `cmpwi cr1` / `blt cr1` form.

### `cmpwi` or `cmplwi`

- **The type of the operands decides.** An enum or `int` compare gives `cmpwi`; a `u32` variable or cast, or `u16 >= const`, gives `cmplwi`. An `int` local or cast for a `u16` count gives `cmpwi`. In an assert against a `u16` count, an `int` index gives `cmpwi`/`bgt` and a `u16` index gives `bne` (`EGG::LightManager::GetAmbientColor`).
- `p != (T*)NULL` gives `cmplw` with a zero register. Plain `p != NULL` gives `cmpwi`.
- **`cmplwi r3, 1; bne` after a call that takes a temporary `EGG::Vector2f`** needs the temporary as a named local, or the result kept in a `bool` first. A temporary in the call gives `cntlzw`.

### Ternary or `if`

- **Ternaries on integers become branch-free.** `x ? 4 : 5` compiles to `neg`/`or`/`srawi`, others to `cntlzw`/`srwi`. To keep the branch, write `int b = 5; if (x) b = 6; return b;`. An `if`/`else` that sets 1 or 0, or an inline that returns 1 or 0, is branch-free too; `int on = 0; if (...) on = 1;` is not.
- `cond ? enumA : enumB` keeps a branch. With ints it has none. `cond ? Enum_A : enumVar` as an argument only matched when the variable had the enum type. `cond ? 0 : 1` as a table index differs from `!=`.
- `if (x) return 2; return 1;` gives `addi`. `?:` adds `clrlwi`.
- `1 - f(x)` gives `subfic`. `f(x) ? 0 : 1` gives `cntlzw`/`srwi`.
- `cond ? 2 : 1` becomes `cntlzw` math, also as an inline with two returns. `int d = 1; if (cond) d = 2;` keeps the branch.

### Building a bool

- **`return a && b;` gives `li r3, 0; bnelr`,** so 0 is set first. `if (a && b) return true; return false;` gives separate branches: `li 1; b; li 0`. `return a || b;` and `if (a || b) return true; return false;` differ too, also in size. `return cond ? true : false;` around an inline `a || b` getter materialises the bool.
- **`bool r = false; if (a || b) r = true; return r;`** gives `li 0`, then `li 1`, in a single result register. `return a || b;` gives the reverse, and `return a && b` used two registers. `bool r = a && b;` differs from the `if` form too.
- One result variable instead of early returns avoids the compare-to-boolean idiom.
- `return A() || IsEnd();` with `IsEnd()` a nested inline gives `li 1` then `li 0`. Writing both tests out reverses it.
- A flag built with `li 0`/`li 1` and then tested: an inline `IsActive()` that returns `a && b` creates it. Testing two getters in the `if` gives direct branches.
- Write flags as one expression (`flag = !a && !b`), not `flag = 0; if (...) flag = 1`.
- `x = f(); if (x != -1) flag = false;` needs the local. Testing the call directly gave a branch-free `subfic`/`or` sequence.
- A double `cntlzw; srwi` is `BOOL a = x == 0; int b = !a;`. One expression folds.
- `b ^= true` on a `bool` gives `xori`/`neg`/`or`/`srwi`. `bool ^ 1` gives `extrwi` and `xori`. `!bool` gives `cntlzw`.

### `switch`

- **Empty cases change the compare tree.** An extra `blt` or `bge` to the end needs empty entries such as `case 2: break; case 3: break;` (`RPUtlCollider::Collide`), or `case 0: case 1:` before `case 2`. An empty `case 0: break;` shows up as `beqlr` or a `beq` to the end. An empty case last, or before `default`, moves the pivot. An empty case placed first leaves a dead `b`.
- Two switch cases that only `break` get merged. Use `return` in one of them if the original keeps both.
- `if (x != 1) { switch } else { ... }` puts the else block last in both code and string pool. Use the string order to choose the branch sense.
- `default: continue;` in a `switch` that picks a pointer.
- Assign a cast parameter to a local inside the case, not at the top.

## Virtual tables, destructors and function order

### Order of functions in `.text`

- **Under `-inline deferred`, functions come out in reverse source order,** and so do the string pool and the `.sdata2` constants. Write the definitions in reverse address order; this fixes all three together (`RPSysBootScene`, `RPSportsStaticMem`, `RPBowSound`, `RPUtlKColChecker`). In C units asm functions keep the source order. If a newly linked unit fails the hash, check this first. A full DOL diff catches order errors that `match.py diff` misses.
- **Inline virtuals come out weak at the end of `.text`,** in vtable order (`RPSportsLayoutBase`), in class declaration order where the two differ (RP Graphics), and in one Tennis unit in reverse. An empty inline virtual is emitted next to the function that calls it, even though the call is virtual. Mark them `scope:weak` in `symbols.txt`. Every unit that emits them must use the same names. Two names for one weak function make the DOL 0x20 bytes bigger and break the hash (`RPSportsLayoutBase`).
- **Other weak inlines come right after their first caller, last referenced first.**
- **Members of a class template come out in the order of their declaration in the class,** not of definition or first use. Reverse declaration order was seen too. The exception is the members before the first one that uses a template member not used yet: those come out first, in declaration order. A member used only by a later one comes out after it.
- A template virtual defined in the class is emitted after its first user. Defined outside without `inline`, it moves to the vtable group near the end. An inline member that uses a template member can change the order of that template's functions, even with no caller.
- Overloads with the same name are grouped, also virtual ones. So a function that is out of place has another name.
- Small functions after a destructor thunk belong to the next unit.

### Where a vtable goes and in what order

- **The key function decides which unit gets the vtable.** It is the first virtual that is not inline in the class. If it is left undefined (not pure), MWCC emits no vtable in that unit: `RPUtlLoadSaveDataScene` needed this, because no base vtable exists in the DOL and declaring `VF_0x5C` as `= 0` emitted one. Moving the destructor's declaration changes the file but not the slots.
- **Vtables in `.data` come out in reverse order of class declaration,** so class order in a header and include order matter. The place of the key function does not. A class nested after the state members puts its vtable before the state vtable.
- Nest helper classes after the state member and write `virtual ~X() {}` to fix the vtable and destructor order.
- **Weak vtables.** A class with only implicit virtuals emits a weak vtable and destructor wherever its constructor is inlined. Declaring the destructor out of line stops that. `virtual ~X();` plus `inline X::~X() {}` outside the class makes both weak.
- A file's vtables come after all its jump tables in `.data`. A vtable in the middle suggests two source files.
- **A trailing zero word after a small vtable is alignment, not a pure virtual slot.** Vtables are padded to 8 bytes. If the game creates the class with `new`, it has no pure virtuals.
- **dtk's automatic FORCEACTIVE list does not cover unreferenced vtables.** Add them to `force_active:` in `config/RSPE01_01/config.yml`.

### Order and form of destructors

- **Where a destructor sits shows how it was written.** An explicit `virtual ~X() {}` comes at the end of `.text` with the other inline virtuals. An implicit one comes right after the normal functions. Among themselves, implicit and explicit ones come out in opposite orders; implicit virtual ones come out in reverse class declaration order, so include order matters. An inline destructor in the class can land after the implicit ones. The light and fog managers needed explicit ones. If weak destructors are in the wrong order, define the owner's destructor inside its class. Object diffs still say MATCH; only the hash catches it.
- Defining the destructor first in a `.cpp` put it last in `.text`.
- **A global destructor needs an out-of-line `~X() {}`.** The implicit destructor comes out weak, even when its code matches (`RPSysBootScene`).
- Thunk order follows the base class declarations, so an explicit base destructor moves the destructor thunk. A destructor declared after another virtual puts its thunk first.
- **An inline `{}` destructor on a base interface** removes the base destructor call (`IRPSysKokeshiBodyManager`, for `RPSportsBodyManager`).
- **A destructor of 0x40 bytes calls no base destructor,** so every base destructor is empty and visible in the header. Do not write it out in a .cpp: units that derive from the class lose their match.
- **Destructors in a create function's unit.** A run of small destructors next to a big create function are usually implicit destructors emitted for the objects it constructs. Defining `X::~X() {}` in that unit matches them for now, but a subclass in another unit that inlines the base destructor needs it inline instead.
- A derived destructor with two `beq` in a row and a call to the grand-base destructor means that the base destructor is inline in its header.
- An extra `beq` in a derived destructor means there is an intermediate class. A vtable stored there identifies it.
- **A local copy of a class whose destructor is defined in the same unit** gets that destructor inlined to nothing. If the copy's address is not taken, its vtable store can disappear too.

### Reading a class from the assembly

- **Find a singleton's class through its create function.** `new(size)` followed by a vtable store tells you the class size and vtable. A destructor in that vtable belongs to that class, not to whatever unit it sits in.
- **Read a destructor's base classes from its shape.** `addic. r3, r3, 0x5c` then a socket destructor is a member object at 0x5C whose implicit destructor was inlined. A plain `addi r3, r3, 0x4` is a second base class. A final `__dt__15RP_DEBUG_STUB_1Fv` call means the first base is `RPBowSceneObject`. The vtable confirms it: `IRPSysHostIOSocket` puts `ListenPropertyEvent` and `GenMessage` at 0xC and 0x10.
- **Check which virtual a vtable slot is.** A call through `lwz r12, 0x44(r3)` uses a vtable stored at 0x44 in the object. For `RPGrpModel`, slot 0x1C is `SetReverseCulling`, not `SetVisible` (which is inline).
- **`u32` and `unsigned int` overloads use different vtable slots.** `RPSndAudioMgr` has `startSound(handle, u32)` and `startSound(handle, unsigned int)`. In `RPBowSequenceStandardUpdateFailedThrow` the original calls slot 0xB8, the `unsigned int` one, so `startSystemSe` takes `unsigned int`. It also checks `mIsDisableFanfare` before it looks up the label, then starts the sound by ID. An `int` argument is ambiguous between the two; a typed variable or constant picks one.
- **The vtable pointer goes to 0x0 even when data members are declared before the first virtual.** A vtable pointer at 0x4 behind a plain member means that a non-polymorphic base holds that member (`RPSportsBuildTimeViewer`). In one of the wipe and 3D text units, declaring members before the first virtual did put it last. The cause of that contradiction is not known.
- **A class whose first base is non-polymorphic and whose polymorphic base sits at 0xC gets its own vtable pointer after the bases,** and a vtable with two (0, 0) headers (8 bytes larger).
- **A vtable split into two symbols can be one class with two polymorphic bases.** A 0x18-byte "vtable" with a `@12@` destructor thunk right after a class's vtable is the second half of that class's own vtable (a base such as `IRPSysHostIOSocket` at 0xC). Check the constructor, or its inlined copies, for "vtable + offset" stores before inventing a separate class (`RPSportsLytBwgGlfScorecard`).

## Data and section order

### Constants of stripped or inlined functions

- **A function that the linker strips still leaves its constants.** This also goes for a member that is always inlined, and for an unused blend. They land in `.sdata2` at the function's own position in the file, and its strings, static tables, weak callees and weak destructors follow the same rule. So a constant that comes too early, is used only late, or belongs to no function points to a missing one, often a small member at the end of the file: MWCC generates its out-of-line copy first. Write it as a plain member, not `inline`: a non-inline function at the end puts its constant first, an inline one does not. A second local copy of a member is another sign. Examples: `SmoothValue_Init` (`RPUtl_801C73B0`), `RPBowSndStripped` in `RPBowSound` (its name and body are guesses). See also the note on float constants in HANDOFF.md.
- A constant used only by an inlined constructor whose stores are overwritten still takes a `.sdata2` slot. It can point to default values in a base or argument struct.

### Constants in `.sdata2` and `.sdata`

- **A file-level constant between two functions' floats means that the unit was built without deferred code generation.** With it, a `GXColor` initializer comes first in `.sdata2`. Use `-pragma "defer_codegen off"` and put the source in address order (`RPBowPlayer`).
- **Repeated constants in one split's `.sdata2` mean several source files.** Where the pool of float constants starts over (0.0 and 1.0 appear again), a new file begins. The old `RPUtlLytBase` split was four files: `RPUtl_801C3250`, `RPUtl_801C3374`, `RPUtlLytBase` and `RPUtlLytFrameBase`.
- **Two `.sdata2` entries with the same value, where the first is not pooled, are a `static const` member.** Define it at the end of the file and use the member name in the expression, not a local copy, or the float registers change (`RPUtlLytFrameCursor::FRAME_AMPLITUDE`).
- **Constants that are loaded instead of folded:** a `static const u16` member or a `const` table size defined at the end of the file (`RPSportsBodyManager::GetFriendClothesStartIndex`), an `extern const` defined there (loaded by name), and a `const char* const` scalar (from `.sdata2`).
- **Include narrowly.** Umbrella headers add constants to `.sdata2`: `RPKernel.h`, `Pack/RPGraphics.h` and `nw4r/g3d.h` add g3d's `cm2hw`, and `egg/gfxe.h` adds `0xD7D7D7D7` (the PostEffectBlur color). Including only the specific headers took one section from 85% to 100% (`RPUtlLytButton`; also `RPSportsUtlModelRigid`).
- Static const objects go ahead of literals in `.sdata2`.
- A file-scope `static const GXColor` goes first in `.sdata2`. An initializer inside the function goes at the function's place.
- A `(GXColor){...}` literal goes to `.sdata2` where its function is generated, also when it is passed directly. Returned by value from an inline function, it gives each use its own constant.
- Literals bound to `const u8&` go to `.sdata`.
- Constants used by one function should be function statics. This also changes how loads are scheduled.
- A `const int` local set from `sizeof` can leave a stray constant object, so use `sizeof` directly.
- Two-entry pointer tables in `.sdata2` may be split in `symbols.txt`.
- A file-scope `static const GXColor` goes first in `.sdata2`. An initializer inside the function goes at the function's place.
- Constants that come too early can belong to a stripped function: remove its `inline` and place it first. Without deferred inlining, the source order gives the order of functions and constants.
- An unused `static` function leaves no constants in `.sdata2`, an unused global one does.

### Strings

- **Literals are pooled in code-generation order, which is reverse source order under `-inline deferred`.** Strings used by the last function in the file come first in the pool, after strings from data initializers.
- **A string literal inside a function marked `inline` is not pooled.** MWCC emits it as a weak `@STRING@<function>` object in `.sdata`, not in `@stringBase0`, and `L""` gives a separate copy per use. If the original reads the string from the pool (`addi rX, rBase, off`), write the literal in the calling function itself, or drop the `inline` keyword: an auto-inlined member defined at the end of the file puts its strings first in the shared pool. In `RPUtlLytFrameCursor::Reset` an inline `Target::Clear()` moved `""` out of the pool and shifted every later string by one byte. Strings in a header's inline functions leak into every file that includes it, so keep such constructors in the .cpp.
- A template member defined outside its class pools its strings with the file. Defined inside, they get separate symbols.
- **Order of assert strings.** Those of different headers come out in reverse include order. Within a header they follow the order of the inlines, even when the assert folds away. They follow the setter order in the class, and setters defined outside the class come first.
- An unused `static const char*` at file scope still puts its string in the pool, and the linker strips the pointer. Making the pointer itself const moved it to `.sdata2` and broke the match.
- An unused static const string table is still emitted and adds its strings, which shifts the string offsets after it. As `static const char* const` it does not shift `.data` offsets; a non-const table does.
- `-pragma "pool_strings off"` with `-sdata2 0` gives unpooled strings in `.rodata`.

### Tables in `.rodata` and `.data`

- **An unused file-scope `const u8` table** stays in `.rodata` ahead of the string pool when it is declared `extern` first (`RPSports_801CCB70`).
- **A file-scope `static const` table comes out in `.rodata` before any function-local const array.** To put the local array first, declare the table `extern const` at the top and define it at the end of the file. Turning a local `const int[]` into a file-scope table made MWCC hoist its copy out of the loop.
- **A local table's `.rodata` object can be one word longer than the array** because of alignment. Declaring `s32 t[10]` for a 9-entry table changed the whole function.
- In `.rodata`, an object is aligned to 8 bytes only if its size is a multiple of 8. A table that lands 4 bytes late may be two objects.
- **MWCC addresses several file-static `.data` arrays through one section-symbol base** (`...data.0`). A function that uses about three or more static arrays does this; with two it uses separate `lis`.
- An unsized `static const u8 X[]` is read with `@ha` and `@l`.

### `.bss`, `.sbss` and static initializers

- Uninitialised statics come out in reverse order, `= 0` ones in order. A static with `= 0` can come first in `.bss`. `.sbss` follows the definition order of the statics.
- A stripped non-static function that uses a static first moves it to the front of `.bss`.
- A `.bss` reached through `...bss.0` keeps objects that nothing refers to.
- `#pragma section RW ".sdata" ".sbss" data_mode = far_abs` puts a variable in `.sbss` with full addressing. `__declspec(section)` needs `#pragma section` first for a section name the compiler does not know.
- **A small function at the end of a unit with a `.ctors` entry is the static initializer.** Define the global with constructor calls (for example a `VEC3` array) and rename the symbol to `__sinit_\<File>_cpp` with `scope:local`. Write the backslash once in `symbols.txt`; shell `sed` easily doubles it.
- **An empty static initializer.** A `.ctors` entry that points to a bare `blr` came from `VEC3 arr[2] = {VEC3(), VEC3()};`, also as an unused `static`. A plain `VEC3 arr[2];` emits no initializer. It links even when the split has no `.bss`.
- A static array of structs with a constructor is filled in `__sinit`, in field order.
- A guard byte plus `addic.`/`beq` on an address is a function-local static with a constructor.

## Linking a unit

The section "Checking a unit before marking it Matching" explains each line of `match.py unit`. These are the causes behind them.

### Names and symbols

- **Renaming a function in source needs the same rename in `symbols.txt`.** objdiff pairs functions by symbol name, so moving a base class's virtual bodies into named members makes them read as lost until `symbols.txt` agrees.
- **Strings of a header inline break the hash when their owning unit is unlinked.** If that unit's labels are plain `lbl_` names (as for `EGG::Frustum::SetFovy`), rename them in `symbols.txt` to `@STRING@<func>` / `@STRING@<func>@0` with `scope:weak` so the weak copies fold. Otherwise `.data` grows.
- Arrays or colours split across several `lbl_` symbols give label-only diffs. Merge the symbols.
- After resizing a symbol, delete the stale `gap_...` line that dtk wrote to `symbols.txt`, or the split fails.
- Zeros at the end of a unit's `.rodata` can be the next unit's 32-byte alignment. Use `align:32` in `splits.txt`.
- **A unit must define the data it owns,** such as a variable in `.sbss` or a table it reads (`gBowPinPos` in `RPBowLytPin`). With `extern` its data does not match when it links.

### Building

- **Unused named parameters are errors** (`-w unused` with `-w err`, error 10182). Leave them unnamed in the definition: `Calc(const T* /* pArg */)`.
- **After adding a source file, rerun `python configure.py`.** Until then ninja has no target for it.
- After marking a unit as matching, run `configure.py` before `--matching`, or the unit is not counted.
- **PowerShell `Copy-Item` keeps the source file's modified time,** so ninja may not rebuild after a copy and you diff a stale object. Use `cp` in bash, or touch the file.
- **Don't write sources with PowerShell 5.1 `Set-Content -Encoding utf8`.** It adds a byte order mark, and MWCC rejects the file through `sjiswrap`.

### What the tools do not tell you

- **`match.py` can say MATCH while the hash fails.** Changing one function's loop shape can make MWCC inline it into another function of the file. Diff every function in the unit again after an edit.
- `match.py diff` does not check string contents. One wrong letter in a pane name ("Menber" is the game's spelling) only showed up in the SHA-1.
- `diff` hides data values, so a reversed table still looks like a match. Check tables by value.
- In `match.py diff`, lines that differ only as `LBL` against a static's name are not real differences. Check `report.json`.
- **`match.py diff` line counts and objdiff scores can disagree.** A rewrite that cut `RPUtlMotionRecorder::Advance` from 44 differing lines to 24 scored lower in objdiff. Check `report.json` before keeping a change.
- **`match.py todo` can report 0 functions left** while `report.json` still shows some below 100%. Trust the report.
- `unit` does not compare the instructions of stripped functions. Use `diff` to count matches.
- `--matching` skips units that are not linked. After a header change, also run `unit` on those that have source.
- `match.py diff` does not refresh `build/.../src/*.o`. Build the object with ninja before comparing raw objects.
- **Pass the full mangled name to `match.py diff` for destructors.** A bare `__dt__` can resolve to another class's weak destructor. For other names `match.py` prefers the exact name, then a mangled name that starts with `<name>__`. It used to take the first substring hit, so `Collide` resolved to `CollideKcl`.

## Still blocked

- **Out-of-line helper calls.** Some Bowling code calls the global out-of-line `nw4r::math::VEC3` constructor and `operator=`. Our compile inlines them, so those functions cannot match yet.
- **Destructors of unnamed classes.** The empty destructors in vtables (for example in `RPBow_80313028` and `RPBowNpcContext`) need real derived classes. An explicit `Base::~Base()` call passes -1 where the compiler-made one passes 0.
- **Index operand order.** `mGroups[mCurrentGroup]` gives `add r5, r3, r0` where the original has `add r5, r0, r3`. Inline getters, pointer math and 2D arrays did not change it.

## Other tools

- **m2c** ([matt-kempster/m2c](https://github.com/matt-kempster/m2c)) is installed for the user's Python with `python -m pip install --user git+https://github.com/matt-kempster/m2c.git`. `match.py m2c` runs it on the unit's assembly with the `ppc-mwcc-c++` target. Pass `--target ppc-mwcc-c` for plain C output, or `--context <header>` to give it types.
- **decomp-permuter** ([simonlindholm/decomp-permuter](https://github.com/simonlindholm/decomp-permuter)) supports PowerPC and ships an `mwcceppc` compile example. It parses C only, so C++ code needs `PERM_IGNORE`/`PERM_PRETEND` wrapping, and its distributed mode does not run on native Windows. It is not set up here. Use `match.py try` with hand-written variants instead.
- **decomp.me** has GameCube and Wii compiler presets, and `tools/decompctx.py` already builds a context file for it. Scratches on decomp.me are public, so only use it for code you are fine sharing.
- **objdiff GUI** (`objdiff` from the same author as `objdiff-cli`) shows a live side-by-side diff that updates on save. `objdiff-cli diff` in this repo is interactive only, which is why `match.py` has its own diff.
