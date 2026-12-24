#include <nw4r/ef.h>
#include <nw4r/math.h>

namespace nw4r {
namespace ef {

// All names in this file that the header does not declare are guesses, only
// "createChild" is known.
//
// Not matching yet: AnimCurveExecuteU8, AnimCurveExecuteF32 and
// AnimCurveExecuteRotate. The size is right, registers and some instruction
// order that follows from them are left.
//
// Left in the key block: in Rotate the original computes pValue0 before the
// address of the second key, ours after it. In F32 the original computes
// pInterp late, ours early. In U8 only registers differ there. In all three the
// original keeps the second key and pValue1 in one register. GetKeys fits U8
// only, F32 gets worse with it.
// In F32 and Rotate the ratio has to be a reference to get f2: a plain local
// takes f1, which the original gives to the constant 3.0f. A struct with one
// member does the same in both, an array of one element and a pointer to a
// local do it in Rotate. In U8 a reference makes it worse and the struct
// changes nothing.
// Tried without effect on these points: the order of the statements in the key
// block, accessors for the parts of a key, forms of CalcRatioF32 and
// InterpolateF32 (also with the result through a pointer), the loops of Rotate
// as inline functions, one variable for the value and the random pointer, and
// searches over the order of the locals.
// Tried in Rotate with the ratio as a reference, nothing better: about 500
// orders of the key block, key parts in structs, getters for the key parts,
// walking pointers through the key, and other forms of the random flags.
// Fetching only flag1 through a getter gives the registers of the second key,
// but the flags and pValue0 rotate and the whole function gets worse.
//
// Round of 2026-12-23, evening. doldecomp/forecast has this file matching, but
// for a later library version (one function per curve size, key head of 8
// bytes, the exact key handled last), so its functions cannot be ported.
// Taken from it as ideas only:
// - The grouping of the seed terms in CalcSeed. All 1680 orders and groupings
//   of the five terms were compiled; the one used now (or the same with the
//   constant first) is the only one that is better than the old one in all
//   three functions. None matches one of them.
// - Its key block takes the value pointer first and the key from it
//   (pValue1 = pKeys + (idx + 1) * size + head; pKey1 = pValue1 - head). In
//   Rotate that puts the second key and pValue1 in one register, as in the
//   original. With the interp pointer taken first and the first key from it,
//   all registers of the block are right, but the temporaries of isRandom0
//   take r6 and pValue0 comes late (the original uses r3 and r9). About 270
//   statement orders of that form, none better than the plain form. Not kept.
// - One variable for the second key and pValue1 (p = key; flag = p[2];
//   p += head) is one instruction longer.
// Left in Rotate's last branch: random0 and pRange0 have each other's
// registers. The declaration order of the four locals there changes nothing.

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

static inline f32 CalcFrame(AnimCurveHeader* pHeader, u32 tick, u32 life,
                            u16* pFrame, u32* pLoop) {
    f32 frame;

    if (pHeader->frameLength <= 1) {
        frame = 0.0f;
        *pLoop = tick;
        *pFrame = 0;
    } else if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
               pHeader->loopCount <= 1) {

        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_FITTING)) {
            *pFrame = tick;
            if (tick >= pHeader->frameLength - 1) {
                *pFrame = pHeader->frameLength - 1;
            }

            frame = *pFrame;
        } else {
            frame = static_cast<f32>(tick) *
                    (static_cast<f32>(pHeader->frameLength - 1) /
                     static_cast<f32>(life - 1));

            if (frame > pHeader->frameLength - 1) {
                frame = pHeader->frameLength - 1;
            }

            *pFrame = frame;
        }
    } else if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_FITTING)) {
        *pLoop = tick / (pHeader->frameLength - 1);

        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN)) {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                *pLoop >= pHeader->loopCount) {

                *pFrame = pHeader->frameLength - 1;
                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else {
                *pFrame = tick - *pLoop * (pHeader->frameLength - 1);
            }
        } else {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                *pLoop >= pHeader->loopCount) {

                if (pHeader->loopCount % 2 == 0) {
                    *pFrame = 0;
                } else {
                    *pFrame = pHeader->frameLength - 1;
                }
                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else if (*pLoop % 2 == 0) {
                *pFrame = tick - *pLoop * (pHeader->frameLength - 1);
            } else {
                *pFrame = (pHeader->frameLength - 1) * (*pLoop + 1) - tick;
            }
        }

        frame = *pFrame;
    } else {
        if (tick >= life - 1) {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) ||
                pHeader->loopCount % 2 != 0) {
                *pFrame = static_cast<u8>(pHeader->frameLength - 1);
            } else {
                *pFrame = 0;
            }

            frame = *pFrame;
            *pLoop = static_cast<u8>(pHeader->loopCount - 1);
        } else {
            f32 speed = static_cast<f32>(pHeader->loopCount) *
                        (static_cast<f32>(pHeader->frameLength - 1) /
                         static_cast<f32>(life - 1));

            *pLoop =
                static_cast<f32>(tick) * speed / (pHeader->frameLength - 1);
            frame = static_cast<f32>(tick) * speed -
                    static_cast<f32>(*pLoop * (pHeader->frameLength - 1));

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN)) {
                frame = frame;
            } else if (*pLoop % 2 == 0) {
                frame = frame;
            } else {
                frame = (pHeader->frameLength - 1) - frame;
            }

            *pFrame = frame;
        }
    }

    return frame;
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
    return CalcFrame(pHeader, tick, life, &iframe, &loop);
}

f32 GetFrameInt(u8* pCmdList, u32 tick, u32 life) {
    u16 iframe;
    u32 loop;
    bool turned;
    return CalcFrameInt(pCmdList, tick, life, &iframe, &loop, &turned);
}

// Size of the ranges of one key: two values for each curve
static inline int CalcRangeStrideU8(int num) {
    int size = num * 2;
    return size;
}

// Size of a key with one value for each curve
static inline int CalcStrideF32(int num) {
    return sizeof(AnimCurveKeyHead) + num * sizeof(f32);
}

// Size of the ranges of one key: two values for each curve
static inline int CalcRangeStrideF32(int num) {
    int size = num * (2 * sizeof(f32));
    return size;
}

static inline u8* GetKeys(AnimCurveKey* pKeyTable) {
    u8* pKeys = pKeyTable->datas;
    return pKeys;
}

static inline u16 GetKeyFrame(u8* pKeys, int idx, int stride) {
    return reinterpret_cast<AnimCurveKeyHead*>(pKeys + idx * stride)->frame;
}

static inline void FindKeySection(AnimCurveKey* pKeyTable, u8* pKeys,
                                  int stride, int frame, f32 rawFrame,
                                  int* pIdx, int* pFrame0, int* pFrame1,
                                  BOOL* pExact) {
    int hi = pKeyTable->count - 1;
    int lo = 0;
    int mid = hi / 2;

    *pExact = static_cast<f32>(__fabs(static_cast<f32>(frame) - rawFrame)) <
              std::numeric_limits<f32>::epsilon();
    *pFrame0 = GetKeyFrame(pKeys, 0, stride);

    if (frame < *pFrame0) {
        *pIdx = 0;
        *pExact = TRUE;
        return;
    }

    if (frame == *pFrame0) {
        *pIdx = 0;
        if (hi == 0) {
            *pExact = TRUE;
        } else if (!*pExact) {
            *pFrame1 = GetKeyFrame(pKeys, 1, stride);
        }
        return;
    }

    *pFrame1 = GetKeyFrame(pKeys, hi, stride);
    if (*pFrame1 <= frame) {
        *pIdx = hi;
        *pExact = TRUE;
        return;
    }

    int midFrame = GetKeyFrame(pKeys, mid, stride);

    while (lo < mid) {
        if (frame == midFrame) {
            *pIdx = mid;
            if (!*pExact) {
                *pFrame0 = midFrame;
                *pFrame1 = GetKeyFrame(pKeys, mid + 1, stride);
            }
            return;
        }

        if (midFrame < frame) {
            lo = mid;
            *pFrame0 = midFrame;
        } else {
            hi = mid;
            *pFrame1 = midFrame;
        }

        mid = (lo + hi) / 2;
        midFrame = GetKeyFrame(pKeys, mid, stride);
    }

    *pIdx = lo;
    *pExact = FALSE;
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

static inline u32 CalcSeed(u16 seed, u16 curveSeed, u32 loop, u16 idx) {
    union {
        u32 value;
        u8 bytes[4];
    } mix;

    mix.value = seed * 0x3F81F635 + curveSeed * 0x30A74193 +
                (loop * 0x7B929 + idx * 0x371097E7) + 0x4BF53;

    mix.bytes[2] ^= mix.bytes[3];
    mix.bytes[1] ^= mix.bytes[2];
    mix.bytes[0] ^= mix.bytes[1];

    return mix.value;
}

static inline u32 NextRandom(u32 random) {
    return random * 0x343FD + 0x269EC3;
}

static inline u8* GetRandomValue(AnimCurveRandom* pRange,
                                       AnimCurveRandomTable* pRandom,
                                       int stride, u8 flag, u16 idx,
                                       u32* pSeed) {
    u8* pValue;

    if (!(flag & KEY_RANDOM_TABLE)) {
        pValue = pRange->datas + idx * stride;
    } else {
        pValue = pRandom->datas + (*pSeed >> 16) % pRandom->count * stride;
        *pSeed = NextRandom(*pSeed);
    }

    return pValue;
}

static inline u8* InitRandom(AnimCurveHeader* pHeader, u8* pValue,
                             AnimCurveRandom* pRange,
                             AnimCurveRandomTable* pRandom, int stride, u8 flag,
                             u32 loop, u16 seed, u32* pSeed) {
    u16 idx = *reinterpret_cast<u16*>(pValue);
    *pSeed = CalcSeed(seed, pHeader->randomSeed, loop, idx);
    return GetRandomValue(pRange, pRandom, stride, flag, idx, pSeed);
}

static inline void CalcLoopSection(AnimCurveHeader* pHeader,
                                   AnimCurveKey* pKeyTable, int idx,
                                   u32* pLoop0, u32* pLoop1) {
    *pLoop1 = *pLoop0;

    if ((pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) &&
        ((pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) ||
         pHeader->loopCount > 1)) {

        if (*pLoop0 % 2 == 0 &&
            idx + 1 >= *reinterpret_cast<u16*>(pKeyTable) - 1 &&
            ((pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) ||
             *pLoop0 < pHeader->loopCount - 1)) {
            *pLoop1 = *pLoop0 + 1;
        }

        if (*pLoop0 % 2 != 0 && idx == 0 && *pLoop0 != 0) {
            *pLoop0 = *pLoop0 + 1;
        }
    }
}

static inline u32 CalcRatioU8(f32 frame, int frame0, int frame1) {
    return static_cast<u32>(65536.0f *
                            (frame - static_cast<u16>(frame0))) /
           (static_cast<u16>(frame1) - static_cast<u16>(frame0));
}

static inline f32 CalcRatioF32(f32 frame, u16 frame0, u16 frame1) {
    return (frame - frame0) / (frame1 - frame0);
}

static inline u8 InterpolateU8(u8 type, u32 ratio, u8 a, u8 b) {
    switch (type & 3) {
    case 0: {
        return a + (ratio * (b - a) >> 16);
    }

    case 1: {
        f32 t = static_cast<f32>(ratio) / 65536.0f;

        if (type == 1) {
            return a + t * (t * ((3.0f - 2.0f * t) * (b - a)));
        } else {
            f32 out;
            f32 in;
            if ((type >> 2 & 1) == 0) {
                in = 0.0f;
            } else {
                in = 1.5f;
            }
            if ((type >> 3 & 1) == 0) {
                out = 0.0f;
            } else {
                out = 1.5f;
            }

            f32 value = a + t * (b - a) *
                                (out + (t * (t * (out + in - 2.0f)) +
                                        t * (3.0f + (-2.0f * out - in))));

            if (value < 0.0f) {
                return 0;
            } else if (value > 255.0f) {
                return 255;
            } else {
                return value;
            }
        }
        break;
    }

    case 2: {
        return a;
    }
    }

    return 0;
}

static inline f32 InterpolateF32(u8 type, f32 t, f32 a, f32 b) {
    switch (type & 3) {
    case 0: {
        return a + t * (b - a);
    }

    case 1: {
        if (type == 1) {
            return a + t * (t * ((3.0f - 2.0f * t) * (b - a)));
        } else {
            f32 out;
            f32 in;
            if ((type >> 2 & 1) == 0) {
                in = 0.0f;
            } else {
                in = 1.5f;
            }
            if ((type >> 3 & 1) == 0) {
                out = 0.0f;
            } else {
                out = 1.5f;
            }

            return a + t * (b - a) *
                           (out + (t * (t * (out + in - 2.0f)) +
                                   t * (3.0f + (-2.0f * out - in))));
        }
        break;
    }

    case 2: {
        return a;
    }
    }

    return 0.0f;
}

static inline int CalcRandomU8(u8* pValue, u32 random) {
    return pValue[0] + pValue[1] * static_cast<s16>(random >> 16) / 0x8000;
}

static inline int ClampU8(int value) {
    if (value < 0) {
        value = 0;
    }
    if (value > 255) {
        value = 255;
    }

    return value;
}

static inline f32 CalcRandomF32(f32* pValue, u32 random) {
    f32 base = pValue[0];
    f32 range = pValue[1];

    return base + range * static_cast<f32>(random >> 16);
}

void AnimCurveExecuteU8(u8* pCmdList, u8* pTarget, u32 tick, u16 seed,
                         u32 life) {
    AnimCurveKey* pKeyTable;
    u8 enable;
    AnimCurveRandom* pRange;
    AnimCurveRandomTable* pRandom;
    u8* pKeys;
    u16 iframe;
    u32 loop0;
    f32 frame;
    int stride;
    int num;
    int rangeStride;
    int frame1;
    BOOL exact;
    AnimCurveHeader* pHeader;
    u8 flag1;
    u8* pValue1;
    u8* pInterp;
    u32 loop1;
    bool isRandom1;
    int idx;
    bool isRandom0;
    int frame0;
    u8* pKey0;
    u8 mask;
    u8* pKey1;
    u8* pValue0;
    u32 ratio;
    u8 flag0;

    pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);
    enable = pHeader->kindEnable;
    num = 8;
    mask = 0x80;
    for (; mask != 0; mask >>= 1, num--) {
        if (enable & mask) {
            break;
        }
    }

    if (num == 0) {
        return;
    }

    stride = (sizeof(AnimCurveKeyHead) + num + 1) & ~1;
    pKeyTable = reinterpret_cast<AnimCurveKey*>(pHeader + 1);
    pRange = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTable) + pHeader->keyTable);
    loop0 = 0;
    pRandom = reinterpret_cast<AnimCurveRandomTable*>(
        reinterpret_cast<u8*>(pRange) + pHeader->rangeTable);
    rangeStride = CalcRangeStrideU8(num);
    frame = CalcFrame(pHeader, tick, life, &iframe, &loop0);
    pKeys = GetKeys(pKeyTable);

    FindKeySection(pKeyTable, pKeys, stride, iframe, frame, &idx, &frame0,
                   &frame1, &exact);

    if (exact) {
        u8* pKey0 = pKeys + idx * stride;
        u8 flag0 = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->random;
        u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

        if (flag0 == 0) {
            for (; mask != 0; mask >>= 1, pTarget++) {
                if (enable & mask) {
                    *pTarget = *pValue0++;
                }
            }
            return;
        }

        u32 random0;
        u8* pRandom0 = reinterpret_cast<u8*>(
            InitRandom(pHeader, pValue0, pRange, pRandom, rangeStride, flag0,
                       loop0, seed, &random0));

        for (; mask != 0; mask >>= 1, pTarget++) {
            if (enable & mask) {
                int value = CalcRandomU8(pRandom0, random0);
                pRandom0 += 2;
                value = ClampU8(value);
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random0 = NextRandom(random0);
                }
                *pTarget = value;
            }
        }
        return;
    }

    CalcLoopSection(pHeader, pKeyTable, idx, &loop0, &loop1);

    ratio = CalcRatioU8(frame, frame0, frame1);
    pKey0 = pKeys + idx * stride;
    pKey1 = pKeys + (idx + 1) * stride;
    pValue0 = pKey0 + sizeof(AnimCurveKeyHead);
    flag0 = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->random;
    pValue1 = pKey1 + sizeof(AnimCurveKeyHead);
    pInterp = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->interp;
    isRandom0 = flag0 != 0;
    flag1 = reinterpret_cast<AnimCurveKeyHead*>(pKey1)->random;
    isRandom1 = flag1 != 0;

    if (!isRandom0 && !isRandom1) {
        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                if (*pValue0 == *pValue1) {
                    *pTarget = *pValue0;
                } else {
                    *pTarget =
                        InterpolateU8(*pInterp, ratio, *pValue0, *pValue1);
                }

                pValue0++;
                pValue1++;
            }
        }
    } else if (isRandom0 && !isRandom1) {
        u32 random0;
        u8* pRandom0 = reinterpret_cast<u8*>(
            InitRandom(pHeader, pValue0, pRange, pRandom, rangeStride, flag0,
                       loop0, seed, &random0));

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                int value0 = CalcRandomU8(pRandom0, random0);
                pRandom0 += 2;
                value0 = ClampU8(value0);
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random0 = NextRandom(random0);
                }

                *pTarget = InterpolateU8(*pInterp, ratio, value0, *pValue1);
                pValue1++;
            }
        }
    } else if (!isRandom0 && isRandom1) {
        u32 random1;
        u8* pRandom1 = reinterpret_cast<u8*>(
            InitRandom(pHeader, pValue1, pRange, pRandom, rangeStride, flag1,
                       loop1, seed, &random1));

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                int value1 = CalcRandomU8(pRandom1, random1);
                pRandom1 += 2;
                value1 = ClampU8(value1);
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random1 = NextRandom(random1);
                }

                *pTarget = InterpolateU8(*pInterp, ratio, *pValue0, value1);
                pValue0++;
            }
        }
    } else {
        u32 random0;
        u8* pRandom0 = reinterpret_cast<u8*>(
            InitRandom(pHeader, pValue0, pRange, pRandom, rangeStride, flag0,
                       loop0, seed, &random0));

        u32 random1;
        u8* pRandom1 = reinterpret_cast<u8*>(
            InitRandom(pHeader, pValue1, pRange, pRandom, rangeStride, flag1,
                       loop1, seed, &random1));

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                int value0 = CalcRandomU8(pRandom0, random0);
                pRandom0 += 2;
                value0 = ClampU8(value0);
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random0 = NextRandom(random0);
                }
                int value1 = CalcRandomU8(pRandom1, random1);
                pRandom1 += 2;
                value1 = ClampU8(value1);
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random1 = NextRandom(random1);
                }

                *pTarget = InterpolateU8(*pInterp, ratio, value0, value1);
            }
        }
    }
}

void AnimCurveExecuteF32(u8* pCmdList, f32* pTarget, u32 tick, u16 seed,
                         u32 life) {
    bool isRandom1;
    AnimCurveHeader* pHeader;
    u8 flag1;
    AnimCurveRandom* pRange;
    AnimCurveRandomTable* pRandom;
    u8 enable;
    u16 iframe;
    u32 loop0;
    u32 loop1;
    f32 frame;
    AnimCurveKey* pKeyTable;
    u8 flag0;
    int num;
    u8* pKeys;
    int frame0;
    int stride;
    int rangeStride;
    int idx;
    int frame1;
    BOOL exact;
    u8* pValue0;
    u8* pValue1;
    u8* pInterp;
    bool isRandom0;
    u8* pKey0;
    u8* pKey1;
    f32* pFixed1;
    u8 mask;
    f32* pFixed0;
    f32* pRandom0;
    f32* pRandom1;
    u32 random0;
    u32 random1;

    pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);
    pKeyTable = reinterpret_cast<AnimCurveKey*>(pHeader + 1);
    pRange = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTable) + pHeader->keyTable);
    loop0 = 0;
    pRandom = reinterpret_cast<AnimCurveRandomTable*>(
        reinterpret_cast<u8*>(pRange) + pHeader->rangeTable);
    enable = pHeader->kindEnable;
    frame = CalcFrame(pHeader, tick, life, &iframe, &loop0);
    num = 8;
    mask = 0x80;
    for (; mask != 0; mask >>= 1, num--) {
        if (enable & mask) {
            break;
        }
    }

    if (num == 0) {
        return;
    }

    pKeys = pKeyTable->datas;
    stride = CalcStrideF32(num);
    rangeStride = CalcRangeStrideF32(num);
    FindKeySection(pKeyTable, pKeys, stride, iframe, frame, &idx, &frame0,
                   &frame1, &exact);

    if (exact) {
        u8* pKey0 = pKeys + idx * stride;
        u8 flag0 = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->random;
        u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

        if (flag0 == 0) {
            f32* pValue = reinterpret_cast<f32*>(pValue0);

            for (; mask != 0; mask >>= 1, pValue++, pTarget++) {
                if (enable & mask) {
                    *pTarget = *pValue;
                }
            }
            return;
        }

        u32 random0;
        f32* pRandom0 = reinterpret_cast<f32*>(
            InitRandom(pHeader, pValue0, pRange, pRandom, rangeStride, flag0,
                       loop0, seed, &random0));

        for (; mask != 0; mask >>= 1, pTarget++) {
            if (enable & mask) {
                *pTarget = CalcRandomF32(pRandom0, random0);
                pRandom0 += 2;
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random0 = NextRandom(random0);
                }
            }
        }
        return;
    }

    CalcLoopSection(pHeader, pKeyTable, idx, &loop0, &loop1);

    const f32& ratio = CalcRatioF32(frame, frame0, frame1);
    pKey0 = pKeys + idx * stride;
    flag0 = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->random;
    pKey1 = pKeys + (idx + 1) * stride;
    pValue1 = pKey1 + sizeof(AnimCurveKeyHead);
    pInterp = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->interp;
    isRandom0 = flag0 != 0;
    flag1 = reinterpret_cast<AnimCurveKeyHead*>(pKey1)->random;
    pValue0 = pKey0 + sizeof(AnimCurveKeyHead);
    isRandom1 = flag1 != 0;

    if (!isRandom0 && !isRandom1) {
        pFixed0 = reinterpret_cast<f32*>(pValue0);

        pFixed1 = reinterpret_cast<f32*>(pValue1);

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                f32 value;

                if (*pFixed0 == *pFixed1) {
                    value = *pFixed0;
                } else {
                    value = InterpolateF32(*pInterp, ratio, *pFixed0, *pFixed1);
                }

                *pTarget = value;
                pFixed0++;
                pFixed1++;
            }
        }
    } else if (isRandom0 && !isRandom1) {
        pFixed1 = reinterpret_cast<f32*>(pValue1);

        pRandom0 = reinterpret_cast<f32*>(
            InitRandom(pHeader, pValue0, pRange, pRandom, rangeStride, flag0,
                       loop0, seed, &random0));

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                f32 value0 = CalcRandomF32(pRandom0, random0);
                pRandom0 += 2;
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random0 = NextRandom(random0);
                }

                *pTarget = InterpolateF32(*pInterp, ratio, value0, *pFixed1);
                pFixed1++;
            }
        }
    } else if (!isRandom0 && isRandom1) {
        pFixed0 = reinterpret_cast<f32*>(pValue0);

        pRandom1 = reinterpret_cast<f32*>(
            InitRandom(pHeader, pValue1, pRange, pRandom, rangeStride, flag1,
                       loop1, seed, &random1));

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                f32 value1 = CalcRandomF32(pRandom1, random1);
                pRandom1 += 2;
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random1 = NextRandom(random1);
                }

                *pTarget = InterpolateF32(*pInterp, ratio, *pFixed0, value1);
                pFixed0++;
            }
        }
    } else {
        pRandom0 = reinterpret_cast<f32*>(
            InitRandom(pHeader, pValue0, pRange, pRandom, rangeStride, flag0,
                       loop0, seed, &random0));

        pRandom1 = reinterpret_cast<f32*>(
            InitRandom(pHeader, pValue1, pRange, pRandom, rangeStride, flag1,
                       loop1, seed, &random1));

        for (; mask != 0; mask >>= 1, pInterp++, pTarget++) {
            if (enable & mask) {
                f32 value0 = CalcRandomF32(pRandom0, random0);
                pRandom0 += 2;
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random0 = NextRandom(random0);
                }
                f32 value1 = CalcRandomF32(pRandom1, random1);
                pRandom1 += 2;
                if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                    random1 = NextRandom(random1);
                }

                *pTarget = InterpolateF32(*pInterp, ratio, value0, value1);
            }
        }
    }
}

static inline void CalcMirror(AnimCurveRotateRange* pRange, u32* pRandom,
                              bool* pMirror) {
    *pMirror = false;

    if (pRange->mirror) {
        if (!(*pRandom & 0x10000)) {
            *pMirror = true;
        }

        *pRandom = NextRandom(*pRandom);
    }
}

static inline f32 CalcRandomRotate(const AnimCurveRotateRange::Value* pValue,
                                   u32 random) {
    f32 base = pValue->base;
    f32 range = pValue->range;
    return base + range * static_cast<f32>(random >> 16);
}

void AnimCurveExecuteRotate(u8* pCmdList, f32* pTarget, u32 tick, u16 seed,
                            u32 life) {
    AnimCurveHeader* pHeader = reinterpret_cast<AnimCurveHeader*>(pCmdList);

    AnimCurveKey* pKeyTable = reinterpret_cast<AnimCurveKey*>(pHeader + 1);

    AnimCurveRandom* pRange = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTable) + pHeader->keyTable);

    AnimCurveRandomTable* pRandom =
        reinterpret_cast<AnimCurveRandomTable*>(
            reinterpret_cast<u8*>(pRange) + pHeader->rangeTable);

    u8* pKeys;
    u16 iframe;
    u32 loop0 = 0;
    u32 loop1;
    f32 frame = CalcFrame(pHeader, tick, life, &iframe, &loop0);

    pKeys = pKeyTable->datas;
    int idx;
    int frame0;
    int frame1;
    BOOL exact;
    FindKeySection(pKeyTable, pKeys, sizeof(AnimCurveRotateKey), iframe, frame,
                   &idx, &frame0, &frame1, &exact);

    if (exact) {
        u8* pKey0 = pKeys + idx * sizeof(AnimCurveRotateKey);
        u8 flag0 = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->random;
        u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

        if (flag0 == 0) {
            f32* pValue = reinterpret_cast<f32*>(pValue0);

            pTarget[0] = pValue[0];
            pTarget[1] = pValue[1];
            pTarget[2] = pValue[2];
            return;
        }

        u16 idx0 = *reinterpret_cast<u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        AnimCurveRotateRange* pRange0 =
            reinterpret_cast<AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag0, idx0, &random0));

        bool mirror0;
        CalcMirror(pRange0, &random0, &mirror0);

        f32 value = CalcRandomRotate(&pRange0->values[0], random0);
        if (mirror0) {
            value = -value;
        }
        pTarget[0] = value;
        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
            random0 = NextRandom(random0);
        }

        value = CalcRandomRotate(&pRange0->values[1], random0);
        if (mirror0) {
            value = -value;
        }
        pTarget[1] = value;
        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
            random0 = NextRandom(random0);
        }

        value = CalcRandomRotate(&pRange0->values[2], random0);
        if (mirror0) {
            value = -value;
        }
        pTarget[2] = value;
        return;
    }

    u8 flag0;
    u8 flag1;
    u8* pValue0;
    u8* pValue1;
    const u8* pInterp;
    bool isRandom1;
    bool isRandom0;
    u8* pKey0;
    u8* pKey1;
    f32* pFixed0;
    f32* pFixed1;
    AnimCurveRotateRange::Value* pRandom0;
    AnimCurveRotateRange::Value* pRandom1;
    const u8* pCurve;

    CalcLoopSection(pHeader, pKeyTable, idx, &loop0, &loop1);

    const f32& ratio = CalcRatioF32(frame, frame0, frame1);

    pKey0 = pKeys + idx * sizeof(AnimCurveRotateKey);
    pValue0 = pKey0 + sizeof(AnimCurveKeyHead);
    pInterp = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->interp;
    flag0 = reinterpret_cast<AnimCurveKeyHead*>(pKey0)->random;
    isRandom0 = flag0 != 0;
    pKey1 = pKeys + (idx + 1) * sizeof(AnimCurveRotateKey);
    pValue1 = pKey1 + sizeof(AnimCurveKeyHead);
    flag1 = reinterpret_cast<AnimCurveKeyHead*>(pKey1)->random;
    isRandom1 = flag1 != 0;

    if (!isRandom0 && !isRandom1) {
        pFixed0 = reinterpret_cast<f32*>(pValue0);
        pFixed1 = reinterpret_cast<f32*>(pValue1);

        pCurve = pInterp;

        for (int i = 0; i < 3; i++) {
            f32 value;

            if (*pFixed0 == *pFixed1) {
                value = *pFixed0;
            } else {
                value = InterpolateF32(*pCurve, ratio, *pFixed0, *pFixed1);
            }

            *pTarget++ = value;
            pFixed0++;
            pFixed1++;
            pCurve++;
        }
    } else if (isRandom0 && !isRandom1) {
        pFixed1 = reinterpret_cast<f32*>(pValue1);

        u16 idx0 = *reinterpret_cast<u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        AnimCurveRotateRange* pRange0 =
            reinterpret_cast<AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag0, idx0, &random0));

        bool mirror0;
        CalcMirror(pRange0, &random0, &mirror0);

        pRandom0 = pRange0->values;

        pCurve = pInterp;

        for (int i = 0; i < 3; i++) {
            f32 value0 = CalcRandomRotate(pRandom0, random0);
            pRandom0++;

            if (mirror0) {
                value0 = -value0;
            }

            *pTarget++ = InterpolateF32(*pCurve, ratio, value0, *pFixed1);
            pCurve++;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                random0 = NextRandom(random0);
            }

            pFixed1++;
        }
    } else if (!isRandom0 && isRandom1) {
        pFixed0 = reinterpret_cast<f32*>(pValue0);

        u16 idx1 = *reinterpret_cast<u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        AnimCurveRotateRange* pRange1 =
            reinterpret_cast<AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag1, idx1, &random1));

        bool mirror1;
        CalcMirror(pRange1, &random1, &mirror1);

        pRandom1 = pRange1->values;

        pCurve = pInterp;

        for (int i = 0; i < 3; i++) {
            f32 value1 = CalcRandomRotate(pRandom1, random1);
            pRandom1++;

            if (mirror1) {
                value1 = -value1;
            }

            *pTarget++ = InterpolateF32(*pCurve, ratio, *pFixed0, value1);
            pCurve++;
            pFixed0++;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                random1 = NextRandom(random1);
            }
        }
    } else {
        u16 idx0 = *reinterpret_cast<u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        AnimCurveRotateRange* pRange0 =
            reinterpret_cast<AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag0, idx0, &random0));

        u16 idx1 = *reinterpret_cast<u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        AnimCurveRotateRange* pRange1 =
            reinterpret_cast<AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag1, idx1, &random1));

        bool mirror0;
        CalcMirror(pRange0, &random0, &mirror0);

        AnimCurveRotateRange::Value* pRandom0 = pRange0->values;

        bool mirror1;
        CalcMirror(pRange1, &random1, &mirror1);

        AnimCurveRotateRange::Value* pRandom1 = pRange1->values;

        pCurve = pInterp;

        for (int i = 0; i < 3; i++) {
            f32 value0 = CalcRandomRotate(pRandom0, random0);
            pRandom0++;

            if (mirror0) {
                value0 = -value0;
            }

            f32 value1 = CalcRandomRotate(pRandom1, random1);
            pRandom1++;

            if (mirror1) {
                value1 = -value1;
            }

            *pTarget++ = InterpolateF32(*pCurve, ratio, value0, value1);
            pCurve++;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                random0 = NextRandom(random0);
                random1 = NextRandom(random1);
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
