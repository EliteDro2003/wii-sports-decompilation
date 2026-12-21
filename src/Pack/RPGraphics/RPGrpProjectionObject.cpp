#include <Pack/RPGraphics.h>

#include <nw4r/g3d.h>

RPGrpProjectionObject::RPGrpProjectionObject(u8 viewNo) : mViewNo(viewNo) {
    mCamera.Identity();
    mCamera.SetCameraType(RPGrpCamera::ECameraType_Anm);
}

void RPGrpProjectionObject::Calc(nw4r::g3d::Camera cam) {
    mCamera.CalcMatrix();
    mCamera.SaveCameraMatrix();

    cam.SetCameraMtxDirectly(mCamera.GetSavedCameraMatrix());
    mScreen.CopyToG3D(cam);
}

// The camera load goes through an inline helper that takes the view number by
// reference. That puts the argument copy in the lowest stack slot and delays the
// load of mViewNo, as in the original.
static inline void LoadScnCameraMatrix(RPGrpCamera& rCamera,
                                       const nw4r::g3d::ResAnmScn scn,
                                       const u8& rViewNo, f32 frame) {
    rCamera.LoadScnCameraMatrix(scn, rViewNo, frame);
}

void RPGrpProjectionObject::LoadScnCamera(RPGrpHandle handle, const char* pName,
                                          f32 frame) {
    nw4r::g3d::ResFile file =
        RPGrpModelResManager::GetCurrent()
            ->GetData<RPGrpModelResManager::Type_ResFile>(handle);
    const nw4r::g3d::ResAnmScn scn = file.GetResAnmScn(pName);

    LoadScnCameraMatrix(mCamera, scn, mViewNo, frame);
    mScreen.LoadScnCamera(scn, mViewNo, frame);
}
