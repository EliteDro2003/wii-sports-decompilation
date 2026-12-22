#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>

RPBsbCameraData::RPBsbCameraData() {
    mpCamera = NULL;
    mpScreen = NULL;
    mPos.x = mPos.y = mPos.z = 0.0f;
    mTarget.x = 1.0f;
    mTarget.y = 0.0f;
    mTarget.z = 1.0f;
    mUp.x = 0.0f;
    mUp.y = 1.0f;
    mUp.z = 0.0f;
    mFovy = 1.0f;
}

RPBsbCameraData::RPBsbCameraData(int no, const nw4r::math::VEC3& rPos,
                                 const nw4r::math::VEC3& rTarget, f32 fovy) {
    mNo = no;
    mPos.x = rPos.x;
    mPos.y = rPos.y;
    mPos.z = rPos.z;
    mTarget.x = rTarget.x;
    mTarget.y = rTarget.y;
    mTarget.z = rTarget.z;
    mFovy = fovy;
    mUp.x = 0.0f;
    mUp.y = 1.0f;
    mUp.z = 0.0f;
}

RPBsbCameraData::~RPBsbCameraData() {}

void RPBsbCameraData::Apply(f32 fovyScale) {
    mpCamera->SetPosition(mPos);
    mpCamera->SetTarget(mTarget);
    mpCamera->SetUp(mUp);
    mpScreen->SetFovy(mFovy * fovyScale);
}
