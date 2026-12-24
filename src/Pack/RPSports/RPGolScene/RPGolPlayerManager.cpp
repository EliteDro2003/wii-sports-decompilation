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

//! Scales of the balls on the line of the shot. The last one is not used.
static const f32 sBallScales[] = {1.6f, 1.9f, 2.2f, 2.2f};

//! Scale of the square at the end of the line
static const f32 SQUARE_SCALE = 3.5f;

//! First frame of the address that no longer resets the swing
static const int ADDRESS_RESET_TIME = 8;
//! Frames of address after which a swing hits the ball
static const int ADDRESS_MIN_TIME = 20;

//! Larger than any score of a hole
static const int SCORE_NONE = 999;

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
 * @brief Changes the club with up and down, unless the player turns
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
    for (int i = 0; i < PLAYER_MAX; i++) {
        mPlayers[i].Create(i);
    }

    RPGolSwing::CreateEffect();

    mpLineModels = new RPGolModel[3];
    mpSquareModel = new RPGolModel();
    mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();
}

RPGolPlayerManager::~RPGolPlayerManager() {}

/**
 * @brief Loads the models of the players, of the line of the shot and of the
 * gauge
 */
void RPGolPlayerManager::LoadResource() {
    for (int i = 0; i < PLAYER_MAX; i++) {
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

/**
 * @brief Selects the player who starts and moves all players to the tee
 */
void RPGolPlayerManager::Reset() {
    mpCurrentPlayer = mPlayers;

    if (RPGolConfig::IsTraining()) {
        mpCurrentPlayer += RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    } else if (IsStrokeMode()) {
        SetupOrder(RPGolConfig::GetHoleIndex());
        mpCurrentPlayer = &mPlayers[mOrder[0]];
    }

    mIsReady = false;
    mIsShotEnabled = false;
    mPracticeNum = 0;

    for (int i = 0; i < PLAYER_MAX; i++) {
        mPlayers[i].Reset(i);
    }

    mIsExplain = false;
}

/**
 * @brief Moves the current player to the start of his shot
 *
 * In the games with a score per hole, this selects the player first.
 *
 * @param retry Whether the last shot does not count. No caller sets it.
 */
void RPGolPlayerManager::SetupShot(BOOL retry) {
    if (IsStrokeMode() && !retry) {
        SelectPlayer();
    }

    mpCurrentPlayer->SetupShot(retry);

    mIsReady = true;
    mAddressTimer = 0;
    mWaitTimer = 0;
    if (!retry) {
        mIsGaugeVisible = false;
    }
}

/**
 * @brief Updates the current player and lays the line of the shot on the ground
 */
void RPGolPlayerManager::Calc() {
    mpCurrentPlayer->Calc();

    if (mIsReady && IsLineVisible()) {
        // The line is as long as the distance of the club, which is 32 steps
        RPGolVec2 step;
        step = GetCurrentPlayer()->GetShotDir();
        f32 dist = RPGolGlobal::STEP_TIME * RPGolClubManager::GetClubDistance();
        dist *= 0.125f;
        step.x *= dist;
        step.y *= dist;

        mLine[0] = mpCurrentPlayer->GetBallPos();

        RPGolKColManager* pCol = RPGolKColManager::GetInstance();
        for (int i = 1; i < LINE_NUM; i++) {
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

/**
 * @brief Updates the models (also while the game is stopped)
 *
 * Three balls mark the quarters of the line of the shot, and a square its end.
 * When the animation of the square starts again, it restarts the effects of the
 * gauge and of the target on the map, so that all blink together.
 */
void RPGolPlayerManager::CalcModel() {
    mpCurrentPlayer->CalcModel();
    mpSquareModel->UpdateFrame();

    if (!IsLineVisible()) {
        return;
    }

    for (int i = 0; i < 3; i++) {
        f32 scale = sBallScales[i];
        mpLineModels[i].SetScale(RPGolVec3(scale, scale, scale));

        RPGolVec3 pos = mLine[(i + 1) * LINE_STEP];
        pos.y += (sBallScales[i] - 1.0f) * RPGolBall::GetRadius();
        mpLineModels[i].GetPos() = pos;
        mpLineModels[i].UpdateMtx();
        mpLineModels[i].Calc();
    }

    mpSquareModel->SetScale(
        RPGolVec3(SQUARE_SCALE, SQUARE_SCALE, SQUARE_SCALE));

    RPGolVec3 pos = mLine[LINE_NUM - 1];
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

/**
 * @brief Reads the buttons and the swing of the current player
 *
 * Before the shot, left and right turn the player, and up and down change the
 * club. Button 1 toggles the grid. On the green, button 2 toggles the view of
 * the shot. Target practice has neither of the two. The player addresses the
 * ball while A is held. While shots are disabled, only the turn and the club
 * work, and only during the explanation.
 *
 * A swing hits the ball after more than ADDRESS_MIN_TIME frames of address.
 * Otherwise it is a practice swing.
 */
void RPGolPlayerManager::PreCalc() {
    EGG::CoreController* pController = mpCurrentPlayer->GetController();
    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    if (mIsReady) {
        BOOL left = pController->down(EGG::cCORE_BUTTON_LEFT);
        BOOL right = pController->down(EGG::cCORE_BUTTON_RIGHT);

        if (mIsShotEnabled) {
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

            // Hold A to address the ball
            if (mWaitTimer > 0) {
                mWaitTimer--;
            }

            if (mWaitTimer == 0 && pController->down(EGG::cCORE_BUTTON_A) &&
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
        } else if (mIsExplain) {
            if (mpCurrentPlayer->IsSwingReady()) {
                mpCurrentPlayer->Turn(left, right);
                SelectClub(pController);
            }
        }
    }

    // Step back from the ball while shots are disabled
    if (mIsReady && !mIsShotEnabled) {
        mpCurrentPlayer->CalcAddress(FALSE);
        mAddressTimer = 0;
    }

    // The move into the address must not count as a swing
    if (mAddressTimer > 0 && mAddressTimer < ADDRESS_RESET_TIME) {
        mpCurrentPlayer->FinishSwing();
    }

    if (mpCurrentPlayer->CalcSwing() && mIsShotEnabled) {
        if (mAddressTimer > ADDRESS_MIN_TIME) {
            RPGolPlayer* pPlayer = mpCurrentPlayer;
            pBall->ShootSwing(pPlayer->GetShotPower(), pPlayer->mpSwing);

            mIsReady = false;
            mIsShotEnabled = false;
            RPGolClubManager::GetInstance()->StartShotEffect(
                mpCurrentPlayer->mpSwing->mPower, mpCurrentPlayer->mGroundAttr,
                FALSE, FALSE);
            mpCurrentPlayer->ResetSwing();
        } else {
            // Practice swing. The putter makes the sound of the ground.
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

/**
 * @brief Draws the line of the shot, in the opaque pass of the main view
 */
void RPGolPlayerManager::DrawOpa() {
    if (mIsReady && IsLineVisible()) {
        EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_XLU);
        EGG::DrawGX::DrawLineStrip(mLine, LINE_NUM, sLineColor, 18);
    }
}

/**
 * @brief Updates the pose and the swing after a change of the club
 */
void RPGolPlayerManager::OnChangeClub() {
    if (mIsShotEnabled) {
        mpCurrentPlayer->EndStance(false);
    }
    mpCurrentPlayer->OnChangeClub();
}

/**
 * @brief Tests whether the gauge of the shot is hidden
 */
BOOL RPGolPlayerManager::IsGaugeHidden() {
    if (RPGolCameraManager::GetInstance()->IsDemo()) {
        return TRUE;
    }
    if (RPGolCameraManager::IsPlayerView()) {
        return TRUE;
    }
    if (RPGolMain::GetInstance()->IsHideGauge()) {
        return TRUE;
    }
    if (RPGolDrawManager::GetInstance()->IsHideMap()) {
        return TRUE;
    }
    return !spInstance->mIsGaugeVisible;
}

/**
 * @brief Gives the state of the shot to the layout
 */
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

/**
 * @brief Tests whether every player has finished the hole
 */
BOOL RPGolPlayerManager::IsAllHoleOut() const {
    BOOL result = TRUE;
    for (int i = 0; i < mPlayerNum; i++) {
        if (!mPlayers[i].mIsHoleOut) {
            result = FALSE;
        }
    }
    return result;
}

/**
 * @brief Selects the player who plays next
 *
 * First everyone plays from the tee, in the tee order. Then it is the player
 * farthest from the pin, but anyone on the green waits for the players off it.
 * If all have finished the hole, mpCurrentPlayer points behind the last one.
 */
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

        // The first player off the green replaces any player on it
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

/**
 * @brief Finds the order of the players at the tee
 *
 * The best score of the last hole starts. Players with the same score keep
 * their order. This works through all holes before, since the first hole has
 * the order of the players.
 *
 * @param hole Hole in the order of play, from 0
 */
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
        int min = SCORE_NONE;
        int best = mPlayerNum;
        for (int j = 0; j < mPlayerNum; j++) {
            int idx = mOrder[j];
            if (scores[idx] < min) {
                min = scores[idx];
                best = idx;
            }
        }
        order[i] = best;
        scores[best] = SCORE_NONE;
    }

    for (int i = 0; i < mPlayerNum; i++) {
        mOrder[i] = order[i];
    }
}

//! Ends the hole for the current player
void RPGolPlayerManager::SetHoleOut() {
    spInstance->mpCurrentPlayer->SetHoleOut();
}

/**
 * @brief Decides whether to explain the controls
 *
 * This is for the first stroke of the first player on the first hole, when the
 * skill level of all players is low and the displays are not hidden.
 */
void RPGolPlayerManager::SetupExplain() {
    if (!RPGolConfig::IsFirstHole()) {
        mIsExplain = false;
        return;
    }

    if (mpCurrentPlayer != &mPlayers[0] || mpCurrentPlayer->mScore != 1) {
        mIsExplain = false;
        return;
    }

    for (int i = 0; i < mPlayerNum; i++) {
        if (!mPlayers[i].mIsLowSkill) {
            mIsExplain = false;
            return;
        }
    }

    if (RPGolConfig::IsHideInfo()) {
        mIsExplain = false;
        return;
    }

    mIsExplain = true;
}

/**
 * @brief Ends the explanation of the controls and fades out its music
 */
void RPGolPlayerManager::EndExplain() {
    mIsExplain = false;
    RPSndAudioMgr::GetInstance()->stopWaveSound(60);
}

/**
 * @brief Keeps the A button from starting the address for half a second
 *
 * The time only passes while shots are enabled.
 */
void RPGolPlayerManager::StartWait() {
    mWaitTimer = 30;
}
