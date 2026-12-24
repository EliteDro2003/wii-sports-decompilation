#ifndef RP_SPORTS_COMMON_MEDAL_SCORE_DATA_H
#define RP_SPORTS_COMMON_MEDAL_SCORE_DATA_H
#include <Pack/types_pack.h>

#include <RPSports/RPSportsCommon/RPSportsScore.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Scores needed for the medals of one training game
 * (RPSportsMedalScoreData.cpp)
 * @details sData has one object for each training game. RPSportsPlayerMgr looks
 * up the medal when it stores a training result.
 */
class RPSportsMedalScoreData {
public:
    /**
     * @brief Medal
     */
    enum EMedal {
        EMedal_None,
        EMedal_Bronze,
        EMedal_Silver,
        EMedal_Gold,
        EMedal_Platinum,

        EMedal_Max
    };

public:
    /**
     * @brief Constructor
     *
     * @param sport Sport (RPSportsPlayerData::ESport)
     * @param game Training game (0 to 2)
     * @param rPlatinum Score needed for a platinum medal
     * @param rGold Score needed for a gold medal
     * @param rSilver Score needed for a silver medal
     * @param rBronze Score needed for a bronze medal
     */
    RPSportsMedalScoreData(s32 sport, s32 game, const RPSportsScore& rPlatinum,
                           const RPSportsScore& rGold,
                           const RPSportsScore& rSilver,
                           const RPSportsScore& rBronze)
        : mSport(sport), mGame(game) {
        mScores[EMedal_Bronze] = rBronze;
        mScores[EMedal_Silver] = rSilver;
        mScores[EMedal_Gold] = rGold;
        mScores[EMedal_Platinum] = rPlatinum;

        // Mark them as scores of this game. Mode 0 is training
        for (int i = EMedal_Bronze; i < EMedal_Max; i++) {
            mScores[i].mSport.value = mSport;
            mScores[i].mMode.value = 0;
            mScores[i].mGame.value = mGame;
        }
    }

    RPSportsScore GetScore(int medal) DECOMP_DONT_INLINE;
    static s32 GetMedal(const RPSportsScore& rScore);

private:
    //! Number of training games
    static const int DATA_NUM = 15;
    static RPSportsMedalScoreData sData[DATA_NUM];

    //! Sport
    s32 mSport; // at 0x0
    //! Training game
    s32 mGame; // at 0x4
    //! Score needed for each medal (EMedal_None is not used)
    RPSportsScore mScores[EMedal_Max]; // at 0x8
};

//! @}

#endif
