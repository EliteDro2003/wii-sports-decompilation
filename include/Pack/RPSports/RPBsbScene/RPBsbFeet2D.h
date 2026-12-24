#ifndef RP_SPORTS_BSB_FEET_2D_H
#define RP_SPORTS_BSB_FEET_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbLytCommon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows how far a ball has flown in the home run training
 * @details RPBsbSequenceHomerun owns it. While it is in the object list, it
 * measures the distance in each frame and gives it to RPBsbLytCommon, which
 * draws the number.
 */
class RPBsbFeet2D : public RPUtlObject {
private:
    /**
     * @brief Values of mStep
     */
    enum EStep {
        EStep_Measure, //!< The distance follows the ball
        EStep_Fixed,   //!< The distance stays the same
        EStep_Out,     //!< Waits until mAlpha is 0, then leaves the list
    };

public:
    /**
     * @param scale Meters per unit of the scene
     * @param pBall Ball to measure
     * @param rBasePos Where the distance starts
     */
    RPBsbFeet2D(f32 scale, RPBsbBall* pBall,
                const nw4r::math::VEC3& rBasePos);
    virtual ~RPBsbFeet2D(); // at 0x8

    virtual void OnConfigure();    // at 0xC
    virtual void OnLoadResource(); // at 0x10
    virtual void OnReset();        // at 0x14
    virtual BOOL OnCalculate();    // at 0x18
    virtual BOOL OnUserDraw();     // at 0x1C
    virtual void OnExit();         // at 0x24

    void Show();
    void SetFeet(int feet);
    void Hide();

public:
    RPBsbLytCommon* mpLyt; // at 0x14, set by the sequence

private:
    int mStep;                 // at 0x18, EStep
    f32 mAlpha;                // at 0x1C, never drawn, only times EStep_Out
    f32 mScale;                // at 0x20, meters per unit
    int mFeet;                 // at 0x24, feet or meters (by region)
    RPBsbBall* mpBall;         // at 0x28
    nw4r::math::VEC3 mBasePos; // at 0x2C
};

//! @}

#endif
