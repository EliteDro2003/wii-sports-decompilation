#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsScore.h>

// The functions are written in reverse address order (-inline deferred).

/**
 * @brief Creates a score of zero that belongs to no game
 */
RPSportsScore::RPSportsScore() {
    mSport.value = 5;
    mMode.value = 3;
    mGame.value = 3;
    mRank = 0;
    mPlayerNo = 0;

    for (int i = 0; i < VALUE_NUM; i++) {
        mValues[i] = 0;
    }
}

/**
 * @brief Creates a score with one value that belongs to no game
 */
RPSportsScore::RPSportsScore(s32 value0) {
    mSport.value = 5;
    mMode.value = 3;
    mGame.value = 3;
    mRank = 0;
    mPlayerNo = 0;

    for (int i = 0; i < VALUE_NUM; i++) {
        mValues[i] = 0;
    }
    mValues[0] = value0;
}

/**
 * @brief Creates a score with two values that belongs to no game
 */
RPSportsScore::RPSportsScore(s32 value0, s32 value1) {
    mSport.value = 5;
    mMode.value = 3;
    mGame.value = 3;
    mRank = 0;
    mPlayerNo = 0;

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

/**
 * @brief Gets the text of a value
 * @details The second training game of Golf has a distance in centimeters. The
 * text shows it with one decimal in meters, or in feet in the American version.
 * There, exactly 300 m becomes 1000 feet.
 *
 * @param idx Index of the value
 * @param[out] pBuffer Text
 * @param maxLen Size of the buffer, in characters
 * @param half Whether to use narrow digits. A distance always has them
 * @return Whether the unit of the number is in the singular
 */
bool RPSportsScore::GetString(int idx, wchar_t* pBuffer, u32 maxLen,
                              bool half) {
    s32 value = mValues[idx];
    bool singular;

    if (mSport.value == RPSportsBaseScene::ESport_Gol &&
        mMode.value == RPSportsBaseScene::EMode_Training && mGame.value == 1) {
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

/**
 * @brief Finds the better one of two scores
 * @details The lower score is better in a normal game of Golf and in its second
 * training game, where it is a distance. In all other games the higher score is
 * better.
 *
 * @param rOld Score of the game that decides the rules
 * @param rNew Score to compare. Its own sport, mode and game are ignored
 * @param[out] pBest Better score. It is rOld if both are equal
 * @return Whether rNew is better
 */
bool RPSportsScore::Compare(const RPSportsScore& rOld,
                            const RPSportsScore& rNew, RPSportsScore* pBest) {
    bool update = false;

    RPSportsScore tmp = rNew;
    tmp.mSport = rOld.mSport;
    tmp.mMode = rOld.mMode;
    tmp.mGame = rOld.mGame;

    switch (tmp.mSport.value) {
    case RPSportsBaseScene::ESport_Tns:
    case RPSportsBaseScene::ESport_Box:
    case RPSportsBaseScene::ESport_Bow:
        if (rOld.mValues[0] < tmp.mValues[0]) {
            update = true;
        }
        break;
    case RPSportsBaseScene::ESport_Bsb:
        if (tmp.mMode.value == RPSportsBaseScene::EMode_Training &&
            tmp.mGame.value == 0) {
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
    case RPSportsBaseScene::ESport_Gol:
        if (tmp.mMode.value == RPSportsBaseScene::EMode_Normal ||
            (tmp.mMode.value == RPSportsBaseScene::EMode_Training &&
             tmp.mGame.value == 1)) {
            if (rOld.mValues[0] > tmp.mValues[0]) {
                update = true;
            }
        } else if (tmp.mMode.value == RPSportsBaseScene::EMode_Training &&
                   rOld.mGame.value == 0) {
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

/**
 * @brief Sorts scores of the same game from the best to the worst and sets
 * their ranks
 * @details Equal scores share a rank, and the next rank counts all of them:
 * 0, 0, 2. A single score keeps the rank that it has.
 *
 * @param pSrc Scores to sort
 * @param[out] pDst Sorted scores, may be the same array
 * @param num Number of scores
 */
void RPSportsScore::Sort(const RPSportsScore* pSrc, RPSportsScore* pDst,
                         int num) {
    int i = 0;
    do {
        pDst[i] = pSrc[i];
    } while (++i < num);

    if (num == 1) {
        return;
    }

    // Bring the best of the remaining scores to each place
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

    // Set the ranks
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

/**
 * @brief Converts a distance to the unit that the game shows
 *
 * @param meters Distance in meters
 * @return Distance in feet in the American version, otherwise in meters
 */
f32 RPSportsScore::ConvertDistance(f32 meters) {
    RPSysProjectLocal* pLocal = RPSysProjectLocal::GetInstance();
    if (pLocal != NULL &&
        pLocal->getRegion() == RPSysProjectLocal::ERegion_NTSC_U) {
        meters = 3.28084f * meters;
    }
    return meters;
}

// NOTE: The linker stripped this function, only its constants are left in
// .sdata2. The name and the body are guesses.
f32 RPSportsScoreStripped(f32 x) {
    return x * 300.0f / 1000.0f;
}
