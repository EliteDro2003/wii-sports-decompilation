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
 * @brief Shows how far a ball has flown
 */
class RPBsbFeet2D : public RPUtlObject {
public:
    RPBsbFeet2D(f32 scale, RPBsbBall* pBall,
                const nw4r::math::VEC3& rBasePos);
    virtual ~RPBsbFeet2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual void VF_0x24(); // at 0x24

    void Show();
    /**
     * @brief Stops measuring and shows a fixed distance
     */
    void SetFeet(int feet);
    void Hide();

public:
    RPBsbLytCommon* mpLyt; // at 0x14

private:
    int mStep;                 // at 0x18
    f32 mAlpha;                // at 0x1C
    f32 mScale;                // at 0x20
    int mFeet;                 // at 0x24
    RPBsbBall* mpBall;         // at 0x28
    nw4r::math::VEC3 mBasePos; // at 0x2C
};

//! @}

#endif
