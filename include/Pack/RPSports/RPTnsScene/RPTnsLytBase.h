#ifndef RP_SPORTS_TNS_LYT_BASE_H
#define RP_SPORTS_TNS_LYT_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// NOTE: No official symbols exist for this class. Names are guesses, and so is
// the name of its source file.

/**
 * @brief Base class for the Tennis layouts
 * @details The layout manager calls the non-virtual functions, which run the
 * matching On* event of the layout. Nothing but the resource load runs before
 * the first reset.
 *
 * Both Calculate and Update run from the scene's OnCalculate. Calculate runs
 * first, as part of the game logic step, which the scene skips while it is
 * stopped. Update always runs, and is where layouts call RPSysLayout::calc.
 */
class RPTnsLytBase : public RP_DEBUG_STUB_2 {
public:
    RPTnsLytBase();
    virtual ~RPTnsLytBase() {} // at 0x8

    virtual void OnLoadResource();     // at 0xC
    virtual void OnReset();            // at 0x10
    virtual void OnCalculate();        // at 0x14
    virtual void OnUpdate();           // at 0x18
    virtual void OnDraw();             // at 0x1C
    /**
     * @brief Runs when the game is paused or continued
     *
     * @param arg Whether the pause starts
     */
    // at 0x20
    virtual void OnDebugDraw(u32 /* arg */) {}

    void LoadResource();
    void Reset();
    void Calculate();
    void Update();
    void Draw();

    /**
     * @brief Stops the layout until the next reset
     */
    void Disable() {
        mIsReset = FALSE;
    }

private:
    //! Whether the layout has been reset at least once
    BOOL mIsReset; // at 0x4
};

//! @}

#endif
