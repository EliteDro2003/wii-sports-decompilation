#ifndef RP_SPORTS_COMMON_LAYOUT_BASE_H
#define RP_SPORTS_COMMON_LAYOUT_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_sports
//! @{

// NOTE: The names of the class and the struct are guesses.

/**
 * @brief State of the game that the layouts get in Calc
 * @details Golf extends it with RPGolLayoutArg. Bowling passes its SceneContext
 * instead, which starts with the same members. A total is relative to par in
 * golf, and a number of points in bowling.
 */
struct RPSportsLayoutArg {
    s32 player;        // at 0x0, current player
    s32 playerNum;     // at 0x4
    s32 totals[4];     // at 0x8, by player, for the scorecard
    bool isNewBest[4]; // at 0x18, whether the total is a new record
    bool noRanking;    // at 0x1C, golf: true on the first hole
    s32 scores[4];     // at 0x20, by player, to par, for the ranking in golf
    s32 timer;         // at 0x30, frames, for the player change in bowling
};

/**
 * @brief Base class of the layouts that are shown during Golf and Bowling
 * @details RPGolLayoutManager and RPBowLayoutManager own the layouts. A manager
 * calls Configure and Init once. Each frame it passes the wish to open or close
 * with SetOpen, and updates and draws the active layouts. It drops a layout
 * after IsClosed says so.
 */
class RPSportsLayoutBase {
public:
    RPSportsLayoutBase() : mIsOpen(false) {}

    /**
     * @brief Creates what the layout needs before Init, such as Mii icons
     */
    virtual void Configure() {} // at 0x8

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

    /**
     * @brief Draws a second part of the layout, after Draw in the same view
     * @details Only the Bowling score uses it, for the frames.
     * RPBowLayoutManager can also draw this part alone, to capture it in a
     * texture.
     */
    virtual void DrawOver() {} // at 0x1C
    /**
     * @brief Draws the parts that go into a second view of the manager
     */
    virtual void DrawFrontView() {} // at 0x20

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

    // The use is unknown. No layout overrides it, and only Bowling calls it
    virtual bool VF_0x2C() { // at 0x2C
        return true;
    }

    /**
     * @brief Sets the draw scene for the effects (RPSysEffect) of the layout
     */
    void SetEffectScene(u32 scene) {
        mEffectScene = scene;
    }

protected:
    bool mIsOpen;     // at 0x4
    u32 mEffectScene; // at 0x8
};

//! @}

#endif
