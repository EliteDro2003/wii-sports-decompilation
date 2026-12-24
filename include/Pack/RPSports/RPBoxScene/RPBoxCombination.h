#ifndef RP_SPORTS_BOX_COMBINATION_H
#define RP_SPORTS_BOX_COMBINATION_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Counts punches that land in a row
 */
class RPBoxCombination {
public:
    //! Highest count that shortens the time limit
    static const int COUNT_MAX = 6;
    //! No punch counted yet
    static const RPBoxSide SIDE_NONE = RPBoxSide_Max;

private:
    u16 mCount;     // at 0x0
    f32 mTimer;     // at 0x4
    u16 mTimeLimit; // at 0x8
    f32 mTimeRatio; // at 0xC
    u16 mTotal;     // at 0x10
    RPBoxSide mSide; // at 0x14, arm of the last punch (guess)

public:
    RPBoxCombination();
    virtual ~RPBoxCombination() {} // at 0x8

    void LoadResource();
    void Reset();
    void Calc();

    /**
     * @brief Ends the combination if it belongs to a side
     */
    void Clear(int side);
    /**
     * @brief Counts a punch and restarts the time limit
     */
    void Add(int side);

    f32 GetTimeRatio() const {
        return mTimeRatio;
    }
    // NOTE: Name is a guess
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
