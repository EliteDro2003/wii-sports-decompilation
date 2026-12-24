#include <Pack/RPGraphics.h>

#include <nw4r/g3d.h>

/**
 * @brief Constructor
 *
 * @param cameraNo Number of the camera, in the scene file and in the G3D scene
 */
RPGrpProjectionObject::RPGrpProjectionObject(u8 cameraNo)
    : mCameraNo(cameraNo) {
    mCamera.Identity();
    mCamera.SetCameraType(RPGrpCamera::ECameraType_Anm);
}

/**
 * @brief Copies the camera and its projection to a camera of the G3D scene
 */
void RPGrpProjectionObject::Calc(nw4r::g3d::Camera cam) {
    mCamera.CalcMatrix();
    mCamera.SaveCameraMatrix();

    cam.SetCameraMtxDirectly(mCamera.GetSavedCameraMatrix());
    mScreen.CopyToG3D(cam);
}

// MATCH: This helper has to take the camera number by reference. It puts the
// copy of the argument in the lowest stack slot and delays the load of
// mCameraNo.
static inline void LoadScnCameraMatrix(RPGrpCamera& rCamera,
                                       const nw4r::g3d::ResAnmScn scn,
                                       const u8& rCameraNo, f32 frame) {
    rCamera.LoadScnCameraMatrix(scn, rCameraNo, frame);
}

/**
 * @brief Loads the camera from a scene file
 *
 * @param handle Handle of the file (Type_ResFile)
 * @param pName Name of the scene animation in the file
 * @param frame Frame of the scene animation
 */
void RPGrpProjectionObject::LoadScnCamera(RPGrpHandle handle, const char* pName,
                                          f32 frame) {
    nw4r::g3d::ResFile file =
        RPGrpModelResManager::GetCurrent()
            ->GetData<RPGrpModelResManager::Type_ResFile>(handle);
    const nw4r::g3d::ResAnmScn scn = file.GetResAnmScn(pName);

    LoadScnCameraMatrix(mCamera, scn, mCameraNo, frame);
    mScreen.LoadScnCamera(scn, mCameraNo, frame);
}
