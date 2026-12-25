#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <cstring>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// The accelerometer of the Wii Remote cannot measure more than about 3.4 g. A
// fast swing runs into this limit, and the peak is cut off. This unit rebuilds
// the peak: it replaces the cut samples ("spike") by a Hermite curve that
// continues the slope from before the spike.
// Bowling uses it for the swing (RPBowAccAnalyzer).

/**
 * @brief One sample of the history (all values in g)
 */
struct AccHistoryEntry {
    nw4r::math::VEC3 raw;      // at 0x0, as measured
    nw4r::math::VEC3 filtered; // at 0xC, with rebuilt peaks
    nw4r::math::VEC3 diff;     // at 0x18, change of raw since the last sample
    nw4r::math::VEC3 prevDiff; // at 0x24, set to the same value as diff

    AccHistoryEntry();
};

/**
 * @brief Ring buffer of accelerometer samples
 */
struct AccHistory {
    u8 _00[0x18C];             // copy for Bowling (see RPBowAccAnalyzer.cpp)
    int head;                  // at 0x18C, where the next sample goes
    int size;                  // at 0x190
    AccHistoryEntry* pEntries; // at 0x194
    int spikeStart[3];         // at 0x198, first sample of the running spike of
                               // each axis, or -1
    f32 slopeScale[2];         // at 0x1A4, tangent length per sample
    f32 slopeBase[2];          // at 0x1AC, tangent length at 0 samples
    f32 threshold;             // at 0x1B4, a spike starts here (g)

    /**
     * @brief Brings an index into the range of the ring buffer
     */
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

static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}

/**
 * @brief Gets a point of a cubic Hermite curve
 *
 * @param rP0 Start point
 * @param rT0 Tangent at the start point
 * @param rP1 End point
 * @param rT1 Tangent at the end point
 * @param t Position on the curve (0 = start, 1 = end)
 */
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

AccHistoryEntry::AccHistoryEntry() {}

extern "C" {

/**
 * @brief Sets up an empty history
 *
 * @param size Number of samples to keep
 * @return pHistory
 */
AccHistory* RPUtlAccComplementerInit(AccHistory* pHistory, int size) {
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

/**
 * @brief Adds a sample to the history and rebuilds a peak that has ended
 * @details Per axis, a spike starts with a sample at or above the threshold. It
 * ends when the two newest samples are below it. The curve then replaces the
 * samples of the spike, but only where it is above the threshold.
 */
void RPUtlAccComplementerAddSample(AccHistory* pHistory,
                                   const nw4r::math::VEC3* pAcc) {
    pHistory->pEntries[pHistory->head].raw = *pAcc;

    pHistory->pEntries[pHistory->head].diff =
        *pAcc - pHistory->pEntries[pHistory->Wrap(pHistory->head - 1)].raw;
    pHistory->pEntries[pHistory->head].prevDiff =
        pHistory->pEntries[pHistory->head].diff;

    f32 threshold = pHistory->threshold;

    // Look for the start or the end of a spike on each axis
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

                // The curve goes from the last sample before the spike to the
                // first one after it, with the slopes found there. A longer
                // spike gets longer tangents, which makes a higher peak.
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
                t0.y *=
                    pHistory->slopeScale[0] * count + pHistory->slopeBase[0];
                t1.y = endSlope * (pHistory->slopeScale[1] * count +
                                   pHistory->slopeBase[1]);
                p0.y = pHistory->Filtered(start - 1, axis);
                nw4r::math::VEC2 p1;
                p1.x = count + 1;
                p1.y = pHistory->Filtered(end - 1, axis);

                // Replace the samples of the spike
                for (int i = start; i < end; i++) {
                    f32 t = (f32)(i + 1 - start) / ((s32)count + 1);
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

/**
 * @brief Rebuilds the peaks of spikes that have not ended yet
 * @details Bowling needs this when the ball is released in the middle of a
 * spike. The end of the spike is unknown, so the slope at the end is the
 * mirrored slope of the start. The curve ends at the positive threshold, for a
 * negative spike too. The spikes then count as ended.
 *
 * @param extra Samples by which the spike is assumed to be longer. This only
 * lengthens the tangents.
 * @param scale0 Tangent length per sample at the start
 * @param scale1 Tangent length per sample at the end
 */
void RPUtlAccComplementerFillSpikes(AccHistory* pHistory, int extra, f32 scale0,
                                    f32 scale1) {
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
            nw4r::math::VEC2 p1((s32)extra + (s32)count + 1, threshold);

            for (int i = start; i < end; i++) {
                f32 t = (f32)(i + 1 - start) / ((s32)count + 1);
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
