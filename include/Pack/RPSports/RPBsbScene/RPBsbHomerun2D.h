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
 * @brief Shows the results of the home run training
 */
class RPBsbHomerun2D : public RPUtlObject {
public:
    RPBsbHomerun2D();
    virtual ~RPBsbHomerun2D(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18
    virtual BOOL VF_0x1C(); // at 0x1C
    virtual void VF_0x24(); // at 0x24

    void Show(int ballNum);
    void PlayOff(int idx);
    void PlayHit(bool big, int idx);
    void Hide();

public:
    RPBsbLytHomerun* mpLyt; // at 0x14

private:
    int mStep;     // at 0x18
    f32 mAlpha;    // at 0x1C
    int mBallNum;  // at 0x20
};

//! @}

#endif
