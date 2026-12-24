#ifndef RP_GRAPHICS_PROJECTION_OBJECT_H
#define RP_GRAPHICS_PROJECTION_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpScreen.h>

#include <nw4r/g3d.h>

//! @addtogroup rp_graphics
//! @{

// NOTE: Names with "camera number" are guesses.
/**
 * @brief Extra camera of a model scene, for textures that are projected onto
 * the models
 *
 * It is not used to draw a view. A material can name a camera of the G3D scene
 * by its number, to compute its texture coordinates from it. This object fills
 * such a camera with the one of a scene file (.brres). After
 * AttachProjectionObject, RPGrpModelScene calls Calc when it prepares a frame.
 *
 * Only Bowling uses it, with camera 15.
 */
class RPGrpProjectionObject {
private:
    //! Number of the camera, in the scene file and in the G3D scene
    u8 mCameraNo; // at 0x0
    //! Position and direction of the projection
    RPGrpCamera mCamera; // at 0x4
    //! Shape of the projection
    RPGrpScreen mScreen; // at 0x17C

public:
    RPGrpProjectionObject(u8 cameraNo);

    virtual ~RPGrpProjectionObject() {} // at 0x8

    u8 GetCameraNo() const {
        return mCameraNo;
    }

    void Calc(nw4r::g3d::Camera cam);

    void LoadScnCamera(RPGrpHandle handle, const char* pName, f32 frame = 0.0f);
};

//! @}

#endif
