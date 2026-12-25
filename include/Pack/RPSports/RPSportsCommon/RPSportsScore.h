#ifndef RP_SPORTS_COMMON_SCORE_H
#define RP_SPORTS_COMMON_SCORE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Score of a player in one game
 * @details The meaning of the values depends on the game. The first one decides
 * which score is better. In the first training game of Baseball and of Golf,
 * the second one decides if the first ones are equal.
 */
class RPSportsScore {
public:
    //! Number of values in a score
    static const int VALUE_NUM = 3;

    /**
     * @brief One property of the played game
     * @details The struct is a guess. Compare only matches when the sport, the
     * mode and the game are copied as structs, not as numbers.
     */
    struct Type {
        s32 value; // at 0x0
    };

public:
    RPSportsScore();
    explicit RPSportsScore(s32 value0);
    RPSportsScore(s32 value0, s32 value1);
    virtual ~RPSportsScore(); // at 0x8

    void SetValue(int idx, s32 value);
    s32 GetValue(int idx) const;

    bool GetString(int idx, wchar_t* pBuffer, u32 maxLen, bool half);

    static bool Compare(const RPSportsScore& rOld, const RPSportsScore& rNew,
                        RPSportsScore* pBest);
    static void Sort(const RPSportsScore* pSrc, RPSportsScore* pDst, int num);

    static f32 ConvertDistance(f32 meters);

public:
    //! Sport that the score belongs to (RPSportsBaseScene::ESport, 5 for none)
    Type mSport; // at 0x4
    //! Game mode (RPSportsBaseScene::EMode, 3 for none)
    Type mMode; // at 0x8
    //! Training game of the sport, 0 to 2 (3 for none)
    Type mGame; // at 0xC
    //! Score values
    s32 mValues[VALUE_NUM]; // at 0x10
    //! Rank that Sort sets, 0 for the best. Equal scores share a rank
    s32 mRank; // at 0x1C
    //! Player number, used by RPSportsLytTrainingRanking
    s32 mPlayerNo; // at 0x20
};

//! @}

#endif
