#ifndef RP_SPORTS_BSB_AREA_HIT_2D_H
#define RP_SPORTS_BSB_AREA_HIT_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytAreaHit;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows the results of the hit-the-area training
 * @details RPBsbSequenceUchiwake owns it and calls Show at the start, PlayOff
 * and PlayHit for each pitch, and Hide at the end. The layout has one mark per
 * pitch, and this class starts its animations. It is in the list of objects
 * from Show until about 10 frames after Hide.
 */
class RPBsbAreaHit2D : public RPUtlObject {
public:
    RPBsbAreaHit2D();
    virtual ~RPBsbAreaHit2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

    void Show();
    void PlayOff(int idx);
    void PlayHit(int idx, int type);
    void Hide();

private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_In,   //!< Starts the layout
        EStep_Show, //!< Waits for Hide
        EStep_Out,  //!< Starts to hide the layout
        EStep_Fade, //!< Waits about 10 frames, then ends
    };

public:
    RPBsbLytAreaHit* mpLyt; // at 0x14

private:
    int mStep;    // at 0x18
    f32 mAlpha;   // at 0x1C, goes from 1 to 0 in EStep_Fade, not drawn with
    int mBallNum; // at 0x20, never read
};

//! @}

#endif
