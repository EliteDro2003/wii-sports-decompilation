#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <cstring>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// TODO: fn_801C67B8 recomputes extra + count for p1 where MWCC reuses it, and
// fn_801C6B64 swaps two integer registers near the end.
// Bowling and Boxing keep a history of accelerometer samples. When one axis
// stays above a threshold (the sensor saturated), the samples are later
// replaced with a Hermite curve that continues the slope from before the
// spike.

struct AccHistoryEntry {
    nw4r::math::VEC3 raw;      // at 0x0
    nw4r::math::VEC3 filtered; // at 0xC
    nw4r::math::VEC3 diff;     // at 0x18
    nw4r::math::VEC3 prevDiff; // at 0x24

    AccHistoryEntry();
};

struct AccHistory {
    u8 _00[0x18C];
    int head;                 // at 0x18C
    int size;                 // at 0x190
    AccHistoryEntry* pEntries; // at 0x194
    int spikeStart[3];        // at 0x198
    f32 slopeScale[2];        // at 0x1A4
    f32 slopeBase[2];         // at 0x1AC
    f32 threshold;            // at 0x1B4

    int Wrap(int i) {
        while (i < 0) {
            i += size;
        }
        while (i >= size) {
            i -= size;
        }
        return i;
    }

    const int& GetSize() const { return size; }

    f32& Raw(int i, int axis) {
        AccHistoryEntry* pEntry = &pEntries[Wrap(i)];
        return (&pEntry->raw.x)[axis];
    }

    f32& Filtered(int i, int axis) {
        AccHistoryEntry* pEntry = &pEntries[Wrap(i)];
        return (&pEntry->filtered.x)[axis];
    }
};

struct BoxPadState {
    u8 _00[0x4];
    u8 data0[0xC];  // at 0x4
    u8 data1[0x20]; // at 0x10
};

static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}

static inline Vec2 Hermite(const nw4r::math::VEC2& rP0,
                                       const nw4r::math::VEC2& rT0,
                                       const nw4r::math::VEC2& rP1,
                                       const nw4r::math::VEC2& rT1, f32 t) {
    f32 h00 = 2.0f * t * t * t - 3.0f * t * t + 1.0f;
    f32 h01 = -2.0f * t * t * t + 3.0f * t * t;
    f32 h10 = t * t * t - 2.0f * t * t + t;
    f32 h11 = t * t * t - t * t;

    Vec2 out;
    out.x = rP0.x * h00 + rP1.x * h01 + rT0.x * h10 + rT1.x * h11;
    out.y = rP0.y * h00 + rP1.y * h01 + rT0.y * h10 + rT1.y * h11;
    return out;
}

extern "C" {

void fn_801C72A0(BoxPadState* pState) {
    std::memset(pState->data1, 0, sizeof(pState->data1));
    std::memset(pState->data0, 0, sizeof(pState->data0));
}

}

AccHistoryEntry::AccHistoryEntry() {}

extern "C" {

AccHistory* fn_801C71F4(AccHistory* pHistory, int size) {
    pHistory->size = size;
    pHistory->pEntries = new AccHistoryEntry[size];
    std::memset(pHistory->pEntries, 0, size * sizeof(AccHistoryEntry));

    pHistory->head = 0;
    pHistory->spikeStart[0] = pHistory->spikeStart[1] =
        pHistory->spikeStart[2] = -1;
    pHistory->slopeScale[0] = 0.5f;
    pHistory->slopeScale[1] = 0.5f;
    pHistory->slopeBase[0] = 10.0f;
    pHistory->slopeBase[1] = 10.0f;
    pHistory->threshold = 3.3339f;

    return pHistory;
}

void fn_801C6B64(AccHistory* pHistory, const nw4r::math::VEC3* pAcc) {
    pHistory->pEntries[pHistory->head].raw = *pAcc;

    pHistory->pEntries[pHistory->head].diff =
        *pAcc - pHistory->pEntries[pHistory->Wrap(pHistory->head - 1)].raw;
    pHistory->pEntries[pHistory->head].prevDiff =
        pHistory->pEntries[pHistory->head].diff;

    f32 threshold = pHistory->threshold;

    int head;
    for (int axis = 0; axis < 3; axis++) {
        head = pHistory->head;
        pHistory->Filtered(head, axis) = pHistory->Raw(head, axis);

        if (pHistory->spikeStart[axis] >= 0) {
            int start = pHistory->spikeStart[axis];
            int end = pHistory->head;
            if (Abs(pHistory->Filtered(end, axis)) < threshold &&
                Abs(pHistory->Filtered(end - 1, axis)) < threshold) {
                if (end < start) {
                    end += pHistory->GetSize();
                }

                nw4r::math::VEC2 t0;
                t0.x = 1.0f;
                t0.y = pHistory->Filtered(start - 1, axis) -
                       pHistory->Filtered(start - 2, axis);
                nw4r::math::VEC2 t1;
                t1.x = 1.0f;
                f32 endSlope = pHistory->Filtered(end, axis) -
                               pHistory->Filtered(end - 1, axis);
                int count = end - start;
                nw4r::math::VEC2 p0;
                p0.x = 0.0f;
                t0.y *= pHistory->slopeScale[0] * count + pHistory->slopeBase[0];
                t1.y = endSlope * (pHistory->slopeScale[1] * count + pHistory->slopeBase[1]);
                p0.y = pHistory->Filtered(start - 1, axis);
                nw4r::math::VEC2 p1;
                p1.x = count + 1;
                p1.y = pHistory->Filtered(end - 1, axis);

                for (int i = start; i < end; i++) {
                    f32 t = (f32)(i + 1 - start) / (count + 1);
                    Vec2 r = Hermite(p0, t0, p1, t1, t);
                    if (Abs(r.y) > threshold) {
                        pHistory->Filtered(i, axis) = r.y;
                    }
                }

                pHistory->spikeStart[axis] = -1;
            }
        } else {
            int h = pHistory->head;
            if (Abs(pHistory->Filtered(h, axis)) >= threshold) {
                pHistory->spikeStart[axis] = h;
            }
        }
    }

    pHistory->head = pHistory->Wrap(pHistory->head + 1);
}

void fn_801C67B8(AccHistory* pHistory, int extra, f32 scale0, f32 scale1) {
    f32 threshold = pHistory->threshold;

    for (int axis = 0; axis < 3; axis++) {
        if (pHistory->spikeStart[axis] >= 0) {
            int start = pHistory->spikeStart[axis];
            int end = pHistory->head;
            if (end < start) {
                end += pHistory->size;
            }

            nw4r::math::VEC2 t0;
            t0.x = 1.0f;
            f32 slope = pHistory->Filtered(start - 1, axis) -
                        pHistory->Filtered(start - 2, axis);
            int count = end - start;
            nw4r::math::VEC2 t1(1.0f, -slope);
            nw4r::math::VEC2 p0;
            p0.x = 0.0f;
            t0.y = slope * (scale0 * (extra + count) + pHistory->slopeBase[0]);
            t1.y *= scale1 * (extra + count) + pHistory->slopeBase[1];
            p0.y = pHistory->Filtered(start - 1, axis);
            nw4r::math::VEC2 p1(extra + count + 1, threshold);

            for (int i = start; i < end; i++) {
                f32 t = (f32)(i + 1 - start) / (count + 1);
                Vec2 r = Hermite(p0, t0, p1, t1, t);
                if (Abs(r.y) > threshold) {
                    pHistory->Filtered(i, axis) = r.y;
                }
            }

            pHistory->spikeStart[axis] = -1;
        }
    }
}

}
