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
 * @brief Opens the pause menu and carries out the player's choice
 *
 * RPSysSystem creates it, and RPSysCommonObject updates and draws it. A player
 * opens the menu with the Plus button, but only in a game (not in the fitness
 * test) or the course select of Golf, and only while the remote is still, so a
 * swing cannot open it. For that, the manager keeps the acceleration changes of
 * the last half second.
 */
class RPSysPauseMgr {
    RP_SINGLETON_DECL_EX(RPSysPauseMgr);

public:
    void createLayout();
    void init();
    void update();
    void draw();

    /**
     * @brief Tests whether the pause menu is open
     */
    bool isPause() const {
        return mFlags.onBit(cFlag_Pause);
    }

    bool isStable(s32 chan) const;

private:
    enum {
        cFlag_Pause, //!< Pause menu is open
    };

    //! Number of acceleration samples per controller: half a second
    static const int cAccSampleNum = 30;

private:
    bool isPauseEnable(s32 chan) const;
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
