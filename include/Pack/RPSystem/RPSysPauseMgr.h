#ifndef RP_SYSTEM_PAUSE_MGR_H
#define RP_SYSTEM_PAUSE_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>

#include <egg/core.h>
#include <egg/prim.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPSysPauseMenu;

/**
 * @brief Pause menu manager
 */
class RPSysPauseMgr {
    RP_SINGLETON_DECL_EX(RPSysPauseMgr);

public:
    /**
     * @brief Loads the pause menu layout
     */
    void createLayout();

    /**
     * @brief Resets the manager state
     */
    void init();

    /**
     * @brief Updates the pause state
     */
    void update();

    /**
     * @brief Draws the pause menu
     */
    void draw();

    /**
     * @brief Tests whether the pause menu is open
     */
    bool isPause() const {
        return mFlags.onBit(cFlag_Pause);
    }

    /**
     * @brief Tests whether the specified controller has been held still
     *
     * @param chan Controller channel
     */
    bool isStable(s32 chan) const;

private:
    enum {
        cFlag_Pause, //!< Pause menu is open
    };

    //! Number of acceleration samples per controller
    static const int cAccSampleNum = 30;

private:
    /**
     * @brief Tests whether the specified controller can open the pause menu
     *
     * @param chan Controller channel
     */
    bool isPauseEnable(s32 chan) const;

    /**
     * @brief Opens the pause menu if a player has requested it
     */
    void checkPauseStart();

private:
    //! State flags
    EGG::TBitFlag<u32> mFlags; // at 0x8
    //! Next acceleration sample to overwrite
    s32 mAccSampleIdx; // at 0xC
    //! Recent acceleration changes of each controller
    f32 mAccSpeed[RP_MAX_CONTROLLERS][cAccSampleNum]; // at 0x10
    //! Pause menu
    RPSysPauseMenu* mpPauseMenu; // at 0x1F0
};

//! @}

#endif
