#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraDemo.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraGameSet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraIntro.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraNormal.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraPlace.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraResult.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraSelect.h>
#include <Pack/RPUtility/RPUtlViewClipper.h>

RPTnsCameraManager::~RPTnsCameraManager() {}

/**
 * @brief Creates the cameras
 *
 * @param id View (0-1)
 */
RPTnsCameraManager::RPTnsCameraManager(int id) : mId(id), mpView(NULL) {
    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_Direct);

    mpCameras[ECamera_Normal] = mpCameraNormal = new RPTnsCameraNormal();
    mpCameras[ECamera_Select] = mpCameraSelect = new RPTnsCameraSelect();
    mpCameras[ECamera_Place] = mpCameraPlace = new RPTnsCameraPlace();
    mpCameras[ECamera_Replay] = mpCameraReplay = new RPTnsCameraReplay();
    mpCameras[ECamera_Intro] = mpCameraIntro = new RPTnsCameraIntro();
    mpCameras[ECamera_Result] = mpCameraResult = new RPTnsCameraResult();
    mpCameras[ECamera_Demo] = mpCameraDemo = new RPTnsCameraDemo();
    mpCameras[ECamera_GameSet] = mpCameraGameSet = new RPTnsCameraGameSet();

    mCurrentId = ECamera_Normal;
    mpCurrent = mpCameras[mCurrentId];

    RPTnsCameraBase** ppCamera = &mpCameras[cCameraNum - 1];
    do {
        (*ppCamera)->mpManager = this;
    } while (--ppCamera >= mpCameras);

    mpViewClipper = new RPUtlViewClipper();
}

/**
 * @brief Resets every camera and goes back to ECamera_Normal
 */
void RPTnsCameraManager::Reset() {
    RPTnsCameraBase** ppCamera = &mpCameras[cCameraNum - 1];
    do {
        (*ppCamera)->Reset();
    } while (--ppCamera >= mpCameras);

    mCurrentId = ECamera_Normal;
    mpCurrent = mpCameras[mCurrentId];
    mNextId = ECamera_Normal;
    mSlideOffset = 0.0f;
    mSlideSpeed = 0.0f;
    mSlideTarget = 0.0f;
}

/**
 * @brief Changes the camera if ChangeCamera asked for it, and updates it
 */
void RPTnsCameraManager::Calc() {
    if (mNextId >= 0) {
        mCurrentId = mNextId;
        mpPrevious = mpCurrent;
        mpCurrent = mpCameras[mNextId];
        mpPrevious->OnLeave();
        mpCurrent->OnEnter();
        mNextId = -1;
    }

    mpCurrent->Calc();
}

/**
 * @brief Updates the view, after the players and the ball have moved
 */
void RPTnsCameraManager::CalcView() {
    RPUtlDir dir;
    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 pos;
    f32 pitch;
    f32 yaw;
    f32 fovy;

    // The result of GetAngles is never used
    mpCurrent->CalcView();
    mpCurrent->GetAngles(&pitch, &yaw);
    mpCurrent->GetView(&pos, &dir, &fovy);

    RPUtlDirMath::MakeMtx(&mtx, pos, dir);
    mpCamera->SetDirectWorldMtx(mtx);
    mpCamera->CalcMatrix();

    mpView->GetScreen()->SetFovy(fovy);
    mpView->GetScreen()->SetNearZ(mpCurrent->mNear);

    // Continue the slide
    if (0.0f != mSlideTarget) {
        mSlideSpeed -= 0.5f;
        mSlideTarget += mSlideSpeed;
        if (mSlideTarget < 0.0f) {
            mSlideTarget = 0.0f;
        }
    }
    mSlideOffset += 0.1f * (mSlideTarget - mSlideOffset);

    // The speed keeps its value at the end of a slide. From then on, the offset
    // of the camera is not used until the next Reset.
    RPGrpScreen* pScreen = mpView->GetScreen();
    if (0.0f != mSlideSpeed) {
        if (mId == 0) {
            pScreen->SetOffsetX(-mSlideOffset);
        } else {
            pScreen->SetOffsetX(mSlideOffset);
        }
    } else {
        pScreen->SetOffsetX(-mpCurrent->mScreenOffsetX);
    }

    // Edges of the view for IsVisible. At the start of a slide, the picture of
    // the camera is twice as wide as the view, which shows its outer half.
    f32 rate = mSlideOffset / (0.25f * EGG::Screen::GetSizeXMax());
    f32 left;
    f32 right;
    if (mId == 0) {
        left = 1.0f + rate;
        right = 1.0f - rate;
    } else {
        left = 1.0f - rate;
        right = 1.0f + rate;
    }

    mpViewClipper->SetFrustum(pScreen->GetWidth(), pScreen->GetHeight(),
                              pScreen->GetFovy(), pScreen->GetNearZ(),
                              pScreen->GetFarZ(), left, right, 1.0f, 1.0f);
}

/**
 * @brief Picks another camera for the next Calc
 *
 * @param id Camera, see ECamera
 * @param checkSame Whether to do nothing if the camera is current already.
 * Otherwise the camera starts again
 * @return Whether the camera changes
 */
bool RPTnsCameraManager::ChangeCamera(int id, BOOL checkSame) {
    if (checkSame && id == mCurrentId) {
        return false;
    }

    mNextId = id;
    return true;
}

/**
 * @brief Starts to slide the picture to its place in a split screen
 * @details The picture starts a quarter of the screen off center. This way both
 * views together show the same picture as before the split.
 */
void RPTnsCameraManager::StartSlide() {
    f32 offset = 0.25f * EGG::Screen::GetSizeXMax();
    mSlideSpeed = 0.0f;
    mSlideTarget = offset;
    mSlideOffset = offset;
}

/**
 * @brief Tests whether a sphere is completely or partly in the view
 *
 * @param pPos Center of the sphere, in world space
 * @param radius Radius of the sphere
 */
bool RPTnsCameraManager::IsVisible(const nw4r::math::VEC3* pPos,
                                   f32 radius) {
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 viewMtx;
    RPUtlDirMath::MakeMtx(&mtx, mpCurrent->mPos, mpCurrent->mDir);
    RPUtlDirMath::InverseRigid(&viewMtx, mtx);

    mpViewClipper->SetSphere(viewMtx, *pPos, radius);
    return mpViewClipper->Test(NULL, NULL) == RPUtlViewClipper::RESULT_INSIDE;
}
