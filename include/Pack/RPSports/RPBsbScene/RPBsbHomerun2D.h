#ifndef RP_SPORTS_BSB_HOMERUN_2D_H
#define RP_SPORTS_BSB_HOMERUN_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytHomerun;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows which balls of the home run training became home runs
 * @details RPBsbSequenceHomerun owns it. RPBsbLytHomerun draws a mark for each
 * of the ten balls. With another number of balls this class does not touch the
 * layout, but the game always uses ten.
 *
 * The index of a ball is the number of balls that are left after it: 9 for the
 * first ball and 0 for the last one.
 */
class RPBsbHomerun2D : public RPUtlObject {
private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_In,       //!< Starts to show the layout
        EStep_Show,     //!< Waits for Hide
        EStep_OutStart, //!< Starts to hide the layout
        EStep_Out,      //!< Waits until mAlpha has run down
        EStep_End,
    };

public:
    RPBsbHomerun2D();
    virtual ~RPBsbHomerun2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

    void Show(int ballNum);
    void PlayOff(int idx);
    void PlayHit(bool big, int idx);
    void Hide();

public:
    RPBsbLytHomerun* mpLyt; // at 0x14, set by the sequence

private:
    int mStep;    // at 0x18, EStep
    f32 mAlpha;   // at 0x1C, never drawn, only times EStep_Out
    int mBallNum; // at 0x20, balls of the game
};

//! @}

#endif
