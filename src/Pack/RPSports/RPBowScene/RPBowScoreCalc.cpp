#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

static inline int GetFallenPinCount(const PinStatus& rPins) {
    return rPins.pinCount - rPins.getStandingPinCount();
}

extern "C" {

/**
 * @brief Sets the default skill weights
 */
void fn_8032B3AC(RPBowScoreManager* pMgr) {
    pMgr->mSkillKeep = 0.99f;
    pMgr->mPinScale = 10.0f;
    pMgr->mPinWeight = 2.0f;
    pMgr->mScoreKeep = 0.97f;
    pMgr->mScoreWeight = 0.3f;
}

/**
 * @brief Updates a player's skill from the pins and scores of this game
 *
 * @param pMgr Score manager
 * @param playerIdx Player index
 * @param currentSkill Skill before this game
 * @return New skill
 */
f32 fn_8032AFE4(RPBowScoreManager* pMgr, int playerIdx, f32 currentSkill) {
    f32 skill = currentSkill;
    for (int round = 0; round <= pMgr->field_0x18; round++) {
        for (int i = 0; i < 3; i++) {
            if (!pMgr->playerFrames[playerIdx][round].throws[i]) {
                continue;
            }

            int knocked;
            if (i == 0 || pMgr->playerFrames[playerIdx][round].pins[i - 1].getStandingPinCount() == 0) {
                knocked = GetFallenPinCount(pMgr->playerFrames[playerIdx][round].pins[i]);
            } else {
                knocked = pMgr->playerFrames[playerIdx][round].pins[i - 1].getStandingPinCount() -
                          pMgr->playerFrames[playerIdx][round].pins[i].getStandingPinCount();
            }

            skill = skill * pMgr->mSkillKeep +
                           pMgr->mPinWeight *
                               ((f32)knocked * (f32)knocked / pMgr->mPinScale);
        }
    }

    int total = 0;
    for (int round = 0; round <= pMgr->field_0x18; round++) {
        total += pMgr->playerFrames[playerIdx][round].roundScore;
    }

    return skill * pMgr->mScoreKeep + total * pMgr->mScoreWeight;
}

/**
 * @brief Computes the streak bonus from the flag list
 */
f32 fn_8032AE9C(RPBowSkillRecord* pRecord) {
    RPBowSkillFlags* pFlags = &pRecord->mFlags;
    int streak = 0;
    int bonus = 0;

    for (int i = 0; i < pFlags->numFlags; i++) {
        if (pFlags->flags[i]) {
            int add;
            streak++;

            if (streak >= 1 && streak <= 5) {
                add = 50;
            }
            if (streak >= 6 && streak <= 10) {
                add = 50;
            }
            if (streak >= 11 && streak <= 15) {
                add = 50;
            }
            if (streak >= 16 && streak <= 20) {
                add = 50;
            }

            bonus += add;
        }
    }

    int best = 0;
    int run;
    for (int i = 0; i < pFlags->numFlags - 1; i++) {
        if (pFlags->flags[i]) {
            run = 1;
            for (i++; i < pFlags->numFlags; i++) {
                if (!pFlags->flags[i]) {
                    break;
                }
                run++;
            }

            if (best < run) {
                best = run;
            }
        }
    }

    f32 score = 0.8f * bonus + best * 10;
    pRecord->field_0xDC = score;
    return score;
}

/**
 * @brief Converts the record's raw value to a capped score
 */
void fn_8032AE54(RPBowSkillRecord* pRecord) {
    f32 value = 1.2f * pRecord->field_0xD8;
    if (value > 1000.0f) {
        value = 1000.0f;
    }
    pRecord->field_0x3E0 = value;
}

} // extern "C"
