#include <nw4r/ef.h>
#include <nw4r/math.h>

#include <cmath>

namespace nw4r {
namespace ef {

// All names in this file that the header does not declare are guesses, only
// "createChild" is known.
//
// AnimCurveExecuteU8, AnimCurveExecuteF32 and AnimCurveExecuteRotate and their
// inline helpers follow the form of Nikman800/wiiplay (Wii Play, CC0), which
// has the same library version of this file. Its notes list what was tried:
// docs/NONMATCHING.md there, row nw4r/ef/ef_animcurve.cpp. Texture, createChild
// and Child are ours.
//
// AnimCurveExecuteF32 and AnimCurveExecuteRotate match since round 10: the
// random byte is read back through the value pointer (GetKeyHead), not from
// the key, and an inline returns the value pointer. The notes on these two
// below are older. revvmp/pokemon-rumble-decomp (MIT) and doldecomp/forecast
// (CC0) also read the head of a key through the value pointer.
//
// Not matching yet: AnimCurveExecuteU8. Only the block that sets up the two
// keys differs (pKey0, pKey1, the value and interp pointers
// and the two random flags): registers and the order that follows from them.
//
// Tried on that block here, none kept:
// - The value pointer first and the key from it (pValue1 = pKeys + (idx + 1) *
//   size + 12; pKey1 = pValue1 - 12), the same for the first key through the
//   interp or the value pointer, in about 700 statement orders. Best: U8 8
//   masked and 22 in all, Rotate 14 and 16, F32 unchanged. In Rotate all named
//   registers are right then, but the temporaries of isRandom0 take r6
//   (original r3 and r9), so pValue0 comes late.
// - idx + 1 in a local, pInterp from pValue0, the second flag read through
//   pValue1, const on the parameters of the helpers (match.py flips).
// The key table of CalcLoopSection has to be a pointer to const: the plain
// pointer changes 200 lines in each of the three functions.
//
// Round of 2026-12-24 (lines that differ with registers masked / in all: U8
// 12 / 24, Rotate 8 / 20, F32 12 / 48):
// - What the original needs, read from its registers: the add of pKey0 comes
//   before the multiply of the second key, and pValue0, pValue1 and pInterp
//   are computed early, so they take their registers before the temporaries of
//   the two flags (pKey1 and pValue1 share one register in all three).
// - Diagnostic only: one more instruction between the load of random0 and
//   isRandom0 (`(random0 & 0x7F) != 0`, or an s8 random0 tested with `& 0xFF`)
//   gives that order (U8: 1 line masked, plus the extra instruction). No form
//   without an extra instruction did it: copies, getters, casts, the types
//   int, u32 and u16, reading the byte twice, reading it through the struct.
// - Kept: Rotate sets up the first key completely before the second (the
//   first pick is right then). The same order gives U8 8 / 26 and nothing in
//   F32. Kept: GetKeyValues in F32 only (Rotate gets 10 / 26 with it).
// - No gain: one variable for both keys, or for the key and its values
//   (`p += 12`, also through a reference helper); the variables of the exact
//   path reused; index loops in Rotate; the statement of t moved through the
//   block; a getter for each of the nine values (all 511 sets); 108 statement
//   orders per function with the first key first.
// - F32 only, exact and lo of FindKeySection in swapped registers: `const
//   bool`, the call inside the if, an int, the place of the declaration of
//   exact in the function: all the same code. The helper with lo declared
//   first fixes F32 and breaks U8 and Rotate (Wii Play's notes), so F32 has
//   its own copy, FindKeySectionF32 (56 lines less in F32).
// - Looked for a form whose extra operation is folded away before the final
//   code. None found. The type of the field (a bit-field of 8 bits, bool,
//   char, s8, a one-byte struct, an array of two), the test (`!= false`, a
//   cast to bool, inlines that return bool or int, an inline that compares
//   two u8), a mask of 0xFF kept in a u8 local, a pointer or a reference to
//   the flag, a named local for the offset of a key or for idx + 1, and one
//   temporary used for both keys: the same code, or one more instruction.
//   The two flags are in two keys and the original loads each with lbz, so
//   one u16 load for both does not fit.
//
// Round 7, with tools/mwcc_trace.py (U8 12 / 24, Rotate 8 / 20, F32 12 / 14):
// - No renumbering gives the original's registers. In the traced graph of F32
//   pKey1 interferes with the neg temporary of isRandom0, and the original
//   keeps both in r9. So the instructions are in another order BEFORE
//   colouring: the original has neg, or, add (pKey1), srwi., lbz (random1),
//   ours has neg, add, or, lbz, srwi. in the pcode.
// - The code generator's order (`#pragma scheduling off`) is the source
//   order: both keys, the three pointers, the two loads, the two tests. The
//   scheduling pass before colouring makes the order above from it, so the
//   difference is made there, from the same instructions. What it needs is
//   timing: in F32 the chain of the second key (mullw, add, lbz) one step
//   later against the chain of the first flag, in U8 one step EARLIER (ours
//   has neg, or, add, srwi., lbz there and the original neg, add, lbz, or,
//   srwi.). One source change for all three is therefore unlikely.
// - The pass counts instructions that are gone in the final code: the copy
//   that GetKeyValues leaves (`mr pValue0, temp`) takes a place in F32. An
//   identity inline around the keys, the flags or pInterp leaves no copy
//   (the front end removes it), and int, u32, u16 or casts for random0 leave
//   no extension: the pcode is the same instruction for instruction.
// - The scheduler trace (`mwcc_trace.py --sched --run before`) shows the pick
//   that decides. It is timing in all three, never the incoming order:
//   F32, cycle 16: the add of pKey1 and the `or` of isRandom0 are both ready.
//   The add is first in program order and two instructions wait for it alone
//   (the load of random1, pValue1), so the `or` cannot beat it in any source
//   order. The `or` was ready in cycle 14, but held: the second multiply
//   keeps one integer unit for cycles 10 to 14, and then an instruction that
//   depends on the one of the cycle before has to wait. Cycle 15 is empty (six
//   instructions in flight behind the multiply). The original needs the add
//   not ready before cycle 17.
//   U8, cycle 29: neg beats the addi of pInterp, and `or` goes in cycle 31,
//   two cycles before the add of pKey1 (the multiply ends in 32). The
//   original has the addi first and the `or` after the add and the load.
//   Rotate, cycles 8 to 15: the addi of pValue0 loses every pick to the flag
//   chains. The original takes it right after the load of random0.
// - One extra instruction as a probe at each place of the chains (not a
//   form to keep): F32 gets the original's order with it between the second
//   multiply and its add (5 masked), U8 with it between the load of random0
//   and neg (7 masked), Rotate with none (best 9). So no single hidden
//   instruction explains all three.
// - No natural form leaves a copy between the multiply and the add: inlines
//   that return the offset or the key, `idx++`, a helper that adds the offset
//   to its parameter, `pKey1 = pKeys; pKey1 += ...`, an offset built in two
//   steps: the front end gives the same pcode each time.
//
// Round 8 (lines that differ with registers masked / in all: U8 6 / 10,
// Rotate 8 / 20, F32 12 / 14):
// - Kept in U8: no key pointers. Each value is read from the whole expression
//   `pKeys + idx * keySize`, the value pointer before the random byte. The
//   exact path matches with it. In F32 (at best 10 / 20) and Rotate (at best
//   12 / 16) the same text is no clear gain, so they keep the pointers.
// - False lead: `isRandom0 = random0` with an integer flag gives U8 4 lines,
//   but only because neg, or and srwi. of the first flag are gone (1325 lines
//   of code, the original has 1327). The original makes both flags with
//   `!= 0`. The random byte itself as the flag of both keys is 5 lines short
//   in all three functions.
// - A model of the scheduler and of the colouring, searched over the source
//   orders of the block and over copies (`mr`) that are gone in the final
//   code. It gives the original's block for U8 with one copy, of random0
//   right after its load; for Rotate with two (the address of the first key
//   and pValue1); for F32 only with four (pValue0, pValue1, isRandom0 and the
//   second multiply). In all of these the first key is complete before the
//   second. No set of copies that was searched fits all three.
// - No form found that leaves the copy of random0. An inline that returns a
//   value pointer does leave one for pValue0 and pValue1. None for the byte:
//   getters, output parameters, one variable for both keys or shared with the
//   exact path, s8, bool or a reference for the flag, local arrays of keys,
//   indices or bytes, a loop over the two keys.
//
// Round 9 (no change to the code):
// - Two forms of one value (int and u32 operands, a const and a plain pointer)
//   leave no copy in this block: see "An extra or missing move" in
//   docs/matching.md. An int or const int& local for the random byte and an
//   inline for the value pointers, in six statement orders, with and without
//   key pointers (288 forms per function): no gain.
// - Better targets from the model, which now also lets pValue1 or pInterp
//   share the register of its key (the code generator does that when the
//   pointer is one expression). U8: a load from the first key right after its
//   address, with a result that is not used, is enough too. Rotate: one copy
//   of `time - prevFrame`, with pInterp in the register of the first key. F32:
//   two copies, of pValue0 and of the second multiply, with pValue1 in the
//   register of the second key. No form is known that leaves the load, the
//   copy of the difference or the copy of the multiply.
// - U8 has the order of the original without any copy when the first key is
//   complete before the second. Then only two registers differ: the address of
//   the first key would have to be numbered after the neg of its own flag.
//   Replayed with tools/mwcc_sim.py: that number alone gives the registers of
//   the original (the second multiply and the second address have to be plain
//   temporaries after it). 39 traced forms (locals and changed parameters in
//   inlines, key classes, output parameters, flag inlines, references, local
//   arrays, u32 operands): the address always gets its number before the neg,
//   because the flag is read through it.
// - Rotate: 25 traced forms of t (helpers with a local, with a changed parameter, with
//   const references, output parameters, time changed in place) never leave
//   a copy of `time - prevFrame`, also with pInterp made from the first key's
//   address in place.

// Flags in the third byte of a key
enum KeyRandomFlag {
    KEY_RANDOM_TABLE = (1 << 1), // Take the value from the random table
};

// Every key starts with this, the values follow
struct AnimCurveKeyHead {
    u16 frame;     // at 0x0
    u8 random;     // at 0x2
    u8 PADDING_0x3; // at 0x3
    u8 interp[8];  // at 0x4
};

struct AnimCurveRotateKey {
    AnimCurveKeyHead head; // at 0x0
    f32 values[3];         // at 0xC
};

struct AnimCurveRotateRange {
    struct Value {
        f32 base;  // at 0x0
        f32 range; // at 0x4
    };

    Value values[3]; // at 0x0
    u8 mirror;       // at 0x18
};

struct AnimCurveTextureValue {
    u8 wrap;        // at 0x0
    u8 reverse;     // at 0x1
    u16 name;       // at 0x2
};

struct AnimCurveTextureRange {
    AnimCurveTextureValue value; // at 0x0
    u8 reverseRandom;            // at 0x4
};

struct AnimCurveTextureKey {
    AnimCurveKeyHead head;       // at 0x0
    AnimCurveTextureValue value; // at 0xC
};

struct AnimCurveChildValue {
    EmitterInheritSetting setting; // at 0x0
    u16 name;                      // at 0x8
};

struct AnimCurveChildKey {
    AnimCurveKeyHead head;     // at 0x0
    AnimCurveChildValue value; // at 0xC
};

enum InterpType {
    INTERP_LINEAR,
    INTERP_SMOOTH,
    INTERP_STEP,
};

static inline u16 GetKeyFrame(u8* pKeys, int idx, int stride) {
    return reinterpret_cast<AnimCurveKeyHead*>(pKeys + idx * stride)->frame;
}

// Time of a looping curve stretched over the particle life
static inline f32 CalcFittingLoopFrame(AnimCurveHeader* pHeader, u8 flag,
                                      u32 tick, u32 lastTick, u32& rLoop) {
    f32 scale = pHeader->loopCount *
                (static_cast<f32>(static_cast<int>((pHeader->frameLength - 1))) / lastTick);

    u32 loop = tick * scale / static_cast<int>((pHeader->frameLength - 1));
    rLoop = loop;

    f32 time = tick * scale - loop * (pHeader->frameLength - 1);

    if (!(flag & AnimCurveHeader::PROC_FLAG_TURN)) {
        return time;
    }

    if (loop % 2 == 0) {
        return time;
    }

    return static_cast<f32>(static_cast<int>((pHeader->frameLength - 1))) - time;
}

// Converts the particle tick to a frame of the curve (loop, turn and fitting
// modes)
static inline f32 CalcFrame(AnimCurveHeader* pHeader, u32 tick, u32 life,
                           u16& rFrame, u32& rLoop) {
    u16 frameLength = pHeader->frameLength;
    rLoop = 0;
    f32 time;
    // Last tick of the particle life
    u32 lastTick;

    if (frameLength <= 1) {
        time = 0.0f;
        rLoop = tick;
        rFrame = 0;
    } else {
        u8 flag = pHeader->processFlag;

        if (!(flag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
            pHeader->loopCount <= 1) {

            if (!(flag & AnimCurveHeader::PROC_FLAG_FITTING)) {
                rFrame = tick;
                if (tick >= frameLength - 1) {
                    rFrame = frameLength - 1;
                }
                time = rFrame;
            } else {
                time = tick * (static_cast<f32>(frameLength - 1) / (life - 1));

                if (time > static_cast<f32>(frameLength - 1)) {
                    time = static_cast<f32>(frameLength - 1);
                }

                rFrame = time;
            }
        } else if (!(flag & AnimCurveHeader::PROC_FLAG_FITTING)) {
            rLoop = tick / (frameLength - 1);

            if (!(flag & AnimCurveHeader::PROC_FLAG_TURN)) {
                if (!(flag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                    rLoop >= pHeader->loopCount) {
                    rFrame = (frameLength - 1);
                    rLoop = static_cast<u8>(pHeader->loopCount - 1);
                } else {
                    rFrame = tick - rLoop * (frameLength - 1);
                }
            } else {
                if (!(flag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                    rLoop >= pHeader->loopCount) {
                    if (pHeader->loopCount % 2 == 0) {
                        rFrame = 0;
                    } else {
                        rFrame = (frameLength - 1);
                    }
                    rLoop = static_cast<u8>(pHeader->loopCount - 1);
                } else if (rLoop % 2 == 0) {
                    rFrame = tick - rLoop * (frameLength - 1);
                } else {
                    rFrame = (frameLength - 1) * (rLoop + 1) - tick;
                }
            }

            time = rFrame;
        } else {
            lastTick = life - 1;
            if (tick >= lastTick) {
                if (!(flag & AnimCurveHeader::PROC_FLAG_TURN) ||
                    pHeader->loopCount % 2 != 0) {
                    rFrame = static_cast<u8>(frameLength - 1);
                } else {
                    rFrame = 0;
                }

                time = rFrame;
                rLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else {
                time = CalcFittingLoopFrame(pHeader, flag, tick, lastTick, rLoop);
                rFrame = time;
            }
        }
    }

    return time;
}

static inline f32 CalcFrameInt(u8* pCmdList, u32 tick, u32 life, u16* pFrame,
                               u32* pLoop, bool* pTurned) {
    AnimCurveHeader* pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);

    if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
        pHeader->loopCount <= 1) {

        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_FITTING)) {
            if (tick >= pHeader->frameLength) {
                *pFrame = pHeader->frameLength;
            } else {
                *pFrame = tick;
            }
        } else {
            *pFrame = pHeader->frameLength * tick / life;
        }
    } else if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_FITTING)) {
        if (pHeader->frameLength <= 1 ||
            !(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN)) {

            *pLoop = tick / pHeader->frameLength;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                *pLoop >= pHeader->loopCount) {

                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
                *pFrame = pHeader->frameLength;
            } else {
                *pFrame = tick - *pLoop * pHeader->frameLength;
            }
        } else {
            *pLoop = tick / (pHeader->frameLength - 1);

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                *pLoop >= pHeader->loopCount) {

                if (pHeader->loopCount % 2 == 0) {
                    if (*pLoop == pHeader->loopCount &&
                        tick - *pLoop * (pHeader->frameLength - 1) == 0) {
                        *pTurned = true;
                    }

                    *pFrame = 0;
                } else {
                    *pFrame = static_cast<u8>(pHeader->frameLength - 1);
                }

                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else if (*pLoop % 2 == 0) {
                *pFrame = tick - *pLoop * (pHeader->frameLength - 1);
            } else {
                *pFrame = (pHeader->frameLength - 1) -
                          (tick - *pLoop * (pHeader->frameLength - 1));
            }
        }
    } else {
        if (tick >= life) {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) ||
                pHeader->loopCount % 2 != 0) {
                *pFrame = pHeader->frameLength;
            } else {
                *pFrame = 0;
            }

            *pLoop = static_cast<u8>(pHeader->loopCount - 1);
        } else if (pHeader->frameLength <= 1 ||
                   !(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN)) {

            f32 speed = static_cast<f32>(pHeader->loopCount) *
                        (static_cast<f32>(pHeader->frameLength) /
                         static_cast<f32>(life));
            u32 loop = static_cast<f32>(tick) * speed /
                       static_cast<f32>(pHeader->frameLength);
            *pLoop = loop;
            *pFrame = static_cast<f32>(tick) * speed -
                      static_cast<f32>(loop * pHeader->frameLength);
        } else {
            f32 speed = (1.0f + static_cast<f32>(pHeader->frameLength - 1) *
                                    static_cast<f32>(pHeader->loopCount)) /
                        static_cast<f32>(life);

            u32 total = static_cast<f32>(tick) * speed;

            *pLoop = total / (pHeader->frameLength - 1);

            if (*pLoop >= pHeader->loopCount) {
                if (pHeader->loopCount % 2 == 0) {
                    if (tick == life - 1) {
                        *pTurned = true;
                    }

                    *pFrame = 0;
                } else {
                    *pFrame = static_cast<u8>(pHeader->frameLength - 1);
                }

                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else if (*pLoop % 2 == 0) {
                *pFrame = total - *pLoop * (pHeader->frameLength - 1);
            } else {
                *pFrame = (pHeader->frameLength - 1) * (*pLoop + 1) - total;
            }
        }
    }

    return *pFrame;
}

// The linker strips the next two functions: nothing in the original calls them.
// They have to exist because .sdata2 starts with the constants of CalcFrame and
// CalcFrameInt. Names and bodies are guesses.
f32 GetFrame(AnimCurveHeader* pHeader, u32 tick, u32 life) {
    u16 iframe;
    u32 loop;
    return CalcFrame(pHeader, tick, life, iframe, loop);
}

f32 GetFrameInt(u8* pCmdList, u32 tick, u32 life) {
    u16 iframe;
    u32 loop;
    bool turned;
    return CalcFrameInt(pCmdList, tick, life, &iframe, &loop, &turned);
}

static inline int FindKey(AnimCurveKey* pKeyTable, u8* pKeys, int stride,
                          int frame, bool first) {
    int hi = pKeyTable->count - 1;
    int lo = 0;
    int mid = hi / 2;

    int midFrame = GetKeyFrame(pKeys, 0, stride);
    if (frame < midFrame || (frame == midFrame && first)) {
        return 0;
    }

    midFrame = GetKeyFrame(pKeys, hi, stride);
    if (midFrame < frame || (frame == midFrame && !first)) {
        return hi;
    }

    midFrame = GetKeyFrame(pKeys, mid, stride);

    while (lo < mid) {
        if (frame == midFrame) {
            if (first) {
                hi = mid;
            } else {
                lo = mid;
            }
        } else {
            if (midFrame < frame) {
                lo = mid;
            }
            if (midFrame >= frame) {
                hi = mid;
            }
        }

        mid = (lo + hi) / 2;
        midFrame = GetKeyFrame(pKeys, mid, stride);
    }

    return lo;
}

// Turning curves play the keys backwards on odd loops, so the random seed of
// the key on the far side belongs to the neighbouring loop.
static inline void CalcLoopSection(AnimCurveHeader* pHeader,
                                   const AnimCurveKey* pKeyTbl, int idx,
                                   u32 loop, u32& rLoop0, u32& rLoop1) {
    u8 flag = pHeader->processFlag;

    if (flag & AnimCurveHeader::PROC_FLAG_TURN) {
        if ((flag & AnimCurveHeader::PROC_FLAG_INFLOOP) ||
            pHeader->loopCount > 1) {

            if (!(loop & 1) && idx + 1 >= pKeyTbl->count - 1) {
                if ((flag & AnimCurveHeader::PROC_FLAG_INFLOOP) ||
                    loop < pHeader->loopCount - 1) {
                    rLoop1 = loop + 1;
                }
            }

            if ((loop & 1) && idx == 0 && loop != 0) {
                rLoop0 = loop + 1;
            }
        }
    }
}

static inline bool FindKeySection(AnimCurveKey* pKeyTbl, u8* pKeys, int keySize,
                                   int frame,
                             f32 time, int& rIdx, u16& rPrevFrame,
                             u16& rNextFrame) {
    bool exact;
    int lo;
    int hi;
    int mid;

    lo = 0;
    hi = pKeyTbl->count - 1;
    mid = hi / 2;

    exact =
        std::fabs(static_cast<f32>(frame) - time) < NW4R_MATH_FLT_EPSILON;

    rPrevFrame = GetKeyFrame(pKeys, 0, keySize);

    if (frame < GetKeyFrame(pKeys, 0, keySize)) {
        rIdx = 0;
        return true;
    }

    if (frame == GetKeyFrame(pKeys, 0, keySize)) {
        rIdx = 0;

        if (hi == 0) {
            return true;
        }

        if (!exact) {
            rNextFrame = GetKeyFrame(pKeys, 1, keySize);
        }
        return exact;
    }

    rNextFrame = GetKeyFrame(pKeys, hi, keySize);
    if (rNextFrame <= frame) {
        rIdx = hi;
        return true;
    }

    int midFrame = GetKeyFrame(pKeys, mid, keySize);

    while (lo < mid) {
        if (frame == midFrame) {
            rIdx = mid;

            if (!exact) {
                rPrevFrame = midFrame;
                rNextFrame = GetKeyFrame(pKeys, mid + 1, keySize);
            }
            return exact;
        }

        if (midFrame < frame) {
            lo = mid;
            rPrevFrame = midFrame;
        } else {
            hi = mid;
            rNextFrame = midFrame;
        }

        mid = (lo + hi) / 2;
        midFrame = GetKeyFrame(pKeys, mid, keySize);
    }

    rIdx = lo;
    return false;
}

static inline u32 NextRandom(u32 rnd) {
    return rnd * 0x343FD + 0x269EC3;
}

// Random seed of a key, folded byte by byte
static inline u32 CalcSeed(u16 seed, AnimCurveHeader* pHeader, u32 loop,
                                 u32 rangeIdx) {
    union {
        u32 value;
        u8 bytes[4];
    } rndSeed;

    rndSeed.value = seed * 0x3F81F635 + pHeader->randomSeed * 0x30A74193 +
                    rangeIdx * 0x371097E7 + loop * 0x7B929 + 0x4BF53;

    rndSeed.bytes[2] ^= rndSeed.bytes[3];
    rndSeed.bytes[1] ^= rndSeed.bytes[2];
    rndSeed.bytes[0] ^= rndSeed.bytes[1];

    return rndSeed.value;
}

static inline u8* GetRandomRange(AnimCurveHeader* pHeader,
                                   AnimCurveRandom* pRangeTbl,
                                   AnimCurveRandomTable* pRandomTbl,
                                   int rangeSize, u8 random, int rangeIdx,
                                   u32 loop, u16 seed, u32& rRnd) {
    u32 rnd = CalcSeed(seed, pHeader, loop, rangeIdx);
    u8* pRange;

    if (!(random & KEY_RANDOM_TABLE)) {
        pRange = pRangeTbl->datas + rangeIdx * rangeSize;
    } else {
        pRange = pRandomTbl->datas + (rnd >> 16) % pRandomTbl->count * rangeSize;
        rnd = NextRandom(rnd);
    }

    rRnd = rnd;
    return pRange;
}

// Base plus width scaled by a signed random in [-1, 1). The caller clamps the
// sum and advances the range.
static inline int RandomValueU8(const u8* pRange, u32 rnd) {
    return pRange[0] + pRange[1] * static_cast<s16>(rnd >> 16) / 32768;
}

// Next random value, unless the components share one
static inline void UpdateRandomU8(AnimCurveHeader* pHeader, u32& rRnd) {
    if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
        rRnd = NextRandom(rRnd);
    }
}

// REVIEW: the type by const reference gives the registers of the original, by
// value does not. The real form is not known.
static inline u8 InterpolateU8(const u8& interp, u32 t, u8 v0, u8 v1) {
    switch (interp & 3) {
    case INTERP_LINEAR: {
        return v0 + ((t * (v1 - v0)) >> 16);
    }
    case INTERP_SMOOTH: {
        f32 ft = t / 65536.0f;

        if (interp == 1) {
            return v0 + ft * (ft * ((3.0f - 2.0f * ft) * (v1 - v0)));
        }

        f32 easeOut;
        f32 easeIn;
        if ((interp >> 2 & 1) == 0) {
            easeIn = 0.0f;
        } else {
            easeIn = 1.5f;
        }
        if ((interp >> 3 & 1) == 0) {
            easeOut = 0.0f;
        } else {
            easeOut = 1.5f;
        }

        f32 value =
            v0 + ft * (v1 - v0) *
                     (easeOut + (ft * (ft * (easeOut + easeIn - 2.0f)) +
                                 ft * (3.0f + (-2.0f * easeOut - easeIn))));

        if (value < 0.0f) {
            return 0;
        } else if (value > 255.0f) {
            return 255;
        } else {
            return value;
        }
    }
    case INTERP_STEP: {
        return v0;
    }
    default: {
        return 0;
    }
    }
}

void AnimCurveExecuteU8(u8* pCmdList, u8* pTarget, u32 tick, u16 seed,
                        u32 life) {
    bool exact;
    u8 enable;
    bool isRandom1;
    u32 loop1;
    u16 rangeIdx0;
    u16 rangeIdx1;
    u8* pKeys;
    bool isRandom0;
    AnimCurveRandom* pRangeTbl;
    int keySize;
    f32 time;
    AnimCurveHeader* pHeader;
    AnimCurveKey* pKeyTbl;
    AnimCurveRandomTable* pRandomTbl;
    u8* pValue0;
    u32 t;
    int num;
    u8* pValue1;
    u16 frame;
    u32 loop;
    int idx;
    u16 nextFrame;
    u8 mask;
    u8* pInterp;
    u16 prevFrame;
    pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);
    enable = pHeader->kindEnable;

    num = 8;
    for (mask = 0x80; mask != 0; mask >>= 1) {
        if (enable & mask) {
            break;
        }
        num--;
    }

    if (num == 0) {
        return;
    }

    keySize = (num + 13) & ~1;

    pKeyTbl =
        reinterpret_cast<AnimCurveKey*>(pCmdList + sizeof(AnimCurveHeader));
    pRangeTbl = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTbl) + pHeader->keyTable);
    pRandomTbl = reinterpret_cast<AnimCurveRandomTable*>(
        reinterpret_cast<u8*>(pRangeTbl) + pHeader->rangeTable);
    // REVIEW: a const reference gives the registers of the original, a plain
    // int does not. The real form is not known.
    const int& rangeSize = num * 2;

    time = CalcFrame(pHeader, tick, life, frame, loop);

    pKeys = pKeyTbl->datas;
    exact = FindKeySection(pKeyTbl, pKeys, keySize, frame, time, idx,
                                 prevFrame, nextFrame);

    if (exact) {
        u8* pValue = pKeys + idx * keySize + 12;
        u8 random = (pKeys + idx * keySize)[2];

        if (random == 0) {
            for (; mask != 0; mask >>= 1) {
                if (enable & mask) {
                    *pTarget = *pValue++;
                }
                pTarget++;
            }
        } else {
            u32 rnd;
            u8* pRange = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                          rangeSize, random,
                                          *reinterpret_cast<u16*>(pValue),
                                          loop, seed, rnd);

            for (; mask != 0; mask >>= 1) {
                if (enable & mask) {
                    int value = RandomValueU8(pRange, rnd);
                    pRange += 2;
                    if (value < 0) {
                        value = 0;
                    }
                    if (value > 255) {
                        value = 255;
                    }
                    UpdateRandomU8(pHeader, rnd);
                    *pTarget = value;
                }
                pTarget++;
            }
        }
        return;
    }

    loop1 = loop;
    CalcLoopSection(pHeader, pKeyTbl, idx, loop, loop, loop1);

    t = static_cast<u32>(65536.0f * (time - prevFrame)) /
            (nextFrame - prevFrame);

    pValue0 = pKeys + idx * keySize + 12;
    pInterp = pKeys + idx * keySize + 4;
    pValue1 = pKeys + (idx + 1) * keySize + 12;
    isRandom0 = (pKeys + idx * keySize)[2] != 0;
    isRandom1 = (pKeys + (idx + 1) * keySize)[2] != 0;

    if (!isRandom0 && !isRandom1) {
        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                u8 v0;
                u8 v1;
                v1 = *pValue1;
                v0 = *pValue0;
                if (v0 == v1) {
                    *pTarget = v0;
                } else {
                    *pTarget = InterpolateU8(*pInterp, t, v0, v1);
                }
                pValue0++;
                pValue1++;
            }
            pInterp++;
            pTarget++;
        }
    } else if (isRandom0 && !isRandom1) {
        u16 rangeIdx = *reinterpret_cast<u16*>(pValue0);
        u32 rnd;
        u8* pRange = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                      rangeSize, (pKeys + idx * keySize)[2],
                                      rangeIdx, loop,
                                      seed, rnd);

        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                int v0 = RandomValueU8(pRange, rnd);
                pRange += 2;
                if (v0 < 0) {
                    v0 = 0;
                }
                if (v0 > 255) {
                    v0 = 255;
                }
                UpdateRandomU8(pHeader, rnd);
                *pTarget = InterpolateU8(*pInterp, t, v0, *pValue1);
                pValue1++;
            }
            pInterp++;
            pTarget++;
        }
    } else if (!isRandom0 && isRandom1) {
        u32 rnd;
        u8* pRange = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                      rangeSize, (pKeys + (idx + 1) * keySize)[2],
                                      *reinterpret_cast<u16*>(pValue1), loop1,
                                      seed, rnd);

        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                int v1 = RandomValueU8(pRange, rnd);
                pRange += 2;
                if (v1 < 0) {
                    v1 = 0;
                }
                if (v1 > 255) {
                    v1 = 255;
                }
                UpdateRandomU8(pHeader, rnd);
                *pTarget = InterpolateU8(*pInterp, t, *pValue0, v1);
                pValue0++;
            }
            pInterp++;
            pTarget++;
        }
    } else {
        u32 rnd0;
        rangeIdx0 = *reinterpret_cast<u16*>(pValue0);
        u8* pRange0 = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                       rangeSize, (pKeys + idx * keySize)[2],
                                       rangeIdx0, loop,
                                       seed, rnd0);
        u32 rnd1;
        rangeIdx1 = *reinterpret_cast<u16*>(pValue1);
        u8* pRange1 = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                       rangeSize, (pKeys + (idx + 1) * keySize)[2],
                                       rangeIdx1, loop1,
                                       seed, rnd1);

        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                int v0 = RandomValueU8(pRange0, rnd0);
                pRange0 += 2;
                if (v0 < 0) {
                    v0 = 0;
                }
                if (v0 > 255) {
                    v0 = 255;
                }
                UpdateRandomU8(pHeader, rnd0);
                int v1 = RandomValueU8(pRange1, rnd1);
                pRange1 += 2;
                if (v1 < 0) {
                    v1 = 0;
                }
                if (v1 > 255) {
                    v1 = 255;
                }
                UpdateRandomU8(pHeader, rnd1);
                *pTarget = InterpolateU8(*pInterp, t, v0, v1);
            }
            pInterp++;
            pTarget++;
        }
    }
}

// Random value in [base, base + width * 0xFFFF]
static inline f32 CalcRandomValue(f32 base, f32 width, u32 rnd) {
    return base + width * (rnd >> 16);
}

// The random value of one component's range (base, width)
static inline f32 RandomValueF32(const f32* pRange, u32 rnd) {
    return CalcRandomValue(pRange[0], pRange[1], rnd);
}

static inline f32 CalcRandomF32(AnimCurveHeader* pHeader, f32*& rpRange,
                                u32& rRnd) {
    f32 value = CalcRandomValue(rpRange[0], rpRange[1], rRnd);
    rpRange += 2;

    if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
        rRnd = NextRandom(rRnd);
    }

    return value;
}

static inline f32 InterpolateF32(u8 interp, f32 t, f32 v0, f32 v1) {
    switch (interp & 3) {
    case INTERP_LINEAR: {
        return v0 + t * (v1 - v0);
    }
    case INTERP_SMOOTH: {
        if (interp == 1) {
            return v0 + t * (t * ((3.0f - 2.0f * t) * (v1 - v0)));
        }

        f32 easeOut;
        f32 easeIn;
        if ((interp >> 2 & 1) == 0) {
            easeIn = 0.0f;
        } else {
            easeIn = 1.5f;
        }
        if ((interp >> 3 & 1) == 0) {
            easeOut = 0.0f;
        } else {
            easeOut = 1.5f;
        }

        return v0 + t * (v1 - v0) *
                        (easeOut + (t * (t * (easeOut + easeIn - 2.0f)) +
                                    t * (3.0f + (-2.0f * easeOut - easeIn))));
    }
    case INTERP_STEP: {
        return v0;
    }
    default: {
        return 0.0f;
    }
    }
}

// FindKeySection with lo declared before exact.
// REVIEW: a guess. AnimCurveExecuteF32 keeps exact in r22 and lo in r28, the
// other two functions the other way round. Only the order of these two
// declarations gives that, so the original most likely wrote the search out
// in each function, with the locals in another order here.
static inline bool FindKeySectionF32(AnimCurveKey* pKeyTbl, u8* pKeys, int keySize,
                                   int frame,
                             f32 time, int& rIdx, u16& rPrevFrame,
                             u16& rNextFrame) {
    int lo;
    bool exact;
    int hi;
    int mid;

    lo = 0;
    hi = pKeyTbl->count - 1;
    mid = hi / 2;

    exact =
        std::fabs(static_cast<f32>(frame) - time) < NW4R_MATH_FLT_EPSILON;

    rPrevFrame = GetKeyFrame(pKeys, 0, keySize);

    if (frame < GetKeyFrame(pKeys, 0, keySize)) {
        rIdx = 0;
        return true;
    }

    if (frame == GetKeyFrame(pKeys, 0, keySize)) {
        rIdx = 0;

        if (hi == 0) {
            return true;
        }

        if (!exact) {
            rNextFrame = GetKeyFrame(pKeys, 1, keySize);
        }
        return exact;
    }

    rNextFrame = GetKeyFrame(pKeys, hi, keySize);
    if (rNextFrame <= frame) {
        rIdx = hi;
        return true;
    }

    int midFrame = GetKeyFrame(pKeys, mid, keySize);

    while (lo < mid) {
        if (frame == midFrame) {
            rIdx = mid;

            if (!exact) {
                rPrevFrame = midFrame;
                rNextFrame = GetKeyFrame(pKeys, mid + 1, keySize);
            }
            return exact;
        }

        if (midFrame < frame) {
            lo = mid;
            rPrevFrame = midFrame;
        } else {
            hi = mid;
            rNextFrame = midFrame;
        }

        mid = (lo + hi) / 2;
        midFrame = GetKeyFrame(pKeys, mid, keySize);
    }

    rIdx = lo;
    return false;
}

// The values of a key of floats
static inline f32* GetKeyValues(u8* pKeys, int idx, int keySize) {
    return reinterpret_cast<f32*>(pKeys + idx * keySize +
                                  sizeof(AnimCurveKeyHead));
}

// The head of the key that the values belong to
static inline AnimCurveKeyHead* GetKeyHead(f32* pValue) {
    return reinterpret_cast<AnimCurveKeyHead*>(pValue) - 1;
}

void AnimCurveExecuteF32(u8* pCmdList, f32* pTarget, u32 tick, u16 seed,
                         u32 life) {
    u8 enable;
    AnimCurveKey* pKeyTbl;
    f32 time;
    int num;
    AnimCurveRandom* pRangeTbl;
    bool exact;
    AnimCurveRandomTable* pRandomTbl;
    u32 loop;
    u8 random0;
    u16 frame;
    AnimCurveHeader* pHeader;
    u16 nextFrame;
    u8 random1;
    u32 loop1;
    bool isRandom1;
    f32* pValue0;
    f32 v0;
    f32 v1;
    f32 t;
    f32* pValue1;
    bool isRandom0;
    u8* pInterp;
    u8* pKeys;
    int keySize;
    int idx;
    u16 prevFrame;
    u16 rangeIdx;
    u16 rangeIdx0;
    u16 rangeIdx1;
    u32 rnd0;
    f32* pRange0;
    u32 rnd1;
    f32* pRange1;
    u8 mask;
    pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);

    pKeyTbl =
        reinterpret_cast<AnimCurveKey*>(pCmdList + sizeof(AnimCurveHeader));
    pRangeTbl = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTbl) + pHeader->keyTable);
    pRandomTbl = reinterpret_cast<AnimCurveRandomTable*>(
        reinterpret_cast<u8*>(pRangeTbl) + pHeader->rangeTable);

    enable = pHeader->kindEnable;

    time = CalcFrame(pHeader, tick, life, frame, loop);

    num = 8;
    for (mask = 0x80; mask != 0; mask >>= 1) {
        if (enable & mask) {
            break;
        }
        num--;
    }

    if (num == 0) {
        return;
    }

    keySize = num * 4 + 12;
    int rangeSize = num * 8;

    pKeys = pKeyTbl->datas;
    exact = FindKeySectionF32(pKeyTbl, pKeys, keySize, frame, time, idx,
                              prevFrame, nextFrame);

    if (exact) {
        u8* pKey = pKeys + idx * keySize;
        u8 random = pKey[2];
        f32* pValue = reinterpret_cast<f32*>(pKey + 12);

        if (random == 0) {
            for (; mask != 0; mask >>= 1) {
                if (enable & mask) {
                    *pTarget = *pValue;
                }
                pValue++;
                pTarget++;
            }
        } else {
            u32 rnd;
            f32* pRange = reinterpret_cast<f32*>(GetRandomRange(
                pHeader, pRangeTbl, pRandomTbl, rangeSize, random,
                *reinterpret_cast<u16*>(pValue), loop, seed, rnd));

            for (; mask != 0; mask >>= 1) {
                if (enable & mask) {
                    *pTarget = RandomValueF32(pRange, rnd);
                    pRange += 2;
                    if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                        rnd = NextRandom(rnd);
                    }
                }
                pTarget++;
            }
        }
        return;
    }

    loop1 = loop;
    CalcLoopSection(pHeader, pKeyTbl, idx, loop, loop, loop1);

    t = (time - prevFrame) / (nextFrame - prevFrame);

    pValue0 = GetKeyValues(pKeys, idx, keySize);
    pValue1 = GetKeyValues(pKeys, idx + 1, keySize);
    pInterp = pKeys + idx * keySize + 4;
    random0 = GetKeyHead(pValue0)->random;
    random1 = GetKeyHead(pValue1)->random;
    isRandom0 = random0 != 0;
    isRandom1 = random1 != 0;

    if (!isRandom0 && !isRandom1) {
        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                v0 = *pValue0;
                v1 = *pValue1;
                f32 value;
                if (v0 == v1) {
                    value = v0;
                } else {
                    value = InterpolateF32(*pInterp, t, v0, v1);
                }
                *pTarget = value;
                pValue0++;
                pValue1++;
            }
            pInterp++;
            pTarget++;
        }
    } else if (isRandom0 && !isRandom1) {
        u32 rnd;
        rangeIdx = *reinterpret_cast<u16*>(pValue0);
        f32* pRange = reinterpret_cast<f32*>(GetRandomRange(
            pHeader, pRangeTbl, pRandomTbl, rangeSize, random0,
            rangeIdx, loop, seed, rnd));

        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                v0 = CalcRandomF32(pHeader, pRange, rnd);
                *pTarget = InterpolateF32(*pInterp, t, v0, *pValue1);
                pValue1++;
            }
            pInterp++;
            pTarget++;
        }
    } else if (!isRandom0 && isRandom1) {
        u32 rnd;
        rangeIdx = *reinterpret_cast<u16*>(pValue1);
        f32* pRange = reinterpret_cast<f32*>(GetRandomRange(
            pHeader, pRangeTbl, pRandomTbl, rangeSize, random1,
            rangeIdx, loop1, seed, rnd));

        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                v1 = CalcRandomF32(pHeader, pRange, rnd);
                *pTarget = InterpolateF32(*pInterp, t, *pValue0, v1);
                pValue0++;
            }
            pInterp++;
            pTarget++;
        }
    } else {
        rangeIdx0 = *reinterpret_cast<u16*>(pValue0);
        pRange0 = reinterpret_cast<f32*>(GetRandomRange(
            pHeader, pRangeTbl, pRandomTbl, rangeSize, random0,
            rangeIdx0, loop, seed, rnd0));
        rangeIdx1 = *reinterpret_cast<u16*>(pValue1);
        pRange1 = reinterpret_cast<f32*>(GetRandomRange(
            pHeader, pRangeTbl, pRandomTbl, rangeSize, random1,
            rangeIdx1, loop1, seed, rnd1));

        for (; mask != 0; mask >>= 1) {
            if (enable & mask) {
                v0 = CalcRandomF32(pHeader, pRange0, rnd0);
                v1 = CalcRandomF32(pHeader, pRange1, rnd1);
                *pTarget = InterpolateF32(*pInterp, t, v0, v1);
            }
            pInterp++;
            pTarget++;
        }
    }
}

enum {
    ROTATE_KEY_SIZE = 24,
    ROTATE_RANGE_SIZE = 28,
};

// Rotation ranges can pick a random sign. rRnd advances when they do.
static inline void CalcMirror(u8* pRange, u32& rRnd, bool& rNegate) {
    rNegate = false;

    if (pRange[24]) {
        if (!(rRnd & 0x10000)) {
            rNegate = true;
        }
        rRnd = NextRandom(rRnd);
    }
}

static inline f32 CalcRandomRotate(f32* pRange, int i, u32 rnd, bool negate) {
    f32 value = CalcRandomValue(pRange[i * 2], pRange[i * 2 + 1], rnd);
    if (negate) {
        value = -value;
    }
    return value;
}

void AnimCurveExecuteRotate(u8* pCmdList, f32* pTarget, u32 tick, u16 seed,
                            u32 life) {
    u8 random0;
    AnimCurveHeader* pHeader;
    AnimCurveKey* pKeyTbl;
    bool isRandom1;
    AnimCurveRandom* pRangeTbl;
    u32 loop;
    AnimCurveRandomTable* pRandomTbl;
    bool exact;
    u8* pKeys;
    u16 frame;
    f32 time;
    bool isRandom0;
    u32 loop1;
    u8 random1;
    u16 rangeIdx;
    u16 rangeIdx0;
    u16 rangeIdx1;
    u16 prevFrame;
    f32 v0;
    f32 v1;
    f32 t;
    f32* pValue1;
    u8* pInterp;
    u16 nextFrame;
    f32* pValue0;
    int idx;
    pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);

    pKeyTbl =
        reinterpret_cast<AnimCurveKey*>(pCmdList + sizeof(AnimCurveHeader));
    pRangeTbl = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTbl) + pHeader->keyTable);
    pRandomTbl = reinterpret_cast<AnimCurveRandomTable*>(
        reinterpret_cast<u8*>(pRangeTbl) + pHeader->rangeTable);

    time = CalcFrame(pHeader, tick, life, frame, loop);

    pKeys = pKeyTbl->datas;
    exact = FindKeySection(pKeyTbl, pKeys, ROTATE_KEY_SIZE, frame, time,
                                 idx, prevFrame, nextFrame);

    if (exact) {
        u8* pKey = pKeys + idx * ROTATE_KEY_SIZE;
        u8 random = pKey[2];
        f32* pValue = reinterpret_cast<f32*>(pKey + 12);

        if (random == 0) {
            for (int i = 0; i < 3; i++) {
                pTarget[i] = pValue[i];
            }
        } else {
            u32 rnd;
            u8* pRange = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                          ROTATE_RANGE_SIZE, random,
                                          *reinterpret_cast<u16*>(pValue),
                                          loop, seed, rnd);
            bool negate;
            CalcMirror(pRange, rnd, negate);

            f32* pRangeValue = reinterpret_cast<f32*>(pRange);
            pTarget[0] = CalcRandomRotate(pRangeValue, 0, rnd, negate);
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                rnd = NextRandom(rnd);
            }
            pTarget[1] = CalcRandomRotate(pRangeValue, 1, rnd, negate);
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                rnd = NextRandom(rnd);
            }
            pTarget[2] = CalcRandomRotate(pRangeValue, 2, rnd, negate);
        }
        return;
    }

    loop1 = loop;
    CalcLoopSection(pHeader, pKeyTbl, idx, loop, loop, loop1);

    t = (time - prevFrame) / (nextFrame - prevFrame);

    pValue0 = GetKeyValues(pKeys, idx, ROTATE_KEY_SIZE);
    pValue1 = GetKeyValues(pKeys, idx + 1, ROTATE_KEY_SIZE);
    pInterp = pKeys + idx * ROTATE_KEY_SIZE + 4;
    random0 = GetKeyHead(pValue0)->random;
    random1 = GetKeyHead(pValue1)->random;
    isRandom0 = random0 != 0;
    isRandom1 = random1 != 0;

    if (!isRandom0 && !isRandom1) {
        for (int i = 0; i < 3; i++) {
            v0 = *pValue0;
            v1 = *pValue1;
            f32 value;
            if (v0 == v1) {
                value = v0;
            } else {
                value = InterpolateF32(*pInterp, t, v0, v1);
            }
            *pTarget = value;
            pTarget++;
            pValue0++;
            pValue1++;
            pInterp++;
        }
    } else if (isRandom0 && !isRandom1) {
        u32 rnd;
        rangeIdx = *reinterpret_cast<u16*>(pValue0);
        u8* pRange = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                      ROTATE_RANGE_SIZE, random0,
                                      rangeIdx, loop,
                                      seed, rnd);
        f32* pRangeValue = reinterpret_cast<f32*>(pRange);
        bool negate;
        CalcMirror(pRange, rnd, negate);

        for (int i = 0; i < 3; i++) {
            v0 = RandomValueF32(pRangeValue, rnd);
            pRangeValue += 2;
            if (negate) {
                v0 = -v0;
            }
            *pTarget = InterpolateF32(*pInterp, t, v0, *pValue1);
            pTarget++;
            pInterp++;
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                rnd = NextRandom(rnd);
            }
            pValue1++;
        }
    } else if (!isRandom0 && isRandom1) {
        u32 rnd;
        rangeIdx = *reinterpret_cast<u16*>(pValue1);
        u8* pRange = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                      ROTATE_RANGE_SIZE, random1,
                                      rangeIdx, loop1,
                                      seed, rnd);
        f32* pRangeValue = reinterpret_cast<f32*>(pRange);
        bool negate;
        CalcMirror(pRange, rnd, negate);

        for (int i = 0; i < 3; i++) {
            v1 = RandomValueF32(pRangeValue, rnd);
            pRangeValue += 2;
            if (negate) {
                v1 = -v1;
            }
            *pTarget = InterpolateF32(*pInterp, t, *pValue0, v1);
            pTarget++;
            pInterp++;
            pValue0++;
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                rnd = NextRandom(rnd);
            }
        }
    } else {
        rangeIdx0 = *reinterpret_cast<u16*>(pValue0);
        u32 rnd0;
        u8* pRange0 = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                       ROTATE_RANGE_SIZE, random0,
                                       rangeIdx0, loop,
                                       seed, rnd0);
        u32 rnd1;
        rangeIdx1 = *reinterpret_cast<u16*>(pValue1);
        u8* pRange1 = GetRandomRange(pHeader, pRangeTbl, pRandomTbl,
                                       ROTATE_RANGE_SIZE, random1,
                                       rangeIdx1, loop1,
                                       seed, rnd1);
        bool negate0;
        CalcMirror(pRange0, rnd0, negate0);
        bool negate1;
        CalcMirror(pRange1, rnd1, negate1);
        f32* pRangeValue0 = reinterpret_cast<f32*>(pRange0);
        f32* pRangeValue1 = reinterpret_cast<f32*>(pRange1);

        for (int i = 0; i < 3; i++) {
            v0 = RandomValueF32(pRangeValue0, rnd0);
            pRangeValue0 += 2;
            if (negate0) {
                v0 = -v0;
            }
            v1 = RandomValueF32(pRangeValue1, rnd1);
            pRangeValue1 += 2;
            if (negate1) {
                v1 = -v1;
            }
            *pTarget = InterpolateF32(*pInterp, t, v0, v1);
            pTarget++;
            pInterp++;
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                rnd0 = NextRandom(rnd0);
                rnd1 = NextRandom(rnd1);
            }
        }
    }
}

void AnimCurveExecuteTexture(u8* pCmdList, Particle* pParticle, u32 tick,
                             u16 seed, u32 life) {
    AnimCurveHeader* pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);

    AnimCurveKey* pKeyTable = reinterpret_cast<AnimCurveKey*>(pHeader + 1);

    AnimCurveRandom* pRange = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTable) + pHeader->keyTable);

    AnimCurveRandomTable* pRandom =
        reinterpret_cast<AnimCurveRandomTable*>(
            reinterpret_cast<u8*>(pRange) + pHeader->rangeTable);

    AnimCurveNameTable* pNameTable =
        reinterpret_cast<AnimCurveNameTable*>(
            reinterpret_cast<u8*>(pRandom) + pHeader->randomTable);

    u32 loop = 0;
    u16 frame;
    bool turned;
    CalcFrameInt(reinterpret_cast<u8*>(pHeader), tick, life, &frame, &loop,
                 &turned);

    TextureData** ppTexture;
    int layer;

    switch (pHeader->kindType) {
    case 14: {
        ppTexture = &pParticle->mParameter.mTexture[0];
        layer = 0;
        break;
    }

    case 15: {
        ppTexture = &pParticle->mParameter.mTexture[1];
        layer = 1;
        break;
    }

    case 16: {
        ppTexture = &pParticle->mParameter.mTexture[2];
        layer = 2;
        break;
    }

    default: {
        return;
    }
    }

    u8* pKeys = pKeyTable->datas;
    int keyIdx = FindKey(pKeyTable, pKeys, sizeof(AnimCurveTextureKey), frame,
                         false);

    AnimCurveTextureKey* pKey =
        reinterpret_cast<AnimCurveTextureKey*>(
            pKeys + keyIdx * sizeof(AnimCurveTextureKey));

    u8 flag = pKey->head.random;
    u16 name;
    u8 wrap;
    u8 reverse;

    if (flag == 0) {
        name = pKey->value.name;
        wrap = pKey->value.wrap;
        reverse = pKey->value.reverse;
    } else {
        u16 idx = *reinterpret_cast<u16*>(&pKey->value);

        union {
            u32 value;
            u8 bytes[4];
        } mix;

        mix.value = seed * 0x3F81F635 + pHeader->randomSeed * 0x30A74193 +
                    (loop * 0x7B929 + idx * 0x371097E7 + 0x4BF53);

        mix.bytes[2] ^= mix.bytes[3];
        mix.bytes[1] ^= mix.bytes[2];
        mix.bytes[0] ^= mix.bytes[1];

        if (!(flag & KEY_RANDOM_TABLE)) {
            AnimCurveTextureRange* pValue =
                reinterpret_cast<AnimCurveTextureRange*>(
                    pRange->datas + idx * 8);

            name = pValue->value.name;
            wrap = pValue->value.wrap;
            reverse = pValue->value.reverse;

            switch (pValue->reverseRandom) {
            case 1: {
                reverse = (reverse & 2) | (mix.value >> 16 & 1);
                break;
            }

            case 2: {
                reverse = (reverse & 1) | (mix.value >> 16 & 2);
                break;
            }

            case 3: {
                reverse = mix.value >> 16 & 3;
                break;
            }
            }
        } else {
            AnimCurveTextureValue* pValue =
                reinterpret_cast<AnimCurveTextureValue*>(
                    pRandom->datas) +
                (mix.value >> 16) % pRandom->count;

            name = pValue->name;
            wrap = pValue->wrap;
            reverse = pValue->reverse;
        }
    }

    *ppTexture = reinterpret_cast<TextureData*>(pNameTable->datas[name].work);

    pParticle->mParameter.mTextureWrap =
        static_cast<u16>(pParticle->mParameter.mTextureWrap &
                         ~(0xF << layer * 4)) |
        (wrap & 0xF) << layer * 4;

    pParticle->mParameter.mTextureReverse =
        static_cast<u8>(pParticle->mParameter.mTextureReverse &
                        ~(3 << layer * 2)) |
        (reverse & 3) << layer * 2;
}

void createChild(u8* pKeyData, u16 seed, AnimCurveHeader* pHeader,
                 AnimCurveNameTable* pNameTable, AnimCurveRandomTable* pRandom,
                 Particle* pParticle, u32 loop) {

    AnimCurveChildKey* pKey = reinterpret_cast<AnimCurveChildKey*>(pKeyData);
    AnimCurveChildValue* pValue;

    if (pKey->head.random == 0) {
        pValue = &pKey->value;
    } else {
        u16 idx = *reinterpret_cast<u16*>(&pKey->value);

        union {
            u32 value;
            u8 bytes[4];
        } mix;

        mix.value =
            loop * 0x7B929 + idx * 0x371097E7 +
            (seed * 0x3F81F635 + pHeader->randomSeed * 0x30A74193) + 0x4BF53;

        mix.bytes[2] ^= mix.bytes[3];
        mix.bytes[1] ^= mix.bytes[2];
        mix.bytes[0] ^= mix.bytes[1];

        // The original leaves the value unset without this flag
        if (pKey->head.random & KEY_RANDOM_TABLE) {
            if (pRandom->count == 0) {
                return;
            }

            pValue = reinterpret_cast<AnimCurveChildValue*>(pRandom->datas) +
                     (mix.value >> 16) % pRandom->count;
        }
    }

    EmitterResource* pResource = reinterpret_cast<EmitterResource*>(
        pNameTable->datas[pValue->name].work);

    if (pResource == NULL) {
        return;
    }

    if (pValue->setting.type == 0) {
        pParticle->mParticleManager->mManagerEM->mManagerEF->mManagerES
            ->mCreationQueue.AddParticleCreation(&pValue->setting, pParticle,
                                                 pResource,
                                                 pParticle->mCalcRemain);
    } else {
        pParticle->mParticleManager->mManagerEM->mManagerEF->mManagerES
            ->mCreationQueue.AddEmitterCreation(&pValue->setting, pParticle,
                                                pResource,
                                                pParticle->mCalcRemain);
    }
}

void AnimCurveExecuteChild(u8* pCmdList, Particle* pParticle, u32 tick,
                           u16 seed, u32 life) {
    AnimCurveHeader* pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);

    AnimCurveKey* pKeyTable = reinterpret_cast<AnimCurveKey*>(pHeader + 1);

    AnimCurveRandom* pRange = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTable) + pHeader->keyTable);

    AnimCurveRandomTable* pRandom =
        reinterpret_cast<AnimCurveRandomTable*>(
            reinterpret_cast<u8*>(pRange) + pHeader->rangeTable);

    AnimCurveNameTable* pNameTable = reinterpret_cast<AnimCurveNameTable*>(
        reinterpret_cast<u8*>(pRandom) + pHeader->randomTable);

    int idx;
    u8* pKey;
    u16 frame;
    u32 loop = 0;
    bool turned = false;
    CalcFrameInt(reinterpret_cast<u8*>(pHeader), tick, life, &frame, &loop,
                 &turned);

    u16 nextFrame;
    u32 nextLoop = 0;
    bool nextTurned;
    CalcFrameInt(reinterpret_cast<u8*>(pHeader), tick + 1, life, &nextFrame,
                 &nextLoop, &nextTurned);

    u8* pKeys = pKeyTable->datas;

    if (loop == nextLoop) {
        if (frame == nextFrame) {
            if (!turned) {
                return;
            }

            nextFrame = 1;
        }

        if (frame < nextFrame) {
            idx =
                FindKey(pKeyTable, pKeys,
                        sizeof(AnimCurveChildKey), frame, true);

            for (pKey = pKeys + idx * sizeof(AnimCurveChildKey);
                 idx < pKeyTable->count;
                 pKey += sizeof(AnimCurveChildKey), idx++) {

                if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame >= frame) {
                    if (nextFrame <=
                        reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame) {
                        return;
                    }

                    createChild(pKey, seed, pHeader,
                                pNameTable, pRandom, pParticle, loop);
                }
            }
        } else {
            idx =
                FindKey(pKeyTable, pKeys,
                        sizeof(AnimCurveChildKey), frame, false);

            for (pKey = pKeys + idx * sizeof(AnimCurveChildKey); idx >= 0;
                 pKey -= sizeof(AnimCurveChildKey), idx--) {

                if (frame >= reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame) {
                    if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame <=
                        nextFrame) {
                        return;
                    }

                    createChild(pKey, seed, pHeader,
                                pNameTable, pRandom, pParticle, loop);
                }
            }
        }
    } else if (pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) {
        if (loop % 2 == 0) {
            idx =
                FindKey(pKeyTable, pKeys,
                        sizeof(AnimCurveChildKey), frame, true);

            for (pKey = pKeys + idx * sizeof(AnimCurveChildKey);
                 idx < pKeyTable->count;
                 pKey += sizeof(AnimCurveChildKey), idx++) {

                if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame >= frame) {
                    if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame ==
                        pHeader->frameLength - 1) {
                        break;
                    }

                    createChild(pKey, seed, pHeader,
                                pNameTable, pRandom, pParticle, loop);
                }
            }
        } else {
            idx =
                FindKey(pKeyTable, pKeys,
                        sizeof(AnimCurveChildKey), frame, false);

            for (pKey = pKeys + idx * sizeof(AnimCurveChildKey); idx >= 0;
                 pKey -= sizeof(AnimCurveChildKey), idx--) {

                if (frame >= reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame) {
                    if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame == 0) {
                        break;
                    }

                    createChild(pKey, seed, pHeader,
                                pNameTable, pRandom, pParticle, loop);
                }
            }
        }

        for (u32 i = loop + 1; i < nextLoop; i++) {
            if (loop % 2 == 0) {
                pKey = pKeys;

                for (idx = 0; idx < pKeyTable->count;
                     pKey += sizeof(AnimCurveChildKey), idx++) {
                    if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame ==
                        pHeader->frameLength - 1) {
                        break;
                    }

                    createChild(pKey, seed, pHeader,
                                pNameTable, pRandom, pParticle, loop);
                }
            } else {
                idx = pKeyTable->count - 1;

                for (pKey = pKeys + idx * sizeof(AnimCurveChildKey); idx >= 0;
                     pKey -= sizeof(AnimCurveChildKey), idx--) {

                    if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame == 0) {
                        break;
                    }

                    createChild(pKey, seed, pHeader,
                                pNameTable, pRandom, pParticle, loop);
                }
            }
        }

        if (nextLoop % 2 == 0) {
            pKey = pKeys;

            for (idx = 0; idx < pKeyTable->count;
                 pKey += sizeof(AnimCurveChildKey), idx++) {
                if (nextFrame <=
                    reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame) {
                    return;
                }

                createChild(pKey, seed, pHeader,
                            pNameTable, pRandom, pParticle, loop);
            }
        } else {
            idx = pKeyTable->count - 1;

            for (pKey = pKeys + idx * sizeof(AnimCurveChildKey); idx >= 0;
                 pKey -= sizeof(AnimCurveChildKey), idx--) {

                if (nextFrame >=
                    reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame) {
                    return;
                }

                createChild(pKey, seed, pHeader,
                            pNameTable, pRandom, pParticle, loop);
            }
        }
    } else {
        idx = FindKey(pKeyTable, pKeys,
                        sizeof(AnimCurveChildKey), frame, true);

        for (pKey = pKeys + idx * sizeof(AnimCurveChildKey);
             idx < pKeyTable->count;
             pKey += sizeof(AnimCurveChildKey), idx++) {

            if (reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame >= frame) {
                createChild(pKey, seed, pHeader,
                            pNameTable, pRandom, pParticle, loop);
            }
        }

        for (u32 i = loop + 1; i < nextLoop; i++) {
            pKey = pKeys;

            for (idx = 0; idx < pKeyTable->count;
                 pKey += sizeof(AnimCurveChildKey), idx++) {
                createChild(pKey, seed, pHeader,
                            pNameTable, pRandom, pParticle, loop);
            }
        }

        pKey = pKeys;

        for (idx = 0; idx < pKeyTable->count;
             pKey += sizeof(AnimCurveChildKey), idx++) {
            if (nextFrame <= reinterpret_cast<AnimCurveKeyHead*>(pKey)->frame) {
                return;
            }

            createChild(pKey, seed, pHeader,
                        pNameTable, pRandom, pParticle, loop);
        }
    }
}

} // namespace ef
} // namespace nw4r
