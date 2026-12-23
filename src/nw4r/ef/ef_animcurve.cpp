#include <nw4r/ef.h>
#include <nw4r/math.h>

namespace nw4r {
namespace ef {

// All names in this file that the header does not declare are guesses, only
// "createChild" is known.
//
// Not matching yet. The instructions of AnimCurveExecuteTexture and createChild
// agree up to register choice. In the U8, F32 and Rotate functions the size is
// right and registers and some instruction order are left. Tried: outputs of
// the helpers by pointer, reference and return value, local copies of the
// header fields, declaration order, and forms of the seed sum.
// The constants also come out in another order: the original has the ones of
// CalcFrame and CalcFrameInt first, as if the helpers were compiled as plain
// static functions, but then MWCC does not inline them here.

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

static inline f32 CalcFrame(const AnimCurveHeader* pHeader, u32 tick, u32 life,
                            u16* pFrame, u32* pLoop) {
    u32 loop = 0;
    f32 frame;
    u16 iframe;
    int last;

    if (pHeader->frameLength <= 1) {
        frame = 0.0f;
        loop = tick;
        iframe = 0;
    } else if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
               pHeader->loopCount <= 1) {

        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_FITTING)) {
            iframe = tick;
            if (tick >= pHeader->frameLength - 1) {
                iframe = pHeader->frameLength - 1;
            }

            frame = iframe;
        } else {
            frame = static_cast<f32>(tick) *
                    (static_cast<f32>(pHeader->frameLength - 1) /
                     static_cast<f32>(life - 1));

            if (frame > pHeader->frameLength - 1) {
                frame = pHeader->frameLength - 1;
            }

            iframe = frame;
        }
    } else if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_FITTING)) {
        last = pHeader->frameLength - 1;
        loop = tick / last;

        if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN)) {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                loop >= pHeader->loopCount) {

                iframe = last;
                loop = static_cast<u8>(pHeader->loopCount - 1);
            } else {
                iframe = tick - loop * last;
            }
        } else {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                loop >= pHeader->loopCount) {

                if (pHeader->loopCount % 2 == 0) {
                    iframe = 0;
                } else {
                    iframe = last;
                }
                loop = static_cast<u8>(pHeader->loopCount - 1);
            } else if (loop % 2 == 0) {
                iframe = tick - loop * last;
            } else {
                iframe = last * (loop + 1) - tick;
            }
        }

        frame = iframe;
    } else {
        if (tick >= life - 1) {
            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) ||
                pHeader->loopCount % 2 != 0) {
                iframe = static_cast<u8>(pHeader->frameLength - 1);
            } else {
                iframe = 0;
            }

            frame = iframe;
            loop = static_cast<u8>(pHeader->loopCount - 1);
        } else {
            last = pHeader->frameLength - 1;
            f32 speed = static_cast<f32>(pHeader->loopCount) *
                        (static_cast<f32>(last) / static_cast<f32>(life - 1));

            loop = static_cast<f32>(tick) * speed / last;
            frame = static_cast<f32>(tick) * speed -
                    static_cast<f32>(loop * last);

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN)) {
                frame = frame;
            } else if (loop % 2 == 0) {
                frame = frame;
            } else {
                frame = last - frame;
            }

            iframe = frame;
        }
    }

    *pFrame = iframe;
    *pLoop = loop;
    return frame;
}

static inline bool CalcFrameInt(const AnimCurveHeader* pHeader, u32 tick,
                                u32 life, u16* pFrame, u32* pLoop) {
    bool turned = false;
    int last;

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
            last = pHeader->frameLength - 1;
            *pLoop = tick / last;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) &&
                *pLoop >= pHeader->loopCount) {

                if (pHeader->loopCount % 2 == 0) {
                    if (*pLoop == pHeader->loopCount &&
                        tick - *pLoop * last == 0) {
                        turned = true;
                    }

                    *pFrame = 0;
                } else {
                    *pFrame = static_cast<u8>(last);
                }

                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else if (*pLoop % 2 == 0) {
                *pFrame = tick - *pLoop * last;
            } else {
                *pFrame = last * (*pLoop + 1) - tick;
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

            *pLoop = static_cast<f32>(tick) * speed /
                     static_cast<f32>(pHeader->frameLength);

            *pFrame = static_cast<f32>(tick) * speed -
                    static_cast<f32>(*pLoop * pHeader->frameLength);
        } else {
            last = pHeader->frameLength - 1;

            f32 speed = (1.0f + static_cast<f32>(last) *
                                    static_cast<f32>(pHeader->loopCount)) /
                        static_cast<f32>(life);

            u32 total = static_cast<f32>(tick) * speed;

            *pLoop = total / last;

            if (*pLoop >= pHeader->loopCount) {
                if (pHeader->loopCount % 2 == 0) {
                    if (tick == life - 1) {
                        turned = true;
                    }

                    *pFrame = 0;
                } else {
                    *pFrame = static_cast<u8>(last);
                }

                *pLoop = static_cast<u8>(pHeader->loopCount - 1);
            } else if (*pLoop % 2 == 0) {
                *pFrame = total - *pLoop * last;
            } else {
                *pFrame = last * (*pLoop + 1) - total;
            }
        }
    }

    return turned;
}

#define KEY_FRAME(idx)                                                         \
    reinterpret_cast<const AnimCurveKeyHead*>(pKeys + (idx) * stride)->frame

static inline void FindKeySection(const AnimCurveKey* pKeyTable, int stride,
                                  int frame, f32 rawFrame, int* pIdx,
                                  int* pFrame0, int* pFrame1, BOOL* pExact) {
    const u8* pKeys = pKeyTable->datas;
    int lo = 0;
    int hi = pKeyTable->count - 1;
    int mid = hi / 2;

    *pExact = static_cast<f32>(__fabs(static_cast<f32>(frame) - rawFrame)) <
              std::numeric_limits<f32>::epsilon();
    *pFrame0 =
        reinterpret_cast<const AnimCurveKeyHead*>(pKeyTable->datas)->frame;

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
            *pFrame1 = KEY_FRAME(1);
        }
        return;
    }

    *pFrame1 = KEY_FRAME(hi);
    if (*pFrame1 <= frame) {
        *pIdx = hi;
        *pExact = TRUE;
        return;
    }

    int midFrame = KEY_FRAME(mid);

    while (lo < mid) {
        if (frame == midFrame) {
            *pIdx = mid;
            if (!*pExact) {
                *pFrame0 = midFrame;
                *pFrame1 = KEY_FRAME(mid + 1);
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
        midFrame = KEY_FRAME(mid);
    }

    *pIdx = lo;
    *pExact = FALSE;
}

static inline int FindKey(const AnimCurveKey* pKeyTable, int stride,
                          int frame, bool first) {
    const u8* pKeys = pKeyTable->datas;
    int lo = 0;
    int hi = pKeyTable->count - 1;
    int mid = hi / 2;

    int midFrame = KEY_FRAME(0);
    if (frame < midFrame || (frame == midFrame && first)) {
        return 0;
    }

    midFrame = KEY_FRAME(hi);
    if (midFrame < frame || (frame == midFrame && !first)) {
        return hi;
    }

    midFrame = KEY_FRAME(mid);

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
        midFrame = KEY_FRAME(mid);
    }

    return lo;
}

static inline u32 CalcSeed(u16 seed, u16 curveSeed, u32 loop, u16 idx) {
    union {
        u32 value;
        u8 bytes[4];
    } mix;

    mix.value = seed * 0x3F81F635 + curveSeed * 0x30A74193 +
                (loop * 0x7B929 + idx * 0x371097E7 + 0x4BF53);

    mix.bytes[2] ^= mix.bytes[3];
    mix.bytes[1] ^= mix.bytes[2];
    mix.bytes[0] ^= mix.bytes[1];

    return mix.value;
}

static inline u32 NextRandom(u32 random) {
    return random * 0x343FD + 0x269EC3;
}

static inline const u8* GetRandomValue(const AnimCurveRandom* pRange,
                                       const AnimCurveRandomTable* pRandom,
                                       int stride, u8 flag, u16 idx,
                                       u32* pSeed) {
    const u8* pValue;

    if (!(flag & KEY_RANDOM_TABLE)) {
        pValue = pRange->datas + idx * stride;
    } else {
        pValue = pRandom->datas + (*pSeed >> 16) % pRandom->count * stride;
        *pSeed = NextRandom(*pSeed);
    }

    return pValue;
}

static inline void CalcLoopSection(const AnimCurveHeader* pHeader,
                                   const AnimCurveKey* pKeyTable, int idx,
                                   u32* pLoop0, u32* pLoop1) {
    *pLoop1 = *pLoop0;

    if ((pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) &&
        ((pHeader->processFlag & AnimCurveHeader::PROC_FLAG_INFLOOP) ||
         pHeader->loopCount > 1)) {

        if (*pLoop0 % 2 == 0 && idx + 1 >= *reinterpret_cast<const u16*>(pKeyTable) - 1 &&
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
            f32 in = (type >> 2 & 1) == 0 ? 0.0f : 1.5f;
            f32 out = (type >> 3 & 1) == 0 ? 0.0f : 1.5f;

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
            f32 in = (type >> 2 & 1) == 0 ? 0.0f : 1.5f;
            f32 out = (type >> 3 & 1) == 0 ? 0.0f : 1.5f;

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

static inline int CalcRandomU8(const u8* pValue, u32 random) {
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

static inline f32 CalcRandomF32(const f32* pValue, u32 random) {
    f32 range = pValue[1];
    f32 base = pValue[0];

    return base + range * static_cast<f32>(random >> 16);
}

void AnimCurveExecuteU8(u8* pCmdList, u8* pTarget, u32 tick, u16 seed,
                         u32 life) {
    const AnimCurveHeader* pHeader =
        reinterpret_cast<AnimCurveHeader*>(pCmdList);

    u8 enable = pHeader->kindEnable;
    int num = 8;
    u8 mask = 0x80;

    for (; mask != 0; mask >>= 1, num--) {
        if (enable & mask) {
            break;
        }
    }

    if (num == 0) {
        return;
    }

    const AnimCurveKey* pKeyTable =
        reinterpret_cast<const AnimCurveKey*>(pHeader + 1);

    const AnimCurveRandom* pRange = reinterpret_cast<const AnimCurveRandom*>(
        reinterpret_cast<const u8*>(pKeyTable) + pHeader->keyTable);

    const AnimCurveRandomTable* pRandom =
        reinterpret_cast<const AnimCurveRandomTable*>(
            reinterpret_cast<const u8*>(pRange) + pHeader->rangeTable);

    int stride = (sizeof(AnimCurveKeyHead) + num + 1) & ~1;
    int rangeStride = num * 2;

    u16 iframe;
    u32 loop0;
    f32 frame = CalcFrame(pHeader, tick, life, &iframe, &loop0);

    const u8* pKeys = pKeyTable->datas;
    int idx;
    int frame0;
    int frame1;
    BOOL exact;
    FindKeySection(pKeyTable, stride, iframe, frame, &idx, &frame0, &frame1,
                   &exact);

    if (exact) {
        const u8* pKey0 = pKeys + idx * stride;
        u8 flag0 = reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->random;
        const u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

        if (flag0 == 0) {
            for (; mask != 0; mask >>= 1, pTarget++) {
                if (enable & mask) {
                    *pTarget = *pValue0++;
                }
            }
            return;
        }

        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const u8* pRandom0 = reinterpret_cast<const u8*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag0, idx0,
                           &random0));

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

    u32 loop1;
    CalcLoopSection(pHeader, pKeyTable, idx, &loop0, &loop1);

    u32 ratio = CalcRatioU8(frame, frame0, frame1);

    const u8* pKey0 = pKeys + idx * stride;
    const u8* pKey1 = pKeys + (idx + 1) * stride;

    u8 flag0 = reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->random;
    const u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

    u8 flag1 = reinterpret_cast<const AnimCurveKeyHead*>(pKey1)->random;
    const u8* pValue1 = pKey1 + sizeof(AnimCurveKeyHead);

    bool isRandom0 = flag0 != 0;
    bool isRandom1 = flag1 != 0;

    const u8* pInterp =
        reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->interp;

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
        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const u8* pRandom0 = reinterpret_cast<const u8*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag0, idx0,
                           &random0));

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
        u16 idx1 = *reinterpret_cast<const u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        const u8* pRandom1 = reinterpret_cast<const u8*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag1, idx1,
                           &random1));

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
        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const u8* pRandom0 = reinterpret_cast<const u8*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag0, idx0,
                           &random0));

        u16 idx1 = *reinterpret_cast<const u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        const u8* pRandom1 = reinterpret_cast<const u8*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag1, idx1,
                           &random1));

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
    const AnimCurveHeader* pHeader =
        reinterpret_cast<AnimCurveHeader*>(pCmdList);

    const AnimCurveKey* pKeyTable =
        reinterpret_cast<const AnimCurveKey*>(pHeader + 1);

    const AnimCurveRandom* pRange = reinterpret_cast<const AnimCurveRandom*>(
        reinterpret_cast<const u8*>(pKeyTable) + pHeader->keyTable);

    const AnimCurveRandomTable* pRandom =
        reinterpret_cast<const AnimCurveRandomTable*>(
            reinterpret_cast<const u8*>(pRange) + pHeader->rangeTable);

    u8 enable = pHeader->kindEnable;
    u16 iframe;
    u32 loop0;
    f32 frame = CalcFrame(pHeader, tick, life, &iframe, &loop0);

    int num = 8;
    u8 mask = 0x80;

    for (; mask != 0; mask >>= 1, num--) {
        if (enable & mask) {
            break;
        }
    }

    if (num == 0) {
        return;
    }

    int stride = sizeof(AnimCurveKeyHead) + num * sizeof(f32);
    int rangeStride = num * (2 * sizeof(f32));

    const u8* pKeys = pKeyTable->datas;
    int idx;
    int frame0;
    int frame1;
    BOOL exact;
    FindKeySection(pKeyTable, stride, iframe, frame, &idx, &frame0, &frame1,
                   &exact);

    if (exact) {
        const u8* pKey0 = pKeys + idx * stride;
        u8 flag0 = reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->random;
        const u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

        if (flag0 == 0) {
            const f32* pValue = reinterpret_cast<const f32*>(pValue0);

            for (; mask != 0; mask >>= 1, pValue++, pTarget++) {
                if (enable & mask) {
                    *pTarget = *pValue;
                }
            }
            return;
        }

        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const f32* pRandom0 = reinterpret_cast<const f32*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag0, idx0,
                           &random0));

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

    u32 loop1;
    CalcLoopSection(pHeader, pKeyTable, idx, &loop0, &loop1);

    f32 ratio = CalcRatioF32(frame, frame0, frame1);

    const u8* pKey0 = pKeys + idx * stride;
    const u8* pKey1 = pKeys + (idx + 1) * stride;

    u8 flag0 = reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->random;
    const u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

    u8 flag1 = reinterpret_cast<const AnimCurveKeyHead*>(pKey1)->random;
    const u8* pValue1 = pKey1 + sizeof(AnimCurveKeyHead);

    bool isRandom0 = flag0 != 0;
    bool isRandom1 = flag1 != 0;

    const u8* pInterp =
        reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->interp;

    if (!isRandom0 && !isRandom1) {
        const f32* pFixed0 = reinterpret_cast<const f32*>(pValue0);

        const f32* pFixed1 = reinterpret_cast<const f32*>(pValue1);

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
        const f32* pFixed1 = reinterpret_cast<const f32*>(pValue1);

        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const f32* pRandom0 = reinterpret_cast<const f32*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag0, idx0,
                           &random0));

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
        const f32* pFixed0 = reinterpret_cast<const f32*>(pValue0);

        u16 idx1 = *reinterpret_cast<const u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        const f32* pRandom1 = reinterpret_cast<const f32*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag1, idx1,
                           &random1));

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
        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const f32* pRandom0 = reinterpret_cast<const f32*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag0, idx0,
                           &random0));

        u16 idx1 = *reinterpret_cast<const u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        const f32* pRandom1 = reinterpret_cast<const f32*>(
            GetRandomValue(pRange, pRandom, rangeStride, flag1, idx1,
                           &random1));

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

static inline bool CalcMirror(const AnimCurveRotateRange* pRange,
                              u32* pRandom) {
    bool mirror = false;

    if (pRange->mirror) {
        if (!(*pRandom & 0x10000)) {
            mirror = true;
        }

        *pRandom = NextRandom(*pRandom);
    }

    return mirror;
}

static inline f32 CalcRandomRotate(const AnimCurveRotateRange::Value* pValue,
                                   u32 random) {
    f32 range = pValue->range;
    f32 base = pValue->base;

    return base + range * static_cast<f32>(random >> 16);
}

void AnimCurveExecuteRotate(u8* pCmdList, f32* pTarget, u32 tick, u16 seed,
                            u32 life) {
    const AnimCurveHeader* pHeader =
        reinterpret_cast<AnimCurveHeader*>(pCmdList);

    const AnimCurveKey* pKeyTable =
        reinterpret_cast<const AnimCurveKey*>(pHeader + 1);

    const AnimCurveRandom* pRange = reinterpret_cast<const AnimCurveRandom*>(
        reinterpret_cast<const u8*>(pKeyTable) + pHeader->keyTable);

    const AnimCurveRandomTable* pRandom =
        reinterpret_cast<const AnimCurveRandomTable*>(
            reinterpret_cast<const u8*>(pRange) + pHeader->rangeTable);

    u16 iframe;
    u32 loop0;
    f32 frame = CalcFrame(pHeader, tick, life, &iframe, &loop0);

    const int stride = sizeof(AnimCurveRotateKey);

    const u8* pKeys = pKeyTable->datas;
    int idx;
    int frame0;
    int frame1;
    BOOL exact;
    FindKeySection(pKeyTable, stride, iframe, frame, &idx, &frame0, &frame1,
                   &exact);

    if (exact) {
        const u8* pKey0 = pKeys + idx * sizeof(AnimCurveRotateKey);
        u8 flag0 = reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->random;
        const u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

        if (flag0 == 0) {
            const f32* pValue = reinterpret_cast<const f32*>(pValue0);

            pTarget[0] = pValue[0];
            pTarget[1] = pValue[1];
            pTarget[2] = pValue[2];
            return;
        }

        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const AnimCurveRotateRange* pRange0 =
            reinterpret_cast<const AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag0, idx0, &random0));

        bool mirror0 = CalcMirror(pRange0, &random0);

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

    u32 loop1;
    CalcLoopSection(pHeader, pKeyTable, idx, &loop0, &loop1);

    f32 ratio = CalcRatioF32(frame, frame0, frame1);

    const u8* pKey0 = pKeys + idx * sizeof(AnimCurveRotateKey);
    const u8* pKey1 = pKeys + (idx + 1) * sizeof(AnimCurveRotateKey);

    u8 flag0 = reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->random;
    const u8* pValue0 = pKey0 + sizeof(AnimCurveKeyHead);

    u8 flag1 = reinterpret_cast<const AnimCurveKeyHead*>(pKey1)->random;
    const u8* pValue1 = pKey1 + sizeof(AnimCurveKeyHead);

    bool isRandom0 = flag0 != 0;
    bool isRandom1 = flag1 != 0;

    const u8* pInterp =
        reinterpret_cast<const AnimCurveKeyHead*>(pKey0)->interp;

    if (!isRandom0 && !isRandom1) {
        const f32* pFixed0 = reinterpret_cast<const f32*>(pValue0);
        const f32* pFixed1 = reinterpret_cast<const f32*>(pValue1);

        for (int i = 0; i < 3; i++) {
            f32 value;

            if (*pFixed0 == *pFixed1) {
                value = *pFixed0;
            } else {
                value = InterpolateF32(*pInterp, ratio, *pFixed0, *pFixed1);
            }

            *pTarget++ = value;
            pFixed0++;
            pFixed1++;
            pInterp++;
        }
    } else if (isRandom0 && !isRandom1) {
        const f32* pFixed1 = reinterpret_cast<const f32*>(pValue1);

        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const AnimCurveRotateRange* pRange0 =
            reinterpret_cast<const AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag0, idx0, &random0));

        bool mirror0 = CalcMirror(pRange0, &random0);

        const AnimCurveRotateRange::Value* pRandom0 = pRange0->values;

        for (int i = 0; i < 3; i++) {
            f32 value0 = CalcRandomRotate(pRandom0, random0);
            pRandom0++;

            if (mirror0) {
                value0 = -value0;
            }

            *pTarget++ = InterpolateF32(*pInterp, ratio, value0, *pFixed1);
            pInterp++;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                random0 = NextRandom(random0);
            }

            pFixed1++;
        }
    } else if (!isRandom0 && isRandom1) {
        const f32* pFixed0 = reinterpret_cast<const f32*>(pValue0);

        u16 idx1 = *reinterpret_cast<const u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        const AnimCurveRotateRange* pRange1 =
            reinterpret_cast<const AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag1, idx1, &random1));

        bool mirror1 = CalcMirror(pRange1, &random1);

        const AnimCurveRotateRange::Value* pRandom1 = pRange1->values;

        for (int i = 0; i < 3; i++) {
            f32 value1 = CalcRandomRotate(pRandom1, random1);
            pRandom1++;

            if (mirror1) {
                value1 = -value1;
            }

            *pTarget++ = InterpolateF32(*pInterp, ratio, *pFixed0, value1);
            pInterp++;
            pFixed0++;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                random1 = NextRandom(random1);
            }
        }
    } else {
        u16 idx0 = *reinterpret_cast<const u16*>(pValue0);
        u32 random0 = CalcSeed(seed, pHeader->randomSeed, loop0, idx0);
        const AnimCurveRotateRange* pRange0 =
            reinterpret_cast<const AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag0, idx0, &random0));

        u16 idx1 = *reinterpret_cast<const u16*>(pValue1);
        u32 random1 = CalcSeed(seed, pHeader->randomSeed, loop1, idx1);
        const AnimCurveRotateRange* pRange1 =
            reinterpret_cast<const AnimCurveRotateRange*>(
                GetRandomValue(pRange, pRandom, sizeof(AnimCurveRotateRange),
                               flag1, idx1, &random1));

        bool mirror0 = CalcMirror(pRange0, &random0);

        bool mirror1 = CalcMirror(pRange1, &random1);

        const AnimCurveRotateRange::Value* pRandom0 = pRange0->values;
        const AnimCurveRotateRange::Value* pRandom1 = pRange1->values;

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

            *pTarget++ = InterpolateF32(*pInterp, ratio, value0, value1);
            pInterp++;

            if (!(pHeader->processFlag & AnimCurveHeader::PROC_FLAG_SYNC)) {
                random0 = NextRandom(random0);
                random1 = NextRandom(random1);
            }
        }
    }
}

void AnimCurveExecuteTexture(u8* pCmdList, Particle* pParticle, u32 tick,
                             u16 seed, u32 life) {
    const AnimCurveHeader* pHeader =
        reinterpret_cast<AnimCurveHeader*>(pCmdList);

    const AnimCurveKey* pKeyTable =
        reinterpret_cast<const AnimCurveKey*>(pHeader + 1);

    const AnimCurveRandom* pRange = reinterpret_cast<const AnimCurveRandom*>(
        reinterpret_cast<const u8*>(pKeyTable) + pHeader->keyTable);

    const AnimCurveRandomTable* pRandom =
        reinterpret_cast<const AnimCurveRandomTable*>(
            reinterpret_cast<const u8*>(pRange) + pHeader->rangeTable);

    const AnimCurveNameTable* pNameTable =
        reinterpret_cast<const AnimCurveNameTable*>(
            reinterpret_cast<const u8*>(pRandom) + pHeader->randomTable);

    u32 loop = 0;
    u16 frame;
    CalcFrameInt(pHeader, tick, life, &frame, &loop);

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

    const u8* pKeys = pKeyTable->datas;
    int keyIdx = FindKey(pKeyTable, sizeof(AnimCurveTextureKey), frame, false);

    const AnimCurveTextureKey* pKey =
        reinterpret_cast<const AnimCurveTextureKey*>(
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
        u16 idx = *reinterpret_cast<const u16*>(&pKey->value);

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
            const AnimCurveTextureRange* pValue =
                reinterpret_cast<const AnimCurveTextureRange*>(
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
            const AnimCurveTextureValue* pValue =
                reinterpret_cast<const AnimCurveTextureValue*>(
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

        mix.value = seed * 0x3F81F635 + pHeader->randomSeed * 0x30A74193 +
                    loop * 0x7B929 + idx * 0x371097E7 + 0x4BF53;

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
    AnimCurveHeader* pHeader =
        reinterpret_cast<AnimCurveHeader*>(pCmdList);

    AnimCurveKey* pKeyTable =
        reinterpret_cast<AnimCurveKey*>(pHeader + 1);

    AnimCurveRandom* pRange = reinterpret_cast<AnimCurveRandom*>(
        reinterpret_cast<u8*>(pKeyTable) + pHeader->keyTable);

    AnimCurveRandomTable* pRandom =
        reinterpret_cast<AnimCurveRandomTable*>(
            reinterpret_cast<u8*>(pRange) + pHeader->rangeTable);

    AnimCurveNameTable* pNameTable = reinterpret_cast<AnimCurveNameTable*>(
        reinterpret_cast<u8*>(pRandom) + pHeader->randomTable);

    u32 loop = 0;
    u16 frame;
    bool turned = CalcFrameInt(pHeader, tick, life, &frame, &loop);

    u32 nextLoop = 0;
    u16 nextFrame;
    CalcFrameInt(pHeader, tick + 1, life, &nextFrame, &nextLoop);

    AnimCurveChildKey* pKeys =
        reinterpret_cast<AnimCurveChildKey*>(pKeyTable->datas);

    if (loop == nextLoop) {
        if (frame == nextFrame) {
            if (!turned) {
                return;
            }

            nextFrame = 1;
        }

        if (frame < nextFrame) {
            int idx =
                FindKey(pKeyTable, sizeof(AnimCurveChildKey), frame, true);

            for (AnimCurveChildKey* pKey = pKeys + idx; idx < pKeyTable->count;
                 pKey++, idx++) {

                if (pKey->head.frame >= frame) {
                    if (nextFrame <= pKey->head.frame) {
                        return;
                    }

                    createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                                pRandom, pParticle, loop);
                }
            }
        } else {
            int idx =
                FindKey(pKeyTable, sizeof(AnimCurveChildKey), frame, false);

            for (AnimCurveChildKey* pKey = pKeys + idx; idx >= 0;
                 pKey--, idx--) {

                if (frame >= pKey->head.frame) {
                    if (pKey->head.frame <= nextFrame) {
                        return;
                    }

                    createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                                pRandom, pParticle, loop);
                }
            }
        }
    } else if (pHeader->processFlag & AnimCurveHeader::PROC_FLAG_TURN) {
        if (loop % 2 == 0) {
            int idx =
                FindKey(pKeyTable, sizeof(AnimCurveChildKey), frame, true);

            for (AnimCurveChildKey* pKey = pKeys + idx; idx < pKeyTable->count;
                 pKey++, idx++) {

                if (pKey->head.frame >= frame) {
                    if (pKey->head.frame == pHeader->frameLength - 1) {
                        break;
                    }

                    createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                                pRandom, pParticle, loop);
                }
            }
        } else {
            int idx =
                FindKey(pKeyTable, sizeof(AnimCurveChildKey), frame, false);

            for (AnimCurveChildKey* pKey = pKeys + idx; idx >= 0;
                 pKey--, idx--) {

                if (frame >= pKey->head.frame) {
                    if (pKey->head.frame == 0) {
                        break;
                    }

                    createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                                pRandom, pParticle, loop);
                }
            }
        }

        for (u32 i = loop + 1; i < nextLoop; i++) {
            if (loop % 2 == 0) {
                AnimCurveChildKey* pKey = pKeys;

                for (int idx = 0; idx < pKeyTable->count; pKey++, idx++) {
                    if (pKey->head.frame == pHeader->frameLength - 1) {
                        break;
                    }

                    createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                                pRandom, pParticle, loop);
                }
            } else {
                int idx = pKeyTable->count - 1;

                for (AnimCurveChildKey* pKey = pKeys + idx; idx >= 0;
                     pKey--, idx--) {

                    if (pKey->head.frame == 0) {
                        break;
                    }

                    createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                                pRandom, pParticle, loop);
                }
            }
        }

        if (nextLoop % 2 == 0) {
            AnimCurveChildKey* pKey = pKeys;

            for (int idx = 0; idx < pKeyTable->count; pKey++, idx++) {
                if (nextFrame <= pKey->head.frame) {
                    return;
                }

                createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                            pRandom, pParticle, loop);
            }
        } else {
            int idx = pKeyTable->count - 1;

            for (AnimCurveChildKey* pKey = pKeys + idx; idx >= 0;
                 pKey--, idx--) {

                if (nextFrame >= pKey->head.frame) {
                    return;
                }

                createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                            pRandom, pParticle, loop);
            }
        }
    } else {
        int idx = FindKey(pKeyTable, sizeof(AnimCurveChildKey), frame, true);

        for (AnimCurveChildKey* pKey = pKeys + idx; idx < pKeyTable->count;
             pKey++, idx++) {

            if (pKey->head.frame >= frame) {
                createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                            pRandom, pParticle, loop);
            }
        }

        for (u32 i = loop + 1; i < nextLoop; i++) {
            AnimCurveChildKey* pKey = pKeys;

            for (int idx = 0; idx < pKeyTable->count; pKey++, idx++) {
                createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                            pRandom, pParticle, loop);
            }
        }

        AnimCurveChildKey* pKey = pKeys;

        for (int j = 0; j < pKeyTable->count; pKey++, j++) {
            if (nextFrame <= pKey->head.frame) {
                return;
            }

            createChild(reinterpret_cast<u8*>(pKey), seed, pHeader, pNameTable,
                        pRandom, pParticle, loop);
        }
    }
}

} // namespace ef
} // namespace nw4r
