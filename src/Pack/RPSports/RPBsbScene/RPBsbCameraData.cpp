#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>

/**
 * @brief Constructor
 * @details mNo has no value after this.
 */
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

/**
 * @brief Constructor
 * @details For a fixed view. The up vector is the Y axis. mpCamera and mpScreen
 * have no value after this.
 *
 * @param no Number of the view
 * @param rPos Position
 * @param rTarget Target
 * @param fovy Field of view in degrees
 */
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

/**
 * @brief Copies this data to the camera and the screen
 *
 * @param fovyScale Factor for the field of view
 */
void RPBsbCameraData::Apply(f32 fovyScale) {
    mpCamera->SetPosition(mPos);
    mpCamera->SetTarget(mTarget);
    mpCamera->SetUp(mUp);
    mpScreen->SetFovy(mFovy * fovyScale);
}
