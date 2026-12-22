#ifndef RP_SPORTS_BSB_CAMERA_H
#define RP_SPORTS_BSB_CAMERA_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbCameraData;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Moves the camera of one view
 */
class RPBsbCamera : public RPUtlBaseSequence, public RPUtlObject {
public:
    RPBsbCamera(RPBsbCameraData* pData, const nw4r::math::VEC3& rPos, int view);
    virtual ~RPBsbCamera(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void VF_0xC();  // at 0x40
    virtual void VF_0x10(); // at 0x44
    virtual void VF_0x14(); // at 0x48
    virtual BOOL VF_0x18(); // at 0x4C
    virtual BOOL VF_0x20(); // at 0x50
    virtual void VF_0x24(); // at 0x54

    // TODO: The virtual functions from 0x58 on are pairs of state functions.
    // They are not named yet.

private:
    char UNK_0x40[0x3B4 - 0x40];
};

//! @}

#endif
