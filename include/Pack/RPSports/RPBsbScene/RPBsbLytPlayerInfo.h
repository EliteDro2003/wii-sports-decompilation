#ifndef RP_SPORTS_BSB_LYT_PLAYER_INFO_H
#define RP_SPORTS_BSB_LYT_PLAYER_INFO_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLyt.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBatter;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Layout that introduces the next batter (pIBbl_00)
 * @details RPBsbSequenceVs owns it and shows it for a fixed time when the
 * batter changes. It has the batting number, the name, the color of the player,
 * the LEDs of the remote and the results of the last times at bat.
 */
class RPBsbLytPlayerInfo : public RPUtlLyt {
public:
    RPBsbLytPlayerInfo();
    virtual ~RPBsbLytPlayerInfo(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24
    virtual void FindPanes();        // at 0x28

    void Show(RPBsbBatter* pBatter, f32 time);

private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_In,   //!< The layout fades in
        EStep_Show, //!< Waits until mTimer has run down
        EStep_Out,  //!< Not reached, see OnCalculate
        EStep_End,  //!< Not reached
    };

    void SetBatter(RPBsbBatter* pBatter);
    void CalcLed();

private:
    f32 mTimer;       // at 0x2C, frames until the layout closes
    int mStep;        // at 0x30, EStep
    int mPlayer;      // at 0x34, the team, which is also the player number
    bool mIsCpu;      // at 0x38, the batter is in the CPU team
    bool mIsFirstBat; // at 0x39, there are no results to show
};

//! @}

#endif
