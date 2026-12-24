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
 * matching On* event of the layout. After Disable, only the load, the reset and
 * OnPause still run, until the next Reset.
 *
 * Both Calculate and Update run once per frame. Calculate comes first. It is
 * part of the game logic, which RPTnsMain and RPTnsScene can stop.
 * Update always runs, and is where layouts call RPSysLayout::calc. Neither of
 * them runs while the pause menu or the HOME Menu is open.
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
     * @brief Runs when a menu (pause or HOME) stops the game, and when the game
     * continues
     *
     * @param enter Whether the game stops
     */
    virtual void OnPause(u32 /* enter */) {} // at 0x20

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
    //! Whether the events run. Reset sets it, and Disable clears it
    BOOL mIsReset; // at 0x4
};

//! @}

#endif
