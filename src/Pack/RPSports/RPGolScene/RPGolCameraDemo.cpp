#include <Pack/RPSports/RPGolScene/RPGolCameraDemo.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>

RPGolCameraDemo::~RPGolCameraDemo() {}

RPGolCameraDemo::RPGolCameraDemo() : mScn(NULL) {
    mType = EType_Demo;
    mEndFrame = 0;
}

/**
 * @brief Shows the first frame, and turns the shadow volumes off
 */
void RPGolCameraDemo::Start() {
    mFrame = 0;
    Calc();

    RPGolDrawManager::GetInstance()->ResetAlpha();
    RPGolFieldManager::GetInstance()->SelectTreeModels(this);
    RPGolFieldManager::GetInstance()->DisableShadow();
}

/**
 * @brief Selects the camera animation
 *
 * @param handle Handle of the resource file
 * @param pName Name of the scene animation
 * @param end Number of frames to play
 */
void RPGolCameraDemo::SetAnim(RPGrpHandle handle, const char* pName, int end) {
    mEndFrame = end;

    const nw4r::g3d::ResFile file =
        RPGrpModelResManager::GetCurrent()
            ->GetData<RPGrpModelResManager::Type_ResFile>(handle);
    mScn = file.GetResAnmScn(pName);
}

void RPGolCameraDemo::StartFrom(const RPGolCameraBase* /* pCamera */) {
    Start();
}

/**
 * @brief Moves to the next frame of the animation, or stays at the last one
 */
void RPGolCameraDemo::Calc() {
    if (mFrame < mEndFrame) {
        mpCamera->LoadScnCameraMatrix(mScn, 0, mFrame++);
        mView.SetMtx(mpCamera->GetWorldMtx());
    }
}
