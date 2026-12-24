# Readable code

How to make decompiled code easy to read and to maintain, for people and for language models. The style guide in [contributing.md](contributing.md) still holds: names, prefixes, declaration order and Doxygen syntax. This page says what needs a comment, what may change, and how to prove that the build did not.

## The one rule

The build must stay byte-identical. `build/RSPE01_01/main.dol` keeps its hash, and the report stays at 100% matched and linked. A clean-up that breaks a match is undone, however much nicer it reads.

## What needs a comment

| What | Rule |
| --- | --- |
| Function with a clear name and at most 8 lines | No comment needed. `GetPlayerNum()` explains itself. |
| Longer function | `@brief` that says what it does for the game, in one line. |
| Function whose name says only when it runs (`Calc`, `Update`, `Reset`, `State_Run`) | `@brief`, whatever its length over 2 lines. |
| Parameter or return value that the name does not explain | `@param`, `@return`. Leave them out when they only repeat the name. |
| Body of 60 lines or more | A short comment above each step. |
| Class or struct | `@brief`: what it is and who owns or uses it. |
| Formula, magic number, bit mask, state change | Why, not what. |

Put the comment above the definition in the `.cpp` file. For an inline function, put it above the definition in the header. A function has one comment, in one place: when the header already describes a function that is defined in a `.cpp` file, move the text to the definition. Exception: `egg` and `nw4r` keep the comments where they are.

## Comments must be true

- Read the function and its callers before you write. Describe what the code does, not what the name suggests.
- Say when something is not known: "The use of this value is unknown." Never fill a gap with a likely story.
- Mark a guessed name or purpose with "guess" once, at the declaration.
- Words like "always", "never" and "only" need a check of every value and every caller.
- Do not repeat the code in words, and do not describe the history of the matching.

## Code that looks odd on purpose

Some lines look wrong and are needed for the match. Mark them with `MATCH:` and one or two lines on what breaks, so that nobody simplifies them:

```cpp
// MATCH: The byte is read back through the value pointer. Read through the key,
// the registers change.
random0 = GetKeyHead(pValue0)->random;
```

Keep a list of failed attempts out of the source. The guide [matching.md](matching.md) is the place for a habit of the compiler. Keep the marks `REVIEW` (a guess that a person should check) and `@bug` (a bug of the original game). A `@bug` text says what goes wrong, when the game reaches it, and what the player notices. Keep the mark when the game never reaches the case, and say so.

## Names

- Replace a placeholder (`fn_80123456`, `lbl_...`, `unk1C`) when the code shows what it is: how it is set, where it is read, what it is compared with. Otherwise keep it. A placeholder is better than a wrong name.
- A new function name changes the symbol. Change it in `config/RSPE01_01/symbols.txt` too, in its mangled form, and in every file that uses it. See [symbols.md](symbols.md).
- Constants at file scope are `UPPER_CASE`. Give them a unit in the comment (frames, radians per ball step).
- A function in an `extern "C"` block of a unit without known names is the unit name and a PascalCase verb: `RPBowRemoteIsHoldUp`.
- The unit that defines a function renames it, also in all other units. When the definition is not in your files, report the name.
- When a class is shared, look at how the classes of the other sports name the same thing.
- Prefer an `enum` or a named constant to a repeated magic number, when the build stays the same.

## What may change

| Change | Check |
| --- | --- |
| Comments and layout | `python tools/readability.py comments-only`, then the full build. A new line can move an assertion's line number. |
| Names of locals, members, parameters | Full build |
| Names of functions, classes and globals | Full build, with `symbols.txt` changed |
| Enums and constants for numbers | Full build |
| The form of an expression, the order of declarations, new helpers | Avoid. Only when it is clearly better and the unit still matches. |

## Tools

- `python tools/readability.py report` counts what is left per folder.
- `python tools/readability.py list <path>` prints each finding with its line.
- `python tools/readability.py comments-only --base <rev>` fails when anything but comments and layout changed.
- `python tools/match.py unit <unit>` checks one unit in seconds.

The report finds what is missing. It cannot tell whether a comment is true or useful, so a second reader checks each batch against the code before it lands.
