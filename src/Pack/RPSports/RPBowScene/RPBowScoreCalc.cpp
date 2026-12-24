#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// It turns the scores of the games into the skill level of a player and the
// score of the fitness test.

static inline int GetFallenPinCount(const PinStatus& rPins) {
    return rPins.pinCount - rPins.getStandingPinCount();
}

extern "C" {

/**
 * @brief Sets the default skill weights
 */
void RPBowScoreCalcInit(RPBowScoreManager* pMgr) {
    pMgr->mSkillKeep = 0.99f;
    pMgr->mPinScale = 10.0f;
    pMgr->mPinWeight = 2.0f;
    pMgr->mScoreKeep = 0.97f;
    pMgr->mScoreWeight = 0.3f;
}

/**
 * @brief Gets the skill level of a player after a normal game
 * @details Each throw keeps 99% of the skill and adds a fifth of the square of
 * the number of pins it knocked down. Then the total score counts too.
 *
 * @param playerIdx Player
 * @param currentSkill Skill level before this game
 */
f32 RPBowScoreCalcGetSkill(RPBowScoreManager* pMgr, int playerIdx,
                           f32 currentSkill) {
    f32 skill = currentSkill;
    for (int round = 0; round <= pMgr->lastRound; round++) {
        for (int i = 0; i < 3; i++) {
            if (!pMgr->playerFrames[playerIdx][round].throws[i]) {
                continue;
            }

            // After a strike or a spare the pins are set up again
            int knocked;
            if (i == 0 || pMgr->playerFrames[playerIdx][round]
                                  .pins[i - 1]
                                  .getStandingPinCount() == 0) {
                knocked = GetFallenPinCount(
                    pMgr->playerFrames[playerIdx][round].pins[i]);
            } else {
                knocked = pMgr->playerFrames[playerIdx][round]
                              .pins[i - 1]
                              .getStandingPinCount() -
                          pMgr->playerFrames[playerIdx][round]
                              .pins[i]
                              .getStandingPinCount();
            }

            skill = skill * pMgr->mSkillKeep +
                    pMgr->mPinWeight *
                        ((f32)knocked * (f32)knocked / pMgr->mPinScale);
        }
    }

    // The sum of the frames is the final score
    int total = 0;
    for (int round = 0; round <= pMgr->lastRound; round++) {
        total += pMgr->playerFrames[playerIdx][round].roundScore;
    }

    return skill * pMgr->mScoreKeep + total * pMgr->mScoreWeight;
}

/**
 * @brief Calculates the fitness score of Spin Control or Picking Up Spares
 * @details 40 points for each cleared stage, and 10 for each stage of the
 * longest run without a miss. A run that starts with the last throw does not
 * count.
 *
 * @return The score, which is also stored
 */
f32 RPBowScoreCalcSetChallengeFitness(RPBowSkillRecord* pRecord) {
    RPBowSkillFlags* pFlags = &pRecord->mFlags;
    int clearNum = 0;
    int bonus = 0;

    for (int i = 0; i < pFlags->throwNum; i++) {
        if (pFlags->flags[i]) {
            // A game ends at 20 clears at the latest, so add is always set. Only
            // the debug menu can make it longer.
            int add;
            clearNum++;

            if (clearNum >= 1 && clearNum <= 5) {
                add = 50;
            }
            if (clearNum >= 6 && clearNum <= 10) {
                add = 50;
            }
            if (clearNum >= 11 && clearNum <= 15) {
                add = 50;
            }
            if (clearNum >= 16 && clearNum <= 20) {
                add = 50;
            }

            bonus += add;
        }
    }

    // Longest run without a miss
    int best = 0;
    int run;
    for (int i = 0; i < pFlags->throwNum - 1; i++) {
        if (pFlags->flags[i]) {
            run = 1;
            for (i++; i < pFlags->throwNum; i++) {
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
    pRecord->mChallengeFitness = score;
    return score;
}

/**
 * @brief Calculates the fitness score of Power Throws, 1000 at most
 */
void RPBowScoreCalcSetNagitaoshiFitness(RPBowSkillRecord* pRecord) {
    f32 value = 1.2f * pRecord->mNagitaoshiTotal;
    if (value > 1000.0f) {
        value = 1000.0f;
    }
    pRecord->mNagitaoshiFitness = value;
}

} // extern "C"
