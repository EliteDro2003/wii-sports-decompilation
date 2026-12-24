#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraResult.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPUtility/RPUtlRand.h>

// Orientation of the views, by RPTnsConfig::EFieldType
static const RPUtlDir sDirs[2][RPTnsCameraResult::cViewNum] = {
    {{nw4r::math::VEC3(-0.991132f, 0.0f, 0.132883f),
      nw4r::math::VEC3(-0.004954f, 0.999305f, -0.036947f),
      nw4r::math::VEC3(-0.13279f, -0.037278f, -0.990443f)},
     {nw4r::math::VEC3(-0.81585f, 0.0f, -0.578263f),
      nw4r::math::VEC3(-0.014128f, 0.999701f, 0.019933f),
      nw4r::math::VEC3(0.578091f, 0.024432f, -0.815607f)},
     {nw4r::math::VEC3(0.784435f, 0.0f, -0.620212f),
      nw4r::math::VEC3(0.132797f, 0.976808f, 0.16796f),
      nw4r::math::VEC3(0.605828f, -0.214116f, 0.766242f)},
     {nw4r::math::VEC3(-0.859773f, 0.0f, 0.510676f),
      nw4r::math::VEC3(0.051043f, 0.994992f, 0.085936f),
      nw4r::math::VEC3(-0.508119f, 0.099952f, -0.855468f)},
     {nw4r::math::VEC3(0.792867f, 0.0f, -0.609395f),
      nw4r::math::VEC3(-0.011699f, 0.999816f, -0.015221f),
      nw4r::math::VEC3(0.609283f, 0.019198f, 0.792721f)}},
    {{nw4r::math::VEC3(0.906308f, 0.0f, -0.422618f),
      nw4r::math::VEC3(-0.055163f, 0.991445f, -0.118297f),
      nw4r::math::VEC3(0.419003f, 0.130526f, 0.898554f)},
     {nw4r::math::VEC3(1.0f, 0.0f, 0.0f),
      nw4r::math::VEC3(0.0f, 0.999848f, 0.017452f),
      nw4r::math::VEC3(0.0f, -0.017452f, 0.999848f)},
     {nw4r::math::VEC3(0.5f, 0.0f, -0.866026f),
      nw4r::math::VEC3(-0.030224f, 0.999391f, -0.01745f),
      nw4r::math::VEC3(0.865498f, 0.034899f, 0.499695f)},
     {nw4r::math::VEC3(-0.859773f, 0.0f, 0.510676f),
      nw4r::math::VEC3(0.051043f, 0.994992f, 0.085936f),
      nw4r::math::VEC3(-0.508119f, 0.099952f, -0.855468f)},
     {nw4r::math::VEC3(0.792867f, 0.0f, -0.609395f),
      nw4r::math::VEC3(-0.011699f, 0.999816f, -0.015221f),
      nw4r::math::VEC3(0.609283f, 0.019198f, 0.792721f)}}};

// Positions of the views, by RPTnsConfig::EFieldType
static const nw4r::math::VEC3 sPositions[2][RPTnsCameraResult::cViewNum] = {
    {nw4r::math::VEC3(-109.69576f, 15.162841f, -155.32607f),
     nw4r::math::VEC3(62.9697f, 21.137291f, -494.11465f),
     nw4r::math::VEC3(126.24172f, 10.936904f, -274.10696f),
     nw4r::math::VEC3(-75.75381f, 13.497676f, -171.60257f),
     nw4r::math::VEC3(154.217f, 43.076584f, 249.26381f)},
    {nw4r::math::VEC3(138.27095f, 49.073643f, 296.52286f),
     nw4r::math::VEC3(-14.0f, 15.982549f, 340.99985f),
     nw4r::math::VEC3(250.86551f, 9.0349f, 50.499687f),
     nw4r::math::VEC3(-75.75381f, 13.497676f, -171.60257f),
     nw4r::math::VEC3(154.217f, 43.076584f, 249.26381f)}};

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

RPTnsCameraResult::RPTnsCameraResult() {}

/**
 * @brief Jumps to a view and starts its time
 */
inline void RPTnsCameraResult::SetView(int view) {
    mView = view;
    mPos = mpPositions[mView];
    mDir = mpDirs[mView];
    RPUtlDirMath::Orthonormalize(&mDir, mDir);
    mTimer = VIEW_TIME;
}

/**
 * @brief Picks the views for the court
 */
void RPTnsCameraResult::OnReset() {
    switch (RPTnsConfig::GetInstance()->mFieldType) {
    case RPTnsConfig::EFieldType_Stadium: {
        mpPositions = sPositions[RPTnsConfig::EFieldType_Stadium];
        mpDirs = sDirs[RPTnsConfig::EFieldType_Stadium];
        break;
    }

    case RPTnsConfig::EFieldType_Training: {
        mpPositions = sPositions[RPTnsConfig::EFieldType_Training];
        mpDirs = sDirs[RPTnsConfig::EFieldType_Training];
        break;
    }
    }

    SetView(0);
    mFovy = 35.0f;
}

void RPTnsCameraResult::OnEnter() {
    SetView(RPUtlRand::Next() % cViewNum);
}

void RPTnsCameraResult::Calc() {}

/**
 * @brief Goes to the next view when the time is over
 */
void RPTnsCameraResult::OnCalcView() {
    // A white fade hides the jump, which comes one frame later
    mTimer--;
    if (mTimer == 0) {
        RPSportsWipeText3D* pWipe =
            RPSportsBaseScene::GetInstance()->GetWipeText3D();
        pWipe->StartFade(7, 0, GetWhite());
    } else if (mTimer < 0) {
        mView++;
        if (mView >= cViewNum) {
            mView -= cViewNum;
        }
        SetView(mView);
    }

    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();
    pDOF->SetFocusDist(250.0f);
    pDOF->SetFocusRange(300.0f);
    pDOF->SetBlurRadius(1.8f);
}
