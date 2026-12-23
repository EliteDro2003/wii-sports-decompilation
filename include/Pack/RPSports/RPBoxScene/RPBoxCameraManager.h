#ifndef RP_SPORTS_BOX_CAMERA_MANAGER_H
#define RP_SPORTS_BOX_CAMERA_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxCameraDemo;
class RPGrpCamera;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owns the cameras of the scene
 * @details The camera classes are in the same unit.
 */
class RPBoxCameraManager : public RP_DEBUG_STUB_6 {
public:
    RPBoxCameraManager();
    // Implicit destructor, at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

public:
    RPBoxCameraDemo* mpDemo;       // at 0x10, intro, down and result scenes
    RPBoxCameraDemo* mpReplay;     // at 0x14
    RPBoxCameraDemo* unk18;        // at 0x18, camera of the first view
    RPBoxCameraDemo* mpSplits[2];  // at 0x1C, cameras of the halves
};

//! @}

#endif
