#ifndef RP_SPORTS_BOX_COMBINATION_H
#define RP_SPORTS_BOX_COMBINATION_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Counts the punches of a boxer that land in a row
 * @details Each RPBoxBoxer owns one. A punch counts when it hits the head, the
 * body, a sandbag or a mitt that is held out. The next one has to follow with
 * the other arm within a time limit, which gets shorter as the count goes up. A
 * miss, a blocked punch, or a punch of the opponent that hits or is blocked
 * ends the combination.
 *
 * RPBoxArm uses it to aim: the more time is left, the more the next punch aims
 * by itself.
 */
class RPBoxCombination {
public:
    //! Highest count, the time limit gets no shorter after it
    static const int COUNT_MAX = 6;
    //! No punch counted yet
    static const RPBoxSide SIDE_NONE = RPBoxSide_Max;

private:
    u16 mCount;      // at 0x0
    f32 mTimer;      // at 0x4, game frames that are left
    u16 mTimeLimit;  // at 0x8, where mTimer started
    f32 mTimeRatio;  // at 0xC, mTimer over mTimeLimit
    u16 mTotal;      // at 0x10, count without a limit, never read
    RPBoxSide mSide; // at 0x14, arm of the last punch that counted

public:
    RPBoxCombination();
    virtual ~RPBoxCombination() {} // at 0x8

    void LoadResource();
    void Reset();
    void Calc();

    void Clear(int side);
    void Add(int side);

    /**
     * @brief Gets how much of the time limit is left, 0 without a combination
     */
    f32 GetTimeRatio() const {
        return mTimeRatio;
    }
    BOOL IsSide(int side) const {
        return mSide == side;
    }
    RPBoxSide GetSide() const {
        return mSide;
    }

    u16 GetCount() const {
        return mCount;
    }
};

//! @}

#endif
