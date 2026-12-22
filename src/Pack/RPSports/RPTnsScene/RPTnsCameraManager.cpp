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

RPTnsCameraManager::RPTnsCameraManager(int id) : mId(id), mpView(NULL) {
    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_Direct);

    mpCameras[0] = mpCameraNormal = new RPTnsCameraNormal();
    mpCameras[1] = mpCameraSelect = new RPTnsCameraSelect();
    mpCameras[2] = mpCameraPlace = new RPTnsCameraPlace();
    mpCameras[3] = mpCameraReplay = new RPTnsCameraReplay();
    mpCameras[4] = mpCameraIntro = new RPTnsCameraIntro();
    mpCameras[5] = mpCameraResult = new RPTnsCameraResult();
    mpCameras[6] = mpCameraDemo = new RPTnsCameraDemo();
    mpCameras[7] = mpCameraGameSet = new RPTnsCameraGameSet();

    mCurrentId = 0;
    mpCurrent = mpCameras[mCurrentId];

    RPTnsCameraBase** ppCamera = &mpCameras[cCameraNum - 1];
    do {
        (*ppCamera)->mpManager = this;
    } while (--ppCamera >= mpCameras);

    mpViewClipper = new RPUtlViewClipper();
}

void RPTnsCameraManager::Reset() {
    RPTnsCameraBase** ppCamera = &mpCameras[cCameraNum - 1];
    do {
        (*ppCamera)->Reset();
    } while (--ppCamera >= mpCameras);

    mCurrentId = 0;
    mpCurrent = mpCameras[mCurrentId];
    mNextId = 0;
    unk40 = 0.0f;
    unk48 = 0.0f;
    unk44 = 0.0f;
}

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

void RPTnsCameraManager::CalcView() {
    RPUtlDir dir;
    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 pos;
    f32 pitch;
    f32 yaw;
    f32 fovy;

    mpCurrent->CalcView();
    mpCurrent->GetAngles(&pitch, &yaw);
    mpCurrent->GetView(&pos, &dir, &fovy);

    RPUtlDirMath::MakeMtx(&mtx, pos, dir);
    mpCamera->SetDirectWorldMtx(mtx);
    mpCamera->CalcMatrix();

    mpView->GetScreen()->SetFovy(fovy);
    mpView->GetScreen()->SetNearZ(mpCurrent->mNear);

    // Slide in from the side of the screen
    if (0.0f != unk44) {
        unk48 -= 0.5f;
        unk44 += unk48;
        if (unk44 < 0.0f) {
            unk44 = 0.0f;
        }
    }
    unk40 += 0.1f * (unk44 - unk40);

    RPGrpScreen* pScreen = mpView->GetScreen();
    if (0.0f != unk48) {
        if (mId == 0) {
            pScreen->SetOffsetX(-unk40);
        } else {
            pScreen->SetOffsetX(unk40);
        }
    } else {
        pScreen->SetOffsetX(-mpCurrent->unk5C);
    }

    f32 rate = unk40 / (0.25f * EGG::Screen::GetSizeXMax());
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

bool RPTnsCameraManager::ChangeCamera(int id, BOOL checkSame) {
    if (checkSame && id == mCurrentId) {
        return false;
    }

    mNextId = id;
    return true;
}

void RPTnsCameraManager::StartSlide() {
    f32 offset = 0.25f * EGG::Screen::GetSizeXMax();
    unk48 = 0.0f;
    unk44 = offset;
    unk40 = offset;
}

bool RPTnsCameraManager::IsVisible(const nw4r::math::VEC3* pPos,
                                   f32 radius) {
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 viewMtx;
    RPUtlDirMath::MakeMtx(&mtx, mpCurrent->mPos, mpCurrent->mDir);
    RPUtlDirMath::InverseRigid(&viewMtx, mtx);

    mpViewClipper->SetSphere(viewMtx, *pPos, radius);
    return mpViewClipper->Test(NULL, NULL) == RPUtlViewClipper::RESULT_INSIDE;
}
