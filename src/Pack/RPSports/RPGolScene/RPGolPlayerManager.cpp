#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelMaterial.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core.h>
#include <egg/gfxe.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

RPGolPlayerManager* RPGolPlayerManager::spInstance;

//! Color of the line of the shot
static const GXColor sLineColor = {0x20, 0x40, 0xFF, 0x6E};

//! Scales of the balls on the line of the shot
static const f32 sBallScales[] = {1.6f, 1.9f, 2.2f, 2.2f};

static inline BOOL IsStrokeMode() {
    int mode = RPGolConfig::GetInstance()->GetMode();
    return mode == RPGolConfig::EMode_NineHoles ||
           mode == RPGolConfig::EMode_Beginner ||
           mode == RPGolConfig::EMode_Intermediate ||
           mode == RPGolConfig::EMode_Expert;
}

static inline BOOL IsGreenAttr(u16 attr) {
    return attr == RPGolKColManager::EAttribute_Green ||
           attr == RPGolKColManager::EAttribute_CupSide ||
           attr == RPGolKColManager::EAttribute_Cup;
}

/**
 * @brief Changes the club with the buttons
 */
static inline void SelectClub(const EGG::CoreController* pController) {
    if (!pController->down(EGG::cCORE_BUTTON_LEFT |
                           EGG::cCORE_BUTTON_RIGHT)) {
        if (pController->downTrigger(EGG::cCORE_BUTTON_UP)) {
            RPGolClubManager::GetInstance()->ChangeClub(FALSE);
        }
        if (pController->downTrigger(EGG::cCORE_BUTTON_DOWN)) {
            RPGolClubManager::GetInstance()->ChangeClub(TRUE);
        }
    }
}

void RPGolPlayerManager::CreateInstance() {
    spInstance = new RPGolPlayerManager();
}

void RPGolPlayerManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolPlayerManager::RPGolPlayerManager() {
    for (int i = 0; i < 4; i++) {
        mPlayers[i].Create(i);
    }

    RPGolSwing::CreateEffect();

    mpLineModels = new RPGolModel[3];
    mpSquareModel = new RPGolModel();
    mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();
}

RPGolPlayerManager::~RPGolPlayerManager() {}

void RPGolPlayerManager::LoadResource() {
    for (int i = 0; i < 4; i++) {
        mPlayers[i].LoadResource();
    }

    RPGrpHandle handle =
        RPGolResourceManager::createModel(
            "G3D/glf_Help.brres", RPGolResourceManager::EArchive_GameCommon);

    for (int i = 0; i < 3; i++) {
        mpLineModels[i].Construct(handle, "glf_HelpBall", 0, 0, 1, 0, 0, TRUE);

        RPGrpModelMaterial* pMaterial =
            mpLineModels[i].GetModel()->GetMaterials()[0];
        pMaterial->GetMatTevColor()->SetTevColorAlpha(
            RPGrpModelMaterial::ETevColor_Reg0, 0xC4);
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    }

    mpSquareModel->Construct(handle, "glf_HelpSquare", 0, 0, 1, 0, 0, TRUE);
    mpSquareModel->RegistAnim(handle, RPGrpModelAnm::Anm_Clr,
                              "glf_HelpSquare", true);

    RPGolSwing::LoadResource();
}

void RPGolPlayerManager::Reset() {
    mpCurrentPlayer = mPlayers;

    if (RPGolConfig::IsTraining()) {
        mpCurrentPlayer += RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    } else if (IsStrokeMode()) {
        SetupOrder(RPGolConfig::GetHoleIndex());
        mpCurrentPlayer = &mPlayers[mOrder[0]];
    }

    unk33C = false;
    unk33D = false;
    mPracticeNum = 0;

    for (int i = 0; i < 4; i++) {
        mPlayers[i].Reset(i);
    }

    unk4F0 = false;
}

void RPGolPlayerManager::SetupShot(BOOL retry) {
    if (IsStrokeMode() && !retry) {
        SelectPlayer();
    }

    mpCurrentPlayer->SetupShot(retry);

    unk33C = true;
    mAddressTimer = 0;
    unk4F4 = 0;
    if (!retry) {
        unk344 = false;
    }
}

void RPGolPlayerManager::Calc() {
    mpCurrentPlayer->Calc();

    if (unk33C && IsLineVisible()) {
        RPGolVec2 step;
        step = GetCurrentPlayer()->GetShotDir();
        f32 dist = RPGolGlobal::STEP_TIME * RPGolClubManager::GetClubDistance();
        dist *= 0.125f;
        step.x *= dist;
        step.y *= dist;

        mLine[0] = mpCurrentPlayer->GetBallPos();

        RPGolKColManager* pCol = RPGolKColManager::GetInstance();
        for (int i = 1; i < 33; i++) {
            mLine[i].x = step.x + mLine[i - 1].x;
            mLine[i].z = step.y + mLine[i - 1].z;

            RPGolVec2 xz;
            RPGolVec3 pos;
            RPGolMath::GetXZ(&xz, mLine[i]);
            if (pCol->FindGround(xz, &pos, NULL, NULL, NULL)) {
                mLine[i].y = pos.y + RPGolBall::GetRadius();
            } else {
                mLine[i].y = mLine[i - 1].y;
            }
        }
    }
}

void RPGolPlayerManager::CalcModel() {
    mpCurrentPlayer->CalcModel();
    mpSquareModel->UpdateFrame();

    if (!IsLineVisible()) {
        return;
    }

    for (int i = 0; i < 3; i++) {
        f32 scale = sBallScales[i];
        mpLineModels[i].SetScale(RPGolVec3(scale, scale, scale));

        RPGolVec3 pos = mLine[(i + 1) * 8];
        pos.y += (sBallScales[i] - 1.0f) * RPGolBall::GetRadius();
        mpLineModels[i].GetPos() = pos;
        mpLineModels[i].UpdateMtx();
        mpLineModels[i].Calc();
    }

    mpSquareModel->SetScale(RPGolVec3(3.5f, 3.5f, 3.5f));

    RPGolVec3 pos = mLine[32];
    pos.y += 6.0f * RPGolBall::GetRadius();
    mpSquareModel->GetPos() = pos;
    mpSquareModel->UpdateMtx();
    mpSquareModel->Calc();

    if (0.0f == mpSquareModel->GetModel()->GetModelAnm()->GetFrame(
                    RPGrpModelAnm::Anm_Clr, 0)) {
        RPGolSwing::RestartEffect();
        RPGolFieldManager::GetInstance()->RestartTargetEffect();
    }
}

void RPGolPlayerManager::PreCalc() {
    EGG::CoreController* pController = mpCurrentPlayer->GetController();
    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    if (unk33C) {
        BOOL left = pController->down(EGG::cCORE_BUTTON_LEFT);
        BOOL right = pController->down(EGG::cCORE_BUTTON_RIGHT);

        if (unk33D) {
            if (mpCurrentPlayer->IsSwingReady()) {
                if (!mpCurrentPlayer->IsAddress()) {
                    mpCurrentPlayer->Turn(left, right);

                    if (pController->downTrigger(EGG::cCORE_BUTTON_1) &&
                        !RPGolConfig::GetInstance()->IsTarget()) {
                        RPGolFieldManager::GetInstance()->ToggleGrid();
                    }
                    if (mpCurrentPlayer->IsOnGreen() &&
                        pController->downTrigger(EGG::cCORE_BUTTON_2) &&
                        !RPGolConfig::GetInstance()->IsTarget()) {
                        RPGolCameraManager::ToggleShotView();
                    }

                    SelectClub(pController);
                }
                RPGolClubManager::GetInstance()->CalcSearch();
            }

            if (unk4F4 > 0) {
                unk4F4--;
            }

            if (unk4F4 == 0 && pController->down(EGG::cCORE_BUTTON_A) &&
                mpCurrentPlayer->CalcAddress(TRUE)) {
                RPGolMain::GetInstance()->DisablePause();
                RPGolFieldManager::GetInstance()->HideGrid();
                RPGolCameraManager::ResetShotView();
                mAddressTimer++;
            } else {
                RPGolMain::GetInstance()->EnablePause();
                mpCurrentPlayer->CalcAddress(FALSE);
                mAddressTimer = 0;
            }
        } else if (unk4F0) {
            if (mpCurrentPlayer->IsSwingReady()) {
                mpCurrentPlayer->Turn(left, right);
                SelectClub(pController);
            }
        }
    }

    if (unk33C && !unk33D) {
        mpCurrentPlayer->CalcAddress(FALSE);
        mAddressTimer = 0;
    }

    if (mAddressTimer > 0 && mAddressTimer < 8) {
        mpCurrentPlayer->FinishSwing();
    }

    if (mpCurrentPlayer->CalcSwing() && unk33D) {
        if (mAddressTimer > 20) {
            RPGolPlayer* pPlayer = mpCurrentPlayer;
            pBall->ShootSwing(pPlayer->GetShotPower(), pPlayer->mpSwing);

            unk33C = false;
            unk33D = false;
            RPGolClubManager::GetInstance()->StartShotEffect(
                mpCurrentPlayer->mpSwing->mPower, mpCurrentPlayer->mGroundAttr,
                FALSE, FALSE);
            mpCurrentPlayer->ResetSwing();
        } else {
            if (mpCurrentPlayer->IsPutt() &&
                RPGolClubManager::GetInstance()->GetClubType() ==
                    RPGolClubManager::EClub_PT) {
                RPGolClubManager::GetInstance()->StartShotEffect(
                    mpCurrentPlayer->mpSwing->mPower,
                    mpCurrentPlayer->mGroundAttr, TRUE, FALSE);
            }
            mPracticeNum++;
        }
    }

    mpCurrentPlayer->CalcSwingPose();
}

void RPGolPlayerManager::DrawOpa() {
    if (unk33C && IsLineVisible()) {
        EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_XLU);
        EGG::DrawGX::DrawLineStrip(mLine, 33, sLineColor, 18);
    }
}

void RPGolPlayerManager::OnChangeClub() {
    if (unk33D) {
        mpCurrentPlayer->EndStance(false);
    }
    mpCurrentPlayer->OnChangeClub();
}

BOOL RPGolPlayerManager::IsGaugeHidden() {
    if (RPGolCameraManager::GetInstance()->IsDemo()) {
        return TRUE;
    }
    if (RPGolCameraManager::IsPlayerView()) {
        return TRUE;
    }
    if (RPGolMain::GetInstance()->IsUnk11()) {
        return TRUE;
    }
    if (RPGolDrawManager::GetInstance()->IsHideMap()) {
        return TRUE;
    }
    return !spInstance->unk344;
}

void RPGolPlayerManager::UpdateLayout() {
    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();

    pArg->mIsHideInfo = mpCurrentPlayer->IsAddress();
    pArg->mIsFeet = mpCurrentPlayer->IsOnGreen();
    pArg->SetPinDistance(mpCurrentPlayer->GetPinDistanceXZ());
    pArg->mWindSpeed = RPGolFieldManager::GetInstance()->GetWindSpeed();
    pArg->mClub = RPGolClubManager::GetInstance()->GetClubType();
    pArg->mIsMapVisible = !RPGolFieldManager::GetInstance()->IsMapHidden();

    if (RPGolConfig::IsHideInfo()) {
        pArg->mIsHideInfo = true;
    }
}

BOOL RPGolPlayerManager::IsAllHoleOut() const {
    BOOL result = TRUE;
    for (int i = 0; i < mPlayerNum; i++) {
        if (!mPlayers[i].mIsHoleOut) {
            result = FALSE;
        }
    }
    return result;
}

void RPGolPlayerManager::SelectPlayer() {
    f32 max = NW4R_MATH_FLT_MIN;
    BOOL allGreen = TRUE;

    mpCurrentPlayer = &mPlayers[mPlayerNum];

    for (int i = 0; i < mPlayerNum; i++) {
        RPGolPlayer* pPlayer = &mPlayers[mOrder[i]];
        if (pPlayer->mIsHoleOut) {
            continue;
        }

        if (pPlayer->mScore == 0) {
            mpCurrentPlayer = pPlayer;
            break;
        }

        const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
        f32 dist = nw4r::math::FSqrt(
            nw4r::math::VEC3DistSq(&pPlayer->mNextPos, &rPin));

        // A player on the green waits until everyone is there
        BOOL isGreen = IsGreenAttr(pPlayer->mNextAttr);
        bool isWait = !allGreen && isGreen;
        bool isFirst = allGreen && !isGreen;
        if ((dist > max && !isWait) || isFirst) {
            max = dist;
            mpCurrentPlayer = pPlayer;
            if (!isGreen) {
                allGreen = FALSE;
            }
        }
    }
}

void RPGolPlayerManager::SetupOrder(int hole) {
    if (hole == 0) {
        for (int i = 0; i < mPlayerNum; i++) {
            mOrder[i] = i;
        }
        return;
    }

    int prev = hole - 1;
    SetupOrder(prev);

    int scores[4];
    for (int i = 0; i < mPlayerNum; i++) {
        scores[i] = RPGolConfig::GetScore(prev, i);
    }

    int order[4];
    for (int i = 0; i < mPlayerNum; i++) {
        int min = 999;
        int best = mPlayerNum;
        for (int j = 0; j < mPlayerNum; j++) {
            int idx = mOrder[j];
            if (scores[idx] < min) {
                min = scores[idx];
                best = idx;
            }
        }
        order[i] = best;
        scores[best] = 999;
    }

    for (int i = 0; i < mPlayerNum; i++) {
        mOrder[i] = order[i];
    }
}

void RPGolPlayerManager::SetHoleOut() {
    spInstance->mpCurrentPlayer->SetHoleOut();
}

void RPGolPlayerManager::SetupExplain() {
    if (!RPGolConfig::IsFirstHole()) {
        unk4F0 = false;
        return;
    }

    if (mpCurrentPlayer != &mPlayers[0] || mpCurrentPlayer->mScore != 1) {
        unk4F0 = false;
        return;
    }

    for (int i = 0; i < mPlayerNum; i++) {
        if (!mPlayers[i].mIsLowSkill) {
            unk4F0 = false;
            return;
        }
    }

    if (RPGolConfig::IsHideInfo()) {
        unk4F0 = false;
        return;
    }

    unk4F0 = true;
}

void RPGolPlayerManager::EndExplain() {
    unk4F0 = false;
    RPSndAudioMgr::GetInstance()->stopWaveSound(60);
}

void RPGolPlayerManager::StartWait() {
    unk4F4 = 30;
}
