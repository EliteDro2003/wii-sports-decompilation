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
     * @param sport Sport (see RPSportsPlayer::mSport)
     * @param game Training game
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

        for (int i = EMedal_Bronze; i < EMedal_Max; i++) {
            mScores[i].mSport.value = mSport;
            mScores[i].mMode.value = 0;
            mScores[i].mGame.value = mGame;
        }
    }

    /**
     * @brief Gets the score needed for a medal
     *
     * @param medal Medal
     */
    RPSportsScore GetScore(int medal) DECOMP_DONT_INLINE;

    /**
     * @brief Gets the medal that a training score earns
     *
     * @param rScore Training score
     */
    static s32 GetMedal(const RPSportsScore& rScore);

private:
    //! Number of training games
    static const int DATA_NUM = 15;
    static RPSportsMedalScoreData sData[DATA_NUM];

    //! Sport
    s32 mSport; // at 0x0
    //! Training game
    s32 mGame; // at 0x4
    //! Score needed for each medal
    RPSportsScore mScores[EMedal_Max]; // at 0x8
};

//! @}

#endif
