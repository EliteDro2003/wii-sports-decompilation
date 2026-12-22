#include <Pack/RPSports/RPBowScene/RPBowAccAnalyzer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>

#include <nw4r/math.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.

// One sample of the history below (see RPUtlAccComplementer)
struct AccHistoryEntry {
    nw4r::math::VEC3 raw;      // at 0x0
    nw4r::math::VEC3 filtered; // at 0xC
    nw4r::math::VEC3 diff;     // at 0x18
    nw4r::math::VEC3 prevDiff; // at 0x24
};

// The acceleration history of RPUtlAccComplementer. That unit has no header
// yet, so this is a copy with the parts that only Bowling uses.
struct AccHistory {
    enum { SAVE_NUM = 17 };

    nw4r::math::VEC3 savedFiltered[32]; // at 0x0
    int savedSpikeStart[3];             // at 0x180
    int head;                           // at 0x18C
    int size;                           // at 0x190
    AccHistoryEntry* pEntries;          // at 0x194
    int spikeStart[3];                  // at 0x198
    f32 slopeScale[2];                  // at 0x1A4
    f32 slopeBase[2];                   // at 0x1AC
    f32 threshold;                      // at 0x1B4

    int Wrap(int i) {
        while (i < 0) {
            i += size;
        }
        int num = size;
        while (i >= num) {
            i -= num;
        }
        return i;
    }

    // Samples by age (0 = newest)
    const nw4r::math::VEC3& Raw(int age) {
        return pEntries[Wrap(head - 1 - age)].raw;
    }
    const nw4r::math::VEC3& Filtered(int age) {
        return pEntries[Wrap(head - 1 - age)].filtered;
    }

    // A copy of a filtered sample (read as const, see GetFrameParam)
    nw4r::math::VEC3 GetFiltered(int age) {
        const AccHistory* pThis = this;
        return pThis->pEntries[Wrap(pThis->head - 1 - age)].filtered;
    }

    const nw4r::math::VEC3& Diff(int age) {
        return pEntries[Wrap(head - 1 - age)].diff;
    }

    f32 RawLen(int age) {
        return nw4r::math::VEC3Len(&Raw(age));
    }

    // The angle of the remote, from the direction of gravity
    f32 Angle(int age) {
        f32 y = -Raw(age).y;
        f32 z = Raw(age).z;
        return std::atan2(z, y);
    }

    // The roll of the remote
    f32 Roll(int age) {
        f32 y = -Raw(age).y;
        f32 x = Raw(age).x;
        return std::atan2(x, y);
    }

    bool IsSpiking() {
        if (spikeStart[0] < 0 && spikeStart[1] < 0 && spikeStart[2] < 0) {
            return false;
        }
        return true;
    }

    void SetSlopeScale(f32 start, f32 end) {
        slopeScale[0] = start;
        slopeScale[1] = end;
    }
    void SetSlopeBase(f32 start, f32 end) {
        slopeBase[0] = start;
        slopeBase[1] = end;
    }

    // The release fills an unfinished spike in the filtered samples only for
    // its own reading, and puts the old values back afterwards
    void Save() {
        for (int i = 0; i < SAVE_NUM; i++) {
            savedFiltered[i] = pEntries[i].filtered;
        }
        savedSpikeStart[0] = spikeStart[0];
        savedSpikeStart[1] = spikeStart[1];
        savedSpikeStart[2] = spikeStart[2];
    }
    void Restore() {
        for (int i = 0; i < SAVE_NUM; i++) {
            pEntries[i].filtered = savedFiltered[i];
        }
        spikeStart[0] = savedSpikeStart[0];
        spikeStart[1] = savedSpikeStart[1];
        spikeStart[2] = savedSpikeStart[2];
    }
};

// The swing values of the Bowling parameter file
struct RPBowSwingParam {
    u8 _00[0x50];
    f32 slopeBase[2];     // at 0x50
    f32 slopeScale[2];    // at 0x58
    u8 _60[0x4];
    f32 swingScaleStep;   // at 0x64
    f32 swingAngleRate;   // at 0x68
    f32 swingAccelRate;   // at 0x6C
    f32 forwardAngleRate; // at 0x70
    int sideFrames;       // at 0x74
    u8 _78[0x20];
    int sideStillFrames;  // at 0x98
    f32 sideStillDiff;    // at 0x9C
    f32 turnedMax;        // at 0xA0
    f32 turnedMin;        // at 0xA4
    f32 minSideAcc;       // at 0xA8
    u8 _AC[0x4];
    f32 topDiff;          // at 0xB0
    f32 topAngleStep;     // at 0xB4
    f32 topMaxDiff;       // at 0xB8
    int readyFrames;      // at 0xBC
    f32 readyAngleStep;   // at 0xC0
    f32 readyDiff;        // at 0xC4
    u8 _C8[0x4];
    int stillFrames;      // at 0xCC
    f32 stillDelta;       // at 0xD0
};

static inline const RPBowSwingParam* GetParam() {
    return static_cast<const RPBowSwingParam*>(
        RPBowResourceManager::sInstance->pGlobalFile);
}

// The whole-number parameters. They are read through a const manager: the
// original loads the file pointer again when both kinds are used, which MWCC
// only does when one access is const and the other is not.
static inline const RPBowSwingParam* GetFrameParam() {
    const RPBowResourceManager* pMgr = RPBowResourceManager::sInstance;
    return static_cast<const RPBowSwingParam*>(pMgr->pGlobalFile);
}

// Counts the frames in a row in which the remote is still
static inline void CountStill(const nw4r::math::VEC3& rDelta, int& rFrame) {
    const RPBowSwingParam* pParam = GetParam();
    if (nw4r::math::VEC3Len(&rDelta) < pParam->stillDelta) {
        rFrame++;
    } else {
        rFrame = 0;
    }
}

static inline f32 Abs(f32 x) {
    return std::fabs(x);
}

extern "C" f32 RPBowAccAnalyzer_RadToDeg(f32 rad);

// The angle of the remote, from the direction of gravity
static inline f32 GetAngle(const nw4r::math::VEC3& rAcc) {
    return std::atan2(rAcc.z, -rAcc.y);
}

static inline f32 Cross(const nw4r::math::VEC2& rA,
                        const nw4r::math::VEC2& rB) {
    return rA.x * rB.y - rA.y * rB.x;
}

// Debug graph (empty in retail)
static inline void DrawSample(f32, f32, f32) {}

static inline int GetTwistFrames(const RPBowAccAnalyzer* pAnalyzer) {
    return pAnalyzer->twistFramesAfter + pAnalyzer->twistFramesBefore;
}

static inline void ResetTrack(RPBowAccAnalyzer* pAnalyzer) {
    std::memset(&pAnalyzer->track, 0, sizeof(pAnalyzer->track));
    std::memset(&pAnalyzer->active, 0, sizeof(pAnalyzer->active));
    pAnalyzer->SetPhase(RPBowSwingTrack::EPhase_Idle);
}

extern "C" {

// Both in RPUtlAccComplementer
AccHistory* fn_801C71F4(void* pMem, int size);
void fn_801C6B64(AccHistory* pHistory, const nw4r::math::VEC3* pAcc);
void fn_801C67B8(AccHistory* pHistory, f32 scale0, f32 scale1, int extra);

/**
 * @brief Creates the swing history and sets the swing tuning
 */
void fn_8031EBC8(RPBowAccAnalyzer* pThis, void* pOwner) {
    pThis->pOwner = pOwner;

    AccHistory* pHistory = static_cast<AccHistory*>(operator new(0x1B8));
    if (pHistory != NULL) {
        pHistory = fn_801C71F4(pHistory, 0x200);
    }
    pThis->pHistory = pHistory;

    pThis->sideWeight = 0.5f;
    pThis->sideDiffWeight = 2.0f;
    pThis->releaseSlope0 = 1.2f;
    pThis->releaseSlope1 = 1.2f;
    pThis->releaseExtra = 8;
    pThis->field_0x100 = 7.0f;
    pThis->field_0x104 = 3.8f;
    pThis->twistFramesBefore = 8;
    pThis->twistFramesAfter = 8;
    pThis->twistSampleNum = 5;
    pThis->checkTurned = true;
    pThis->field_0x118 = 1.0f;
    pThis->endFrame = 3;
    pThis->result = 6;
    pThis->areaFrames = 6;
    pThis->minArea = -0.15f;
    pThis->minMovingFrame = 40;
    pThis->restAngleMin = -2.6f;
    pThis->restAngleMax = -0.6f;
    pThis->minRestFrame = 8;
    pThis->lowAngleMin = -2.1991131f;
    pThis->lowAngleMax = -0.6f;
    pThis->minLowAngleFrame = 10;
}

/**
 * @brief Resets the swing
 */
void fn_8031EB70(RPBowAccAnalyzer* pThis) {
    ResetTrack(pThis);
}

/**
 * @brief Resets the swing (second copy)
 */
void fn_8031EB18(RPBowAccAnalyzer* pThis) {
    ResetTrack(pThis);
}

/**
 * @brief Adds this frame's acceleration samples and updates the swing
 *
 * @param pPoints Samples of this frame
 * @param count Number of samples
 * @param held Whether the ball is held (button down)
 * @param leftHanded Whether the player is left-handed
 * @param scale Largest acceleration that the remote can measure
 */
void* fn_8031C3F8(RPBowAccAnalyzer* pThis, nw4r::math::VEC3* pPoints,
                  int count, bool held, bool leftHanded, f32 scale) {
    RPBowSwingTrack* pTrack = &pThis->track;

    nw4r::math::VEC3 acc;
    if (count != 0) {
        acc = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < count; i++) {
            acc += nw4r::math::VEC3(pPoints[i].x, pPoints[i].y, pPoints[i].z);
        }
        acc *= 1.0f / count;

        if (acc.x < -scale) {
            acc.x = -scale;
        }
        if (acc.x > scale) {
            acc.x = scale;
        }
        if (acc.y < -scale) {
            acc.y = -scale;
        }
        if (acc.y > scale) {
            acc.y = scale;
        }
        if (acc.z < -scale) {
            acc.z = -scale;
        }
        if (acc.z > scale) {
            acc.z = scale;
        }

        pTrack->lastAcc = acc;
    } else {
        acc = pTrack->lastAcc;
    }

    pThis->pHistory->SetSlopeScale(GetParam()->slopeScale[0],
                                   GetParam()->slopeScale[1]);
    pThis->pHistory->SetSlopeBase(GetParam()->slopeBase[0],
                                  GetParam()->slopeBase[1]);
    pThis->pHistory->threshold = scale;
    fn_801C6B64(pThis->pHistory, &acc);

    nw4r::math::VEC3 prevSlow = pTrack->slowAcc;
    pTrack->slowAcc += (acc - pTrack->slowAcc) * 0.1f;
    nw4r::math::VEC3 delta = pTrack->slowAcc - prevSlow;
    pTrack->quickAcc += (acc - pTrack->slowAcc) * 0.5f;
    pTrack->readyLevel = 0;

    nw4r::math::VEC3 newest = pThis->pHistory->GetFiltered(0);
    nw4r::math::VEC3Len(&newest);

    if (!pTrack->isReleased) {
        CountStill(delta, pTrack->restFrame);

        if (pTrack->restFrame > pThis->minRestFrame) {
            pTrack->movingFrame = 0;
            f32 y = pTrack->quickAcc.y;
            f32 z = pTrack->quickAcc.z;
            pTrack->restAngle = std::atan2(z, -y);
            if (pTrack->restAngle > pThis->restAngleMin &&
                pTrack->restAngle < pThis->restAngleMax) {
                pTrack->isRestAngleLow = true;
            } else {
                pTrack->isRestAngleLow = false;
            }
        } else {
            pTrack->movingFrame++;
        }
    }

    switch (pTrack->phase) {
    case RPBowSwingTrack::EPhase_Idle: {
        CountStill(delta, pTrack->stillFrame);

        bool isSteady = pTrack->stillFrame > GetFrameParam()->stillFrames;
        if (isSteady) {
            pTrack->unsteadyFrame = 0;
        } else {
            pTrack->unsteadyFrame++;
        }

        f32 angle = GetAngle(pTrack->quickAcc);
        pTrack->prevAngle = pTrack->angle;
        if (isSteady) {
            pTrack->angle = angle;
        } else {
            pTrack->angle += 0.1f * (angle - pTrack->angle);
        }
        pTrack->shownAngle = pTrack->angle;

        if (isSteady && pTrack->angle > pThis->lowAngleMin &&
            pTrack->angle < pThis->lowAngleMax) {
            pTrack->lowAngleFrame++;
        } else {
            pTrack->lowAngleFrame = 0;
        }

        if (pTrack->lowAngleFrame > pThis->minLowAngleFrame) {
            pTrack->readyLevel = 2;
        } else {
            pTrack->readyLevel = 1;
        }

        if (pTrack->unsteadyFrame < 120 && held) {
            pThis->SetPhase(RPBowSwingTrack::EPhase_Ready);
            pThis->track.isStarted = true;
        }
        break;
    }

    case RPBowSwingTrack::EPhase_Ready: {
        bool isSteady = true;
        f32 angle = pThis->pHistory->Angle(0);
        f32 prevAngle = pThis->pHistory->Angle(1);

        if (Abs(angle - prevAngle) >
            GetParam()->readyAngleStep) {
            isSteady = false;
        } else {
            for (int i = 0; i < GetFrameParam()->readyFrames; i++) {
                if (nw4r::math::VEC3Len(&pThis->pHistory->Diff(i)) >
                    GetParam()->readyDiff) {
                    isSteady = false;
                    break;
                }
            }
        }

        if (angle > 0.0f || !isSteady) {
            pThis->SetPhase(RPBowSwingTrack::EPhase_Backswing);
        }

        if (isSteady) {
            f32 newAngle = pThis->pHistory->Angle(0);
            pTrack->prevAngle = pTrack->angle;
            pTrack->angle = newAngle;
        }
        pTrack->shownAngle = pTrack->angle;

        if (!held && !pTrack->isReleased) {
            pTrack->releaseAngle = pTrack->angle;
            pTrack->isReleased = true;
            pThis->SetPhase(RPBowSwingTrack::EPhase_Released);
            pTrack->speed = 0.0f;
        }
        break;
    }

    case RPBowSwingTrack::EPhase_Backswing: {
        if (pTrack->phaseFrame == 0) {
            pTrack->startAngle = pTrack->angle;
            pTrack->swingRate = 0.0f;
            pTrack->swingAccel = 0.0f;
            pTrack->swingScale = 1.0f;
            pTrack->field_0x30 = pTrack->angle;
        }

        nw4r::math::VEC3 swingAcc = pThis->pHistory->GetFiltered(0);
        f32 accel = Abs(nw4r::math::VEC3Len(&swingAcc) - 1.0f);
        accel *= GetParam()->swingAccelRate;
        pTrack->swingAccel += 0.2f * (accel - pTrack->swingAccel);
        if (pTrack->phaseFrame == 0) {
            f32 step = pTrack->angle - pTrack->prevAngle;
            if (step < 0.0f) {
                step = 0.0f;
            }
            pTrack->swingAccel = step;
        }

        if (pTrack->angle > 1.570795f) {
            pTrack->swingScale -= GetParam()->swingScaleStep;
        }
        if (pTrack->swingScale < 0.0f) {
            pTrack->swingScale = 0.0f;
        }

        pTrack->swingRate += pTrack->swingAccel;
        if (pTrack->swingRate > 1.0f) {
            pTrack->swingRate = 1.0f;
        }
        pTrack->angle += pTrack->swingScale *
                         (pTrack->swingRate * GetParam()->swingAngleRate);

        nw4r::math::VEC3 forceAcc = pThis->pHistory->GetFiltered(0);
        f32 force = Abs(nw4r::math::VEC3Len(&forceAcc) - 1.0f);

        // Look for a peak of the acceleration, then for the low after it.
        // The second search only counts peaks above 1.5 G.
        for (int i = 0; i < 2; i++) {
            f32 minPeak;
            if (i == 1) {
                minPeak = 1.5f;
            } else {
                minPeak = 0.0f;
            }

            if (pTrack->peakState[i] == 0 &&
                pThis->pHistory->RawLen(1) > minPeak) {
                if (pThis->pHistory->RawLen(1) >= pThis->pHistory->RawLen(0) &&
                    pThis->pHistory->RawLen(1) > pThis->pHistory->RawLen(2)) {
                    pTrack->peakState[i]++;
                }
            } else if (pTrack->peakState[i] == 1 &&
                       (pThis->pHistory->RawLen(1) < 0.9f * pTrack->maxAcc ||
                        i == 0)) {
                if (pThis->pHistory->RawLen(1) <= pThis->pHistory->RawLen(0) &&
                    pThis->pHistory->RawLen(1) < pThis->pHistory->RawLen(2)) {
                    pTrack->peakState[i]++;
                }
            }
        }

        if (pTrack->swingScale < 1.0f && pTrack->peakType == 0) {
            if (pTrack->maxAcc > 1.6f) {
                pTrack->peakType = 2;
            } else {
                pTrack->peakType = 1;
            }
        }

        if (pTrack->maxAcc < pThis->pHistory->RawLen(0)) {
            pTrack->maxAcc = pThis->pHistory->RawLen(0);
        }

        bool isPeakDone = false;
        if (pTrack->peakType != 0 &&
            pTrack->peakState[pTrack->peakType - 1] >= 2) {
            isPeakDone = true;
        }

        if (pTrack->swingScale < 0.3f && isPeakDone) {
            if (force > 0.8f && Abs(pThis->pHistory->Raw(0).x) < 3.5 &&
                Abs(pThis->pHistory->Raw(0).y) < 3.5 &&
                Abs(pThis->pHistory->Raw(0).z) < 3.5) {
                pThis->SetPhase(RPBowSwingTrack::EPhase_Forward);
                pTrack->topAngle = pTrack->angle;
            }

            if (Abs(pThis->pHistory->Raw(2).x) < 3.5 &&
                Abs(pThis->pHistory->Raw(2).y) < 3.5 &&
                Abs(pThis->pHistory->Raw(2).z) < 3.5 &&
                Abs(pThis->pHistory->Raw(1).x) < 3.5 &&
                Abs(pThis->pHistory->Raw(1).y) < 3.5 &&
                Abs(pThis->pHistory->Raw(1).z) < 3.5 &&
                Abs(pThis->pHistory->Raw(0).x) < 3.5 &&
                Abs(pThis->pHistory->Raw(0).y) < 3.5 &&
                Abs(pThis->pHistory->Raw(0).z) < 3.5 &&
                nw4r::math::VEC3Len(&pThis->pHistory->Diff(0)) >
                    GetParam()->topDiff) {
                pThis->SetPhase(RPBowSwingTrack::EPhase_Forward);
                pTrack->isStillTop = true;
                pTrack->topAngle = pTrack->angle;
            }
        }

        pTrack->shownAngle = pTrack->angle;

        if (!held && !pTrack->isReleased) {
            pTrack->releaseAngle = pTrack->angle;
            pTrack->isReleased = true;
            pThis->SetPhase(RPBowSwingTrack::EPhase_Released);
            pTrack->speed = pThis->pHistory->RawLen(0);
            pTrack->isEarlyRelease = true;
        }
        break;
    }

    case RPBowSwingTrack::EPhase_Top: {
        f32 angle = pThis->pHistory->Angle(0);
        f32 prevAngle = pThis->pHistory->Angle(1);
        f32 step = Abs(angle - prevAngle);

        if (nw4r::math::VEC3Len(&pThis->pHistory->Diff(0)) >
                GetParam()->topMaxDiff ||
            step > GetParam()->topAngleStep) {
            pThis->SetPhase(RPBowSwingTrack::EPhase_Forward);
            pTrack->field_0x34 = 0;
        }

        pTrack->shownAngle = pTrack->angle;
        break;
    }

    case RPBowSwingTrack::EPhase_Forward: {
        f32 step = 0.0f;
        for (int i = 0; i < 32; i++) {
            if (pThis->pHistory->Raw(i).x < 3.5 &&
                pThis->pHistory->Raw(i).y < 3.5 &&
                pThis->pHistory->Raw(i).z < 3.5) {
                nw4r::math::VEC3 forwardAcc = pThis->pHistory->GetFiltered(i);
                step = Abs(nw4r::math::VEC3Len(&forwardAcc) - 1.0f);
                step *= GetParam()->forwardAngleRate;
                break;
            }
        }

        pTrack->angle -= step;
        if (pTrack->angle < -1.2217295f) {
            pTrack->angle = -1.2217295f;
        }

        if (!held && !pTrack->isReleased) {
            pTrack->isReleased = true;
            pTrack->releaseAngle = pTrack->angle;
            pTrack->releaseFrame = 1;
        }

        if (pTrack->field_0x34 == 0 && pTrack->isReleased) {
            pThis->pHistory->Save();
            fn_801C67B8(pThis->pHistory, pThis->releaseSlope0,
                        pThis->releaseSlope1, pThis->releaseExtra);
            pThis->SetPhase(RPBowSwingTrack::EPhase_Released);

            f32 maxLen = nw4r::math::VEC3Len(&pThis->pHistory->Filtered(0));
            pTrack->speed = 0.0f;
            for (int i = 0; i < 6; i++) {
                f32 len = nw4r::math::VEC3Len(&pThis->pHistory->Filtered(i));
                if (maxLen < len) {
                    maxLen = len;
                }
                pTrack->speed +=
                    nw4r::math::VEC3Len(&pThis->pHistory->Filtered(i));
            }
            pTrack->speed = maxLen;

            // Areas that the acceleration swept in each direction
            f32 areas[2] = {0.0f, 0.0f};
            for (int i = 0; i < pThis->areaFrames; i++) {
                nw4r::math::VEC2 a(pThis->pHistory->Filtered(i).y,
                                   pThis->pHistory->Filtered(i).z);
                nw4r::math::VEC2 b(pThis->pHistory->Filtered(i + 1).y,
                                   pThis->pHistory->Filtered(i + 1).z);
                f32 area = Cross(a, b);
                if (area < 0.0f) {
                    areas[0] -= area;
                } else {
                    areas[1] += area;
                }
            }

            // A swing in the wrong direction, or one that hardly moved,
            // has no speed
            if ((areas[1] - areas[0]) / pTrack->speed / pThis->areaFrames <
                pThis->minArea) {
                pTrack->speed = 0.0f;
            }
            if (pTrack->movingFrame < pThis->minMovingFrame &&
                pTrack->isRestAngleLow) {
                pTrack->speed = 0.0f;
            }
            pTrack->releaseMovingFrame = pTrack->movingFrame;

            pThis->pHistory->Restore();
        }

        pTrack->shownAngle = pTrack->angle;
        break;
    }
    }

    pTrack->phaseFrame++;

    if (pTrack->phase >= RPBowSwingTrack::EPhase_Forward) {
        pTrack->forwardFrame++;

        if (pTrack->releaseFrame > 2 && !pThis->pHistory->IsSpiking()) {
            f32 maxLen = 0.0f;
            pTrack->areaNegative = pTrack->areaPositive = 0.0f;
            pTrack->maxNegativeX = 0.0f;
            pTrack->maxPositiveX = 0.0f;

            for (int i = 0; i < pTrack->releaseFrame; i++) {
                f32 len = nw4r::math::VEC3Len(&pThis->pHistory->Filtered(i));
                if (maxLen < len) {
                    maxLen = len;
                }
            }

            for (int i = 0; i < pTrack->releaseFrame; i++) {
                nw4r::math::VEC2 a(pThis->pHistory->Filtered(i).x,
                                   pThis->pHistory->Filtered(i).z);
                nw4r::math::VEC2 b(pThis->pHistory->Filtered(i + 1).x,
                                   pThis->pHistory->Filtered(i + 1).z);
                f32 area = Cross(a, b);
                if (area < 0.0f) {
                    pTrack->areaNegative -= area;
                } else {
                    pTrack->areaPositive += area;
                }

                if (a.x < 0.0f && -a.x > pTrack->maxNegativeX) {
                    pTrack->maxNegativeX = -a.x;
                }
                if (a.x > 0.0f && a.x > pTrack->maxPositiveX) {
                    pTrack->maxPositiveX = a.x;
                }
            }

            pTrack->areaNegative /= maxLen;
            pTrack->areaPositive /= maxLen;
        }
    }

    pThis->pHistory->Roll(0);

    if (pTrack->releaseFrame != 0) {
        if (pTrack->releaseFrame >= pThis->twistFramesAfter &&
            !pTrack->isPowerReady && !pThis->pHistory->IsSpiking()) {
            int num = GetTwistFrames(pThis);
            pTrack->twist = 0.0f;
            pTrack->sideSum = 0.0f;
            pTrack->sideDiffSum = 0.0f;

            f32 values[32];
            f32 diffs[32];
            for (int i = 0; i < num; i++) {
                values[i] = Abs(pThis->pHistory->Filtered(i).x);
                diffs[i] = Abs(pThis->pHistory->Filtered(i).x -
                                     pThis->pHistory->Filtered(i + 1).x);
            }

            // Largest values first
            for (int i = 0; i < num - 1; i++) {
                for (int j = i + 1; j < num; j++) {
                    if (values[i] < values[j]) {
                        f32 temp = values[i];
                        values[i] = values[j];
                        values[j] = temp;
                    }
                    if (diffs[i] < diffs[j]) {
                        f32 temp = diffs[i];
                        diffs[i] = diffs[j];
                        diffs[j] = temp;
                    }
                }
            }

            for (int i = 0; i < pThis->twistSampleNum; i++) {
                pTrack->twist += pThis->sideWeight * values[i] +
                                 pThis->sideDiffWeight * diffs[i];
                pTrack->sideSum += values[i];
                pTrack->sideDiffSum += diffs[i];
            }
            pTrack->twist *= 1.0f / pThis->twistSampleNum;
            pTrack->twist /= pTrack->speed;
            pTrack->isPowerReady = true;
        }

        pTrack->releaseFrame++;
    }

    if (pTrack->isPowerReady && !pTrack->isSideReady &&
        pTrack->releaseFrame < GetFrameParam()->sideFrames) {
        bool isStill = true;
        for (int i = 0; i < GetFrameParam()->sideStillFrames; i++) {
            if (nw4r::math::VEC3Len(&pThis->pHistory->Diff(i)) >
                GetParam()->sideStillDiff) {
                isStill = false;
                break;
            }
        }

        if (isStill) {
            f32 roll = pThis->pHistory->Roll(0);
            f32 degrees = RPBowAccAnalyzer_RadToDeg(roll);
            f32 len = std::sqrt(static_cast<f64>(
                pThis->pHistory->Raw(0).x * pThis->pHistory->Raw(0).x +
                pThis->pHistory->Raw(0).y * pThis->pHistory->Raw(0).y));

            pTrack->side = RPBowSwingTrack::ESide_None;
            if (len > GetParam()->minSideAcc) {
                if (!leftHanded) {
                    degrees = -degrees;
                }
                if (pThis->checkTurned && degrees >= GetParam()->turnedMin &&
                    degrees < GetParam()->turnedMax) {
                    pTrack->side = RPBowSwingTrack::ESide_Turned;
                }
                if (!leftHanded) {
                    if (pTrack->side == RPBowSwingTrack::ESide_A) {
                        pTrack->side = RPBowSwingTrack::ESide_B;
                    } else if (pTrack->side == RPBowSwingTrack::ESide_B) {
                        pTrack->side = RPBowSwingTrack::ESide_A;
                    }
                }
            }
            pTrack->isSideReady = true;
        }
    }

    if (pTrack->releaseFrame == GetFrameParam()->sideFrames &&
        !pTrack->isSideReady) {
        pTrack->side = RPBowSwingTrack::ESide_None;
        pTrack->isSideReady = true;
    }

    pTrack->isHeld = held;

    // The result of this check is unused
    for (int i = 0; i < GetFrameParam()->sideStillFrames; i++) {
        if (nw4r::math::VEC3Len(&pThis->pHistory->Diff(i)) >
            GetParam()->sideStillDiff) {
            break;
        }
    }

    if (pThis->pOwner != NULL) {
        for (int i = 0; i < 64; i++) {
            DrawSample(pThis->pHistory->Raw(i).x, pThis->pHistory->Raw(i).y,
                       pThis->pHistory->Raw(i).z);
        }
    }

    return &pThis->active;
}

/**
 * @brief Converts an angle to degrees
 * @note The linker strips this function, because its only call is inlined. Its
 * place in the file sets the order of the constants.
 */
f32 RPBowAccAnalyzer_RadToDeg(f32 rad) {
    return 180.0f * rad / 3.14159f;
}

/**
 * @brief Tells whether a spike of the history is unfinished
 */
bool fn_8031C3C0(RPBowAccAnalyzer* pThis) {
    return pThis->pHistory->IsSpiking();
}

/**
 * @brief Gets the swing result for a few frames after the release
 */
bool fn_8031C388(RPBowAccAnalyzer* pThis, f32* pWeight, int* pResult) {
    if (pThis->track.releaseFrame != 0 &&
        pThis->track.releaseFrame < pThis->endFrame) {
        *pWeight = 1.0f;
        *pResult = pThis->result;
        return true;
    }

    return false;
}

} // extern "C"
