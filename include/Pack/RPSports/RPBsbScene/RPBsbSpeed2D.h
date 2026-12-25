#ifndef RP_SPORTS_BSB_SPEED_2D_H
#define RP_SPORTS_BSB_SPEED_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytCommon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the speed and the name of a pitch for two seconds
 * @details The match and the home run training own one. It only runs the
 * times, RPBsbLytCommon has the texts. Show puts it into the list of objects,
 * and it takes itself out at the end.
 */
class RPBsbSpeed2D : public RPUtlObject {
private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_In,   //!< Short delay, then starts to show the layout
        EStep_Show, //!< Waits for the timer, then starts to hide the layout
        EStep_Out,  //!< Waits until mAlpha has run down
        EStep_End,
    };

public:
    RPBsbSpeed2D();
    virtual ~RPBsbSpeed2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

    void Show(f32 speed, int type);

public:
    RPBsbLytCommon* mpLyt; // at 0x14, set by the sequence

private:
    int mStep;    // at 0x18, EStep
    int mTimer;   // at 0x1C, frames left in EStep_Show
    f32 mAlpha;   // at 0x20, never drawn, only times EStep_In and EStep_Out
    int mSpeed;   // at 0x24, in km/h or mph
    int mType;    // at 0x28, RPBsbPitchParam::EType
    bool mIsFast; // at 0x2C, always false
};

//! @}

#endif
