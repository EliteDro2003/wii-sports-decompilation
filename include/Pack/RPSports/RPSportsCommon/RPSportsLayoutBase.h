#ifndef RP_SPORTS_COMMON_LAYOUT_BASE_H
#define RP_SPORTS_COMMON_LAYOUT_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Scene state passed to the layouts' Calc
 * @details The name is not from the game. RPSportsPlayerIntroArg describes
 * the same data.
 */
struct RPSportsLayoutArg {
    s32 player;    // at 0x0
    s32 playerNum; // at 0x4
    s32 totals[4];  // at 0x8
    bool flags[4];  // at 0x18
    bool noRanking; // at 0x1C
    s32 scores[4];  // at 0x20
    s32 timer;      // at 0x30
};

/**
 * @brief Base class of the small pop-up layouts in RPSportsCommon
 * @details The name is not from the game. The empty virtual functions are
 * emitted as weak copies at the end of RPSports_801CCB70.cpp (0x801CD368 to
 * 0x801CD37C). RPSportsChallengeLyt, RPSportsKokeshiLyt and the classes in
 * RPSports_801CCB70.cpp and RPSports_801CD384.cpp derive from it.
 */
class RPSportsLayoutBase {
public:
    virtual void VF_0x08() {} // at 0x8

    /**
     * @brief Builds the layout
     *
     * @param pAccessor Layout resource accessor
     * @param pMessage Message resource
     */
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage) = 0; // at 0xC

    virtual void Reset() = 0; // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg) = 0; // at 0x14
    virtual void Draw() = 0;  // at 0x18

    virtual void VF_0x1C() {} // at 0x1C
    virtual void VF_0x20() {} // at 0x20

    /**
     * @brief Requests the layout to open (true) or close (false)
     */
    virtual void SetOpen(bool open) { // at 0x24
        mIsOpen = open;
    }

    /**
     * @brief Tests whether the layout is closed
     */
    virtual bool IsClosed() = 0; // at 0x28

    virtual bool VF_0x2C() { // at 0x2C
        return true;
    }

protected:
    bool mIsOpen; // at 0x4
    u32 mUnk8;    // at 0x8
};

//! @}

#endif
