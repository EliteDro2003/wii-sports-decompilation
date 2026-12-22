#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <RPSports/RPSportsCommon/RPSportsScore.h>

// The functions are written in reverse address order (-inline deferred).

RPSportsScore::RPSportsScore() : mSport(5), mMode(3), mGame(3), mRank(0), mUnk20(0) {
    for (int i = 0; i < VALUE_NUM; i++) {
        mValues[i] = 0;
    }
}

RPSportsScore::RPSportsScore(s32 value0)
    : mSport(5), mMode(3), mGame(3), mRank(0), mUnk20(0) {
    for (int i = 0; i < VALUE_NUM; i++) {
        mValues[i] = 0;
    }
    mValues[0] = value0;
}

RPSportsScore::RPSportsScore(s32 value0, s32 value1)
    : mSport(5), mMode(3), mGame(3), mRank(0), mUnk20(0) {
    for (int i = 0; i < VALUE_NUM; i++) {
        mValues[i] = 0;
    }
    mValues[0] = value0;
    mValues[1] = value1;
}

RPSportsScore::~RPSportsScore() {}

s32 RPSportsScore::GetValue(int idx) const {
    return mValues[idx];
}

void RPSportsScore::SetValue(int idx, s32 value) {
    mValues[idx] = value;
}

// TODO: 6 lines differ; the original loads mSport and mValues[idx] after the
// register saves.
bool RPSportsScore::GetString(int idx, wchar_t* pBuffer, u32 maxLen,
                              bool half) {
    s32 value = mValues[idx];
    bool singular;

    if (mSport == 2 && mMode == 0 && mGame == 1) {
        f32 dist = value * 0.01f;

        RPSysProjectLocal* pLocal = RPSysProjectLocal::GetInstance();
        if (pLocal != NULL &&
            pLocal->getRegion() == RPSysProjectLocal::ERegion_NTSC_U) {
            if (dist == 300.0f) {
                dist = 1000.0f;
            } else {
                dist = ConvertDistance(dist);
            }
        }

        singular = RPSysStringUtility::IsSingular(dist) != 0;
        RPSysStringUtility::GetStringHalfSizeNumber(
            dist, 4, 1, pBuffer, maxLen, false,
            RPSysStringUtility::cFillType_HalfWidth);
    } else {
        singular = RPSysStringUtility::IsSingular(value) != 0;

        if (half) {
            RPSysStringUtility::GetStringHalfSizeNumber(value, pBuffer, maxLen,
                                                        false);
        } else {
            RPSysStringUtility::GetStringFullSizeNumber(value, pBuffer, maxLen,
                                                        false);
        }
    }

    return singular;
}

bool RPSportsScore::Compare(const RPSportsScore& rOld,
                            const RPSportsScore& rNew, RPSportsScore* pBest) {
    bool update = false;

    // TODO: the original keeps every store to tmp (b's fields, then a's)
    // but no vtable store; neither the copy nor this form gives that.
    RPSportsScore tmp;
    tmp = rNew;
    tmp.mSport = rOld.mSport;
    tmp.mMode = rOld.mMode;
    tmp.mGame = rOld.mGame;

    switch (tmp.mSport) {
    case 0:
        if (tmp.mMode == 0 && tmp.mGame == 0) {
            if (rOld.mValues[0] < tmp.mValues[0]) {
                update = true;
            } else if (rOld.mValues[0] == tmp.mValues[0] &&
                       rOld.mValues[1] < tmp.mValues[1]) {
                update = true;
            }
        } else if (rOld.mValues[0] < tmp.mValues[0]) {
            update = true;
        }
        break;
    case 1:
    case 3:
    case 4:
        if (rOld.mValues[0] < tmp.mValues[0]) {
            update = true;
        }
        break;
    case 2:
        if (tmp.mMode == 2 || (tmp.mMode == 0 && tmp.mGame == 1)) {
            if (rOld.mValues[0] > tmp.mValues[0]) {
                update = true;
            }
        } else if (tmp.mMode == 0 && rOld.mGame == 0) {
            if (rOld.mValues[0] < tmp.mValues[0]) {
                update = true;
            } else if (rOld.mValues[0] == tmp.mValues[0] &&
                       rOld.mValues[1] < tmp.mValues[1]) {
                update = true;
            }
        } else if (rOld.mValues[0] < tmp.mValues[0]) {
            update = true;
        }
        break;
    default:
        if (rOld.mValues[0] < tmp.mValues[0]) {
            update = true;
        }
        break;
    }

    if (update) {
        *pBest = tmp;
    } else {
        *pBest = rOld;
    }

    return update;
}

void RPSportsScore::Sort(const RPSportsScore* pSrc, RPSportsScore* pDst,
                         int num) {
    int i = 0;
    do {
        pDst[i] = pSrc[i];
    } while (++i < num);

    if (num == 1) {
        return;
    }

    RPSportsScore best;

    i = 0;
    do {
        RPSportsScore& rI = pDst[i];
        int j = i + 1;
        do {
            if (Compare(rI, pDst[j], &best)) {
                for (int k = j; k > i + 1; k--) {
                    pDst[k] = pDst[k - 1];
                }
                pDst[i + 1] = rI;
                rI = best;
            }
        } while (++j < num);
    } while (++i < num - 1);

    int rank = 0;
    pDst[0].mRank = rank;
    RPSportsScore* pPrev = pDst;
    i = 1;
    do {
        rank++;
        if (Compare(pDst[i], *pPrev, &best)) {
            pDst[i].mRank = rank;
        } else {
            pDst[i].mRank = pPrev->mRank;
        }
        pPrev = &pDst[i];
    } while (++i < num);
}

f32 RPSportsScore::ConvertDistance(f32 meters) {
    RPSysProjectLocal* pLocal = RPSysProjectLocal::GetInstance();
    if (pLocal != NULL &&
        pLocal->getRegion() == RPSysProjectLocal::ERegion_NTSC_U) {
        meters = 3.28084f * meters;
    }
    return meters;
}
