#ifndef RP_SPORTS_BSB_CAMERA_DATA_H
#define RP_SPORTS_BSB_CAMERA_DATA_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlVec.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpScreen;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Position, target and field of view of a camera
 */
class RPBsbCameraData {
public:
    RPBsbCameraData();
    RPBsbCameraData(int no, const nw4r::math::VEC3& rPos,
                    const nw4r::math::VEC3& rTarget, f32 fovy);
    virtual ~RPBsbCameraData(); // at 0x8

    /**
     * @brief Copies this data to the camera and the screen
     *
     * @param fovyScale Factor for the field of view
     */
    void Apply(f32 fovyScale);

    void SetView(RPGrpCamera* pCamera, RPGrpScreen* pScreen) {
        mpCamera = pCamera;
        mpScreen = pScreen;
    }

public:
    int mNo;                  // at 0x4
    RPUtlVec3 mPos;           // at 0x8
    RPUtlVec3 mUp;            // at 0x14
    RPUtlVec3 mTarget;        // at 0x20
    f32 mFovy;                // at 0x2C
    RPGrpCamera* mpCamera;    // at 0x30
    RPGrpScreen* mpScreen;    // at 0x34
};

//! @}

#endif
