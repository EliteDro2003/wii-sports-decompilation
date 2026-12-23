#ifndef RP_SPORTS_BOX_CAMERA_NORMAL_H
#define RP_SPORTS_BOX_CAMERA_NORMAL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera behind a boxer
 */
class RPBoxCameraNormal : public RPBoxCameraBase {
public:
    RPBoxCameraNormal(RPBoxBoxer* pBoxer);
    virtual ~RPBoxCameraNormal() {} // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14

private:
    RPBoxBoxer* mpBoxer; // at 0x220
    int unk224;          // at 0x224
    char unk228[0x4CC - 0x228];
};

//! @}

#endif
