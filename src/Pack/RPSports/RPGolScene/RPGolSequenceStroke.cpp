#include <Pack/RPSports/RPGolScene/RPGolSequenceStroke.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysMessageWinMgr.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolCup.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlUnit.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

#include <egg/core.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// Sounds of the audience (RPGolPlayer::ESe): StartSe plays at once. RequestSe
// waits for the end of the shot, and RequestLowSe for its result.

//! Distances that decide the reaction of the audience (RequestEndSe)
static const f32 sNearDist = RPGolUtlUnit::FromYard(60.0f);
static const f32 sFarDist = RPGolUtlUnit::FromYard(100.0f);

static inline RPGolSequenceStroke* GetSequence() {
    return RPGolSequenceManager::GetInstance()->GetStroke();
}

/**
 * @brief Tests whether a layout is closed
 */
static inline bool IsLayoutFinished(int layout) {
    return RPGolLayoutManager::GetInstance()->IsFinished(layout);
}

static inline bool IsTextEnd(int type) {
    return RPSportsBaseScene::GetInstance()->GetWipeText3D()->IsTextEnd(type);
}

static inline RPGolPlayer* GetPlayer() {
    return RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
}

static inline RPGolBall* GetBall() {
    return RPGolBallManager::GetInstance()->GetCurrentBall();
}

static inline const RPGolVec3& GetPinPos() {
    return RPGolFieldManager::GetInstance()->GetPinPos();
}

static inline f32 DistSqXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq();
}

static inline f32 DistXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    return nw4r::math::FSqrt(DistSqXZ(rA, rB));
}

/**
 * @brief Tests whether two points are within a distance on the ground
 */
static inline bool IsNearXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                            f32 dist) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq() < dist * dist;
}

/**
 * @brief Tests whether two points are more than a distance apart on the ground
 */
static inline bool IsFarXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                           f32 dist) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq() > dist * dist;
}

static inline BOOL IsPar3() {
    return RPGolConfig::GetCurrentPar() == 3;
}

static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}

static inline f32 ToDeg(f32 rad) {
    return 57.29578f * rad;
}

static inline f32 Pow(f32 base, f32 exp) {
    return nw4r::math::FExp(exp * nw4r::math::FLog(base));
}

/**
 * @brief Gets the icon for the place of the ball (RPGolLayoutArg::mLie)
 */
int RPGolSequenceStroke::GetLie(const RPGolBall* pBall) {
    if (pBall->IsOnGreen()) {
        return RPGolLayoutArg::ELie_Green;
    }
    if (pBall->mState == RPGolBall::EState_OB) {
        return RPGolLayoutArg::ELie_OB;
    }
    if (pBall->mState == RPGolBall::EState_Valley) {
        return RPGolLayoutArg::ELie_OB;
    }
    if (pBall->mState == RPGolBall::EState_Water) {
        return RPGolLayoutArg::ELie_Water;
    }

    switch (pBall->mAttr) {
    default:
        return RPGolLayoutArg::ELie_Fairway;
    case RPGolKColManager::EAttribute_Rough:
        return RPGolLayoutArg::ELie_Rough;
    case RPGolKColManager::EAttribute_Bunker:
        return RPGolLayoutArg::ELie_Bunker;
    case RPGolKColManager::EAttribute_GreenEdge:
        return RPGolLayoutArg::ELie_GreenEdge;
    case RPGolKColManager::EAttribute_OB:
        return RPGolLayoutArg::ELie_OB;
    case RPGolKColManager::EAttribute_SandOB:
        return RPGolLayoutArg::ELie_OB;
    }
}

/**
 * @brief Sets the hole number, the wind and a random pin, and prepares the
 * first shot
 */
void RPGolSequenceStroke::HoleStart::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        int par = RPGolConfig::GetCurrentPar();
        pArg->mHoleNo = RPGolConfig::GetHoleNo();
        pArg->mPar = par;
        pArg->mMode = RPGolLayoutArg::EMode_Stroke;

        int speed;
        int dir;
        RPGolConfig::GetInstance()->GetWind(&dir, &speed);
        RPGolFieldManager::GetInstance()->SetWind(dir, speed);
        RPGolConfig::GetInstance()->SelectRandomPin();
        RPGolFieldManager::GetInstance()->SetupPin();
    }

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mHoleDemo);
}

/**
 * @brief Passes the total scores of all players, relative to par, to the layout
 */
static inline void SetParScores(RPGolLayoutManager* pLayout) {
    int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    for (int i = 0; i < playerNum; i++) {
        int score = RPGolConfig::GetTotalParScore(i, FALSE);
        pLayout->GetArg()->scores[i] = score;
    }
}

/**
 * @brief Shows the hole with the demo camera, its data and the scores so far
 * @details The A Button skips it. With one player, the view of the shot
 * follows. With more, the player is shown first.
 */
void RPGolSequenceStroke::HoleDemo::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolCameraManager::GetInstance()->StartDemo();

        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->GetArg()->playerNum =
            RPGolPlayerManager::GetInstance()->GetPlayerNum();
        bool isFirst = RPGolConfig::IsFirstHole();
        pLayout->GetArg()->noRanking = isFirst;

        int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
        SetParScores(pLayout);

        pLayout->Show(RPGolLayoutManager::ELayout_HoleDemo, true);
        pLayout->Show(RPGolLayoutManager::ELayout_PlayerRecord, true);
        RPSndAudioMgr::GetInstance()->startStreamOnce(
            BGM_CoursePresentationDemo);
    }

    bool skip = RPSysCoreController::getActiveController()->downTrigger(
        EGG::cCORE_BUTTON_A);
    bool demo = RPGolCameraManager::GetInstance()->IsDemo();
    if (StepWhile(demo, skip)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->Show(RPGolLayoutManager::ELayout_HoleDemo, false);
        pLayout->Show(RPGolLayoutManager::ELayout_PlayerRecord, false);
        RPSndAudioMgr::GetInstance()->stopStream(60);
    }

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        if (RPGolPlayerManager::GetInstance()->GetPlayerNum() == 1) {
            RPGolCameraManager::StartShot();
        } else {
            RPGolCameraManager::StartPlayerView();
        }
    }

    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mPlayerChange);
}

/**
 * @brief Shows the name of the player and the number of the stroke
 */
void RPGolSequenceStroke::PlayerChange::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        pArg->player = RPGolPlayerManager::GetInstance()->GetCurrentIndex();
        pArg->mShotNo = GetPlayer()->mScore;
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_PlayerChange, true);
    }

    if (StepWhile(!IsLayoutFinished(RPGolLayoutManager::ELayout_PlayerChange),
                  false)) {
        return;
    }

    if (RPGolPlayerManager::GetInstance()->GetPlayerNum() != 1) {
        if (Step() && NextStep()) {
            StartWipe();
        }
        if (StepFrame(1, false)) {
            return;
        }

        if (Step() && NextStep()) {
            RPGolCameraManager::StartShot();
        }
        if (StepWhile(!IsWipeEnd(), false)) {
            return;
        }
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

/**
 * @brief Lets the player shoot, and waits until the ball stops or is lost
 * @details The first shot of a game can start with an explanation of the
 * controls (CalcExplain).
 */
void RPGolSequenceStroke::Shot::Calc() {
    BeginStep();

    // Prepare the shot and its displays
    if (Step() && NextStep()) {
        RPGolSequenceStroke* pSequence = GetSequence();
        RPGolBallManager::GetInstance()->KeepBalloons();
        pSequence->mIsNearEnd = false;
        pSequence->mIsNearPass = false;
        pSequence->mHasTouchedRim = false;
        pSequence->mPassTimer = 0;

        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->Show(RPGolLayoutManager::ELayout_ShotInfo, true);
        pLayout->GetArg()->mIsHideInfo = false;

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoom();
        RPGolPlayerManager::GetInstance()->ShowGauge();
        RPGolPlayerManager::GetInstance()->SetupExplain();
    }

    // Explain the controls to new players
    if (Step() && NextStep()) {
        RPGolSequenceStroke* pSequence = GetSequence();
        if (RPGolPlayerManager::GetInstance()->IsExplain()) {
            RPGolLayoutManager::GetInstance()->Show(
                RPGolLayoutManager::ELayout_Explain, true);
            RPGolLayoutManager::GetInstance()->GetArg()->mExplainAnm =
                RPGolLayoutArg::EExplainAnm_Swing;
            pSequence->mExplainState = EExplain_Start;
        } else {
            RPGolLayoutManager::GetInstance()->Show(
                RPGolLayoutManager::ELayout_Explain, false);
            pSequence->mExplainState = EExplain_None;
        }
    }

    if (IsStep()) {
        GetSequence()->CalcExplain();
    }
    if (StepWhile(RPGolPlayerManager::GetInstance()->IsExplain() ||
                      !RPGolLayoutManager::GetInstance()->IsFinished(
                          RPGolLayoutManager::ELayout_Explain),
                  false)) {
        return;
    }

    // Wait for the shot
    if (Step() && NextStep()) {
        RPGolPlayerManager::GetInstance()->EnableShot();
    }

    if (IsStep()) {
        RPGolPlayerManager::GetInstance()->UpdateLayout();
        RPGolSequenceManager::CalcGuide();
    }

    RPGolBall* pBall = GetBall();
    if (StepWhile(!pBall->IsMoving() || RPGolSequenceManager::IsGuideEnd(),
                  false)) {
        return;
    }

    // Follow the ball
    if (Step() && NextStep()) {
        RPGolSequenceManager::StartGuide(false);
    }

    if (IsStep()) {
        GetSequence()->CalcMoveSe();
    }
    if (StepWhile(pBall->IsMoving() &&
                      pBall->mState == RPGolBall::EState_Normal,
                  false)) {
        return;
    }

    // The audience reacts, and the result comes 45 frames later
    if (Step() && NextStep()) {
        GetSequence()->RequestEndSe();
        GetPlayer()->StartRequestedSe();
    }
    if (StepFrame(45, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);
        GetPlayer()->SetResult(FALSE, FALSE);

        switch (GetPlayer()->mResult) {
        case RPGolPlayer::EResult_OB:
            GetPlayer()->RequestLowSe(RPGolPlayer::ESe_Pity);
            break;
        }
    }

    if (GetPlayer()->mResult == RPGolPlayer::EResult_CupIn) {
        RPGolSequenceManager::SetNext(&GetSequence()->mCupIn);
    } else {
        RPGolSequenceManager::SetNext(&GetSequence()->mShotResult);
    }
}

/**
 * @brief Shows the result of the hole for a player whose ball is in the cup
 */
void RPGolSequenceStroke::CupIn::Calc() {
    BeginStep();

    // "Chip in", if the shot was not a putt
    if (Step() && NextStep()) {
        int score = GetPlayer()->mScore;
        if (score != 1 && RPGolClubManager::GetInstance()->GetClubType() !=
                              RPGolClubManager::EClub_PT) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
                0, RPSportsText3D::EType_ChipIn, false, 0.0f, 0.0f);

            switch (score - RPGolConfig::GetCurrentPar()) {
            case -3:
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    VOICE_TR_ChipIn_Albatross);
                break;
            case -2:
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    VOICE_TR_ChipIn_Eagle);
                break;
            case -1:
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    VOICE_TR_ChipIn_Birdie);
                break;
            default:
                RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_ChipIn);
                break;
            }
        }

        GetPlayer()->StartLowSe();
    }

    if (StepFrame(0, false)) {
        return;
    }
    if (StepWhile(!IsTextEnd(RPSportsText3D::EType_ChipIn),
                  false)) {
        return;
    }

    // Name of the score, or "Hole in one"
    if (Step() && NextStep()) {
        GetSequence()->ShowResult();
        RPGolPlayerManager::SetHoleOut();
    }

    if (StepWhile(
            !RPGolLayoutManager::GetInstance()->IsFinished(
                RPGolLayoutManager::ELayout_HoleOutText) ||
                !RPSportsBaseScene::GetInstance()->GetWipeText3D()->IsTextEnd(
                    RPSportsText3D::EType_HoleInOne),
            false)) {
        return;
    }

    if (Step() && NextStep()) {
        if (RPGolPlayerManager::GetInstance()->IsAllHoleOut()) {
            RPGolSequenceManager::SetNext(&GetSequence()->mNextHole);
        }
    }

    // NOTE: mNextHole takes over in the next frame, during this wait. If the
    // wait were already over here, mNextShot would replace it.
    if (StepWhile(RPGolSequenceManager::GetFrame() < 358, false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mNextShot);
}

/**
 * @brief Gets the distance from the ball to the pin, seen from above
 */
static inline f32 GetPinDist(const RPGolBall* pBall) {
    const RPGolVec3& rPos = pBall->GetPos();
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    return nw4r::math::FSqrt(DistSqXZ(rPos, rPin));
}

/**
 * @brief Shows the lie and the distance to the pin for two seconds, or until
 * the player presses the A Button
 */
void RPGolSequenceStroke::ShotResult::Calc() {
    BeginStep();

    // Show the lie and the distance
    if (Step() && NextStep()) {
        RPGolBall* pBall = GetBall();
        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        pArg->SetPinDistance(GetPinDist(pBall));
        pArg->mIsFeet = pBall->IsOnGreen();
        pArg->mIsOutOfRange = false;
        pArg->mIsTryAgain = false;
        pArg->mLie = GetLie(pBall);
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_LiePinTA, true);

        if (GetPlayer()->mResult == RPGolPlayer::EResult_Normal) {
            RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_BallStop);
        }

        // Praise a shot from off the green that leaves a putt for par or
        // better. "Nice approach" is for less than 3 meters.
        {
            RPGolBall* pBall = GetBall();
            int par = RPGolConfig::GetCurrentPar();
            int score = GetPlayer()->mScore;
            f32 dist = GetBall()->GetCupDistance();
            if (!GetPlayer()->IsOnGreen() && score - par <= -1) {
                if (dist < 30.0f) {
                    RPSndAudioMgr::GetInstance()->startSystemSe(
                        VOICE_TR_NiceApproach);
                } else if (pBall->IsOnGreen()) {
                    RPSndAudioMgr::GetInstance()->startSystemSe(
                        VOICE_TR_NiceOn);
                }
            }
        }

        GetPlayer()->StartLowSe();
    }

    if (StepFrame(120, IsPressA())) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_LiePinTA, false);
    }
    if (StepWhile(!IsLayoutFinished(RPGolLayoutManager::ELayout_LiePinTA),
                  false)) {
        return;
    }

    // The hole ends at three times par
    if (GetPlayer()->IsMaxScore()) {
        RPGolSequenceManager::SetNext(&GetSequence()->mGiveUp);
    } else {
        RPGolSequenceManager::SetNext(&GetSequence()->mNextShot);
    }
}

/**
 * @brief Ends the hole for a player with a score of three times par
 */
void RPGolSequenceStroke::GiveUp::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->Show(RPGolLayoutManager::ELayout_GiveUp, true);
        // Relative to par
        int score =
            RPGolConfig::GetCurrentPar() * 3 - RPGolConfig::GetCurrentPar();
        pLayout->GetArg()->mGiveUpScore = score;
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_GiveUp);
        GetPlayer()->SetMaxScore();
    }

    if (StepWhile(!IsLayoutFinished(RPGolLayoutManager::ELayout_GiveUp),
                  false)) {
        return;
    }

    if (RPGolPlayerManager::GetInstance()->IsAllHoleOut()) {
        RPGolSequenceManager::SetNext(&GetSequence()->mNextHole);
    } else {
        RPGolSequenceManager::SetNext(&GetSequence()->mNextShot);
    }
}

/**
 * @brief Fades to the shot of the next player, see RPGolPlayerManager
 */
void RPGolSequenceStroke::NextShot::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolBall* pBall = GetBall();
        if (pBall->IsMoving()) {
            pBall->Stop();
        }

        RPGolMain::GetInstance()->SetupShot(FALSE);
        if (RPGolPlayerManager::GetInstance()->GetPlayerNum() != 1) {
            RPGolCameraManager::StartPlayerView();
        }
    }

    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mPlayerChange);
}

/**
 * @brief Saves the scores, and loads the scene again for the next hole
 * @details After the last hole, the scorecard follows instead.
 */
void RPGolSequenceStroke::NextHole::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        if (!RPGolConfig::GetInstance()->NextHole()) {
            RPGolSequenceManager::SetNext(&GetSequence()->mScorecard);
        }
    }

    // Counted from the end of the shot
    if (StepWhile(RPGolSequenceManager::GetFrame() < 258, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPSndObjMgr::stopAllActorSound(80);
    }
    if (StepFrame(40, false)) {
        return;
    }

    // -1 is the current scene
    RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(-1, true);
}

/**
 * @brief Fades to the view of the result, and shows the scorecard until the
 * player closes it
 */
void RPGolSequenceStroke::Scorecard::Calc() {
    BeginStep();

    // Counted from the end of the last shot
    if (StepWhile(RPGolSequenceManager::GetFrame() < 298, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPSndObjMgr::stopAllActorSound(60);
    }
    if (StepFrame(20, false)) {
        return;
    }

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetHideGauge(true);
        RPGolCameraManager::GetInstance()->StartResult();
        RPGolMain::GetInstance()->DisablePause();
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_GameResultDisp);
    }

    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }
    if (StepFrame(30, false)) {
        return;
    }

    if (Step() && NextStep()) {
        GetSequence()->SetupScorecard();
    }
    if (StepWhile(
            !IsLayoutFinished(RPGolLayoutManager::ELayout_BwgGlfScorecard),
            false)) {
        return;
    }
    if (StepFrame(1, false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mFinalResult);
}

/**
 * @brief Updates the records of the players, and starts the result of the game
 * @details Each hole adds one to the play count.
 */
void RPGolSequenceStroke::FinalResult::Calc() {
    BeginStep();

    if (StepFrame(0, false)) {
        return;
    }

    if (Step() && NextStep()) {
        GetSequence()->UpdateSkillLevel();

        int i;
        u16 holeNum;
        int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
        holeNum = RPGolConfig::GetHoleNum();
        for (i = 0; i < playerNum; i++) {
            RPSportsPlayerMgr::GetInstance()
                ->GetPlayer(i)
                ->AddStandardPlayCount(holeNum);
        }

        GetSequence()->UpdateAceCount();
        RPSportsBaseScene::GetInstance()->StartNormalResult();
    }
}

/**
 * @brief Shows the score of the hole by its name, and starts its fanfare
 * @details A score of more than three over par is shown as a number. A hole in
 * one has a 3D text instead.
 */
void RPGolSequenceStroke::ShowResult() {
    int par = RPGolConfig::GetCurrentPar();
    int score = GetPlayer()->mScore;

    if (score == 1) {
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_HoleInOne);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_HoleInOne);
        RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
            0, RPSportsText3D::EType_HoleInOne, false, 0.0f, 0.0f);
        return;
    }

    int result = score - par;
    switch (result) {
    case -3:
        result = RPGolLayoutArg::RESULT_NAME + 1; // Albatross
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Albatross);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceAlbatross);
        break;
    case -2:
        result = RPGolLayoutArg::RESULT_NAME + 2; // Eagle
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Eagle);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceEagle);
        break;
    case -1:
        result = RPGolLayoutArg::RESULT_NAME + 3; // Birdie
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Birdie);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceBirdie);
        break;
    case 0:
        result = RPGolLayoutArg::RESULT_NAME + 4; // Par
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Par);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NicePar);
        break;
    case 1:
        result = RPGolLayoutArg::RESULT_NAME + 5; // Bogey
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Bogey);
        break;
    case 2:
        result = RPGolLayoutArg::RESULT_NAME + 6; // Double bogey
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_DoubleBogey);
        break;
    case 3:
        result = RPGolLayoutArg::RESULT_NAME + 7; // Triple bogey
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_DoubleBogey);
        break;
    default:
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_DoubleBogey);
        break;
    }

    RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
    pLayout->Show(RPGolLayoutManager::ELayout_HoleOutText, true);
    pLayout->GetArg()->mResult = result;
}

/**
 * @brief Fills the scorecard, and saves new best scores
 * @details The best score is kept for each course, relative to par.
 */
void RPGolSequenceStroke::SetupScorecard() {
    RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
    pLayout->Show(RPGolLayoutManager::ELayout_BwgGlfScorecard, true);

    int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    int holeNum = RPGolConfig::GetHoleNum();
    int startHole = RPGolConfig::GetHole(0);

    RPGolLayoutArg* pArg = pLayout->GetArg();
    pArg->playerNum = playerNum;
    pArg->mHoleNum = holeNum;
    pArg->mStartHole = startHole;
    pArg->player = 0;

    for (int i = 0; i < RPGolLayoutArg::HOLE_MAX; i++) {
        pArg->mPars[i] = RPGolConfig::GetPar(i);
    }

    for (int i = 0; i < holeNum; i++) {
        for (int j = 0; j < playerNum; j++) {
            pArg->mScores[j][i + startHole] = RPGolConfig::GetScore(i, j);
        }
    }

    for (int i = 0; i < playerNum; i++) {
        RPSportsPlayer* pPlayer =
            RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
        u32 course = RPSportsStaticMem::instance()->GetGolCourse();
        int best = pPlayer->GetGolStandardBest(
            static_cast<RPSportsPlayerData::ECourse>(course));
        int score = RPGolConfig::GetTotalParScore(i, TRUE);
        if (score < best) {
            pPlayer->SetGolStandardBest(
                score, static_cast<RPSportsPlayerData::ECourse>(course));
            pArg->isNewBest[i] = true;
        } else {
            pArg->isNewBest[i] = false;
        }
    }
}

/**
 * @brief Changes the skill levels of all players after the game
 * @details Each hole takes 3 percent of the level away, and adds the points for
 * its score to par. The same score gives more on a later hole of the course.
 */
void RPGolSequenceStroke::UpdateSkillLevel() {
    RPSportsLytSkillGraph* pGraph =
        RPSportsBaseScene::GetInstance()->GetLytSkillGraph();

    int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    for (int i = 0; i < playerNum; i++) {
        f32 level = pGraph->GetSkillLevel(i);
        for (int j = 0; j < RPGolConfig::GetHoleNum(); j++) {
            f32 score = RPGolConfig::GetParScore(j, i);
            f32 diff = score - RPGolConfig::GetHole(j) / 8.0f;
            level = 0.97f * level + GetSkillGain(diff);
        }
        pGraph->SetSkillLevel(i, level);
    }
}

/**
 * @brief Gets the skill points for a score
 * @details Zero gives 30 points. They halve for every two strokes more.
 *
 * @param diff Score to par, less a bonus for later holes
 */
// MATCH: Only inlined. The order of the constants shows its place.
f32 RPGolSequenceStroke::GetSkillGain(f32 diff) {
    f32 gain = Pow(2.0f, -diff / 2.0f);
    gain *= 30.0f;
    return gain;
}

/**
 * @brief Counts the holes in one of the game, and marks their holes for the
 * mails
 */
void RPGolSequenceStroke::UpdateAceCount() {
    int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    RPGolConfig::GetHoleNum();

    for (int i = 0; i < playerNum; i++) {
        RPSportsPlayer* pPlayer =
            RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
        for (int j = 0; j < RPGolConfig::GetHoleNum(); j++) {
            if (RPGolConfig::GetScore(j, i) == 1) {
                int count = pPlayer->GetGolAceCount();
                if (count < 255u) {
                    pPlayer->SetGolAceCount(count + 1);
                }
                pPlayer->SetHoleInOne(RPGolConfig::GetHole(j) + 1, 1);
            }
        }
    }
}

/**
 * @brief Selects the sounds of the audience for the end of the shot
 * @details It also restarts RPGolSequenceManager::GetFrame, which times the
 * change to the next hole.
 */
void RPGolSequenceStroke::RequestEndSe() {
    RPGolBall* pBall = GetBall();
    RPGolPlayer* pPlayer = GetPlayer();
    const RPGolVec3& rPos = pBall->GetPos();
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    int par = RPGolConfig::GetCurrentPar();
    int score = pPlayer->mScore;

    switch (pBall->mAttr) {
    case RPGolKColManager::EAttribute_Bunker:
        // Pity if the ball is far from the pin, or has hardly rolled. The
        // second case leaves out the first two strokes of a par 5.
        if (IsFarXZ(rPos, rPin, sNearDist)) {
            GetPlayer()->RequestSe(RPGolPlayer::ESe_Pity);
        } else if ((par != 5 || score > 2) &&
                   IsNearXZ(pBall->mLandPos, rPos, 30.0f)) {
            GetPlayer()->RequestSe(RPGolPlayer::ESe_Pity);
        }
        break;

    case RPGolKColManager::EAttribute_Fairway:
    case RPGolKColManager::EAttribute_GreenEdge: {
        // Cheer for a tee shot with the wood at 90 to 100 percent
        if (!IsPar3() &&
            pPlayer->mGroundAttr == RPGolKColManager::EAttribute_Tee &&
            RPGolClubManager::GetInstance()->GetClubType() ==
                RPGolClubManager::EClub_WD) {
            f32 power = pPlayer->GetShotPower();
            if (RPGolSwing::NICE_SHOT_POWER < power && power < 1.0f) {
                GetPlayer()->RequestLowSe(RPGolPlayer::ESe_Cheer);
            }
        }

        // Applause for a long shot that did not start near the pin
        bool isNear = IsNearXZ(pPlayer->mBallPos, rPin, sNearDist);
        bool isShort = IsNearXZ(pPlayer->mBallPos, rPos, sFarDist);
        if (!isNear && !isShort) {
            GetPlayer()->RequestLowSe(RPGolPlayer::ESe_Applause);
        }
        break;
    }

    case RPGolKColManager::EAttribute_Green:
        // Applause for a shot onto the green, a cheer if it leaves a putt for
        // par or better, and admiration within 3 meters of the pin
        if (!pPlayer->IsOnGreen()) {
            GetPlayer()->RequestSe(RPGolPlayer::ESe_Applause);
            if (score - par <= -1) {
                GetPlayer()->RequestLowSe(RPGolPlayer::ESe_Cheer);
            }
            if (IsNearXZ(rPos, rPin, 30.0f)) {
                GetPlayer()->RequestSe(RPGolPlayer::ESe_Admire);
            }
        }
        break;
    }

    // Pity for a putt that leaves the green
    if (pPlayer->IsOnGreen() && !pBall->IsOnGreen()) {
        GetPlayer()->RequestLowSe(RPGolPlayer::ESe_Pity);
    }

    // In the cup: applause, admiration from more than 10 meters, a cheer under
    // par, and the cheer for a hole in one for par or better from off the green
    if (pBall->IsInCup()) {
        GetPlayer()->RequestSe(RPGolPlayer::ESe_Applause);
        if (pPlayer->GetPinDistanceXZ() > 100.0f) {
            GetPlayer()->StartSe(RPGolPlayer::ESe_Admire);
        }

        int result = score - par;
        if (result <= -1) {
            GetPlayer()->RequestLowSe(RPGolPlayer::ESe_Cheer);
        }
        if (result <= 0 && !pPlayer->IsOnGreen()) {
            GetPlayer()->StartSe(RPGolPlayer::ESe_HoleInOne);
        }
    }

    // Pity for a ball in the water
    if (pBall->mState == RPGolBall::EState_Water) {
        GetPlayer()->StartSe(RPGolPlayer::ESe_Pity);
    }

    RPGolSequenceManager::ResetFrame();
}

/**
 * @brief Starts the sounds of the audience while the ball moves
 * @details It uses the simulation of the shot (RPGolBall::IsPredicted), so the
 * audience can react before the ball arrives.
 */
void RPGolSequenceStroke::CalcMoveSe() {
    RPGolBall* pBall = GetBall();
    RPGolPlayer* pPlayer = GetPlayer();
    const RPGolVec3& rPin = GetPinPos();

    if (!pBall->IsPredicted()) {
        return;
    }

    int frame = pBall->GetFrame();
    int endFrame = pBall->GetEndFrame();
    const RPGolVec3& rNearest = pBall->mNearestPos;
    int nearestFrame = pBall->GetNearestFrame();
    const RPGolVec3& rPos = pBall->GetPos();

    // Expectation, but not for a putt from up to 10 meters, or for a ball that
    // will hit the pin
    if (pPlayer->GetPinDistanceXZ() > 100.0f || !pPlayer->IsPutt()) {
        if (!pBall->mIsSimHitPin) {
            f32 distSq = DistSqXZ(pBall->mEndPos, rPin);
            // The ball will stop within 0.6 meters in less than a second
            if (!mIsNearEnd && distSq < 36.0f && endFrame - frame < 60) {
                GetPlayer()->StartSe(RPGolPlayer::ESe_Expect);
                mIsNearEnd = true;
            }

            // The ball will stop within 7.5 meters, and before that pass within
            // 0.75 meters. It must roll toward the pin.
            if (!mIsNearEnd && !mIsNearPass && distSq < 5625.0f &&
                IsNearXZ(rNearest, rPin, 7.5f) && nearestFrame - frame >= 20 &&
                nearestFrame - frame <= 60) {
                RPGolVec2 toNearest;
                RPGolVec2 toPin;
                RPGolMath::SubXZ(&toNearest, rNearest, rPos);
                RPGolMath::SubXZ(&toPin, rPin, rPos);
                f32 angle = ToDeg(Abs(RPGolMath::GetAngle(toNearest, toPin)));
                if (angle < 15.0f) {
                    GetPlayer()->StartSe(RPGolPlayer::ESe_Expect);
                    mIsNearPass = true;
                }
            }
        }
    }

    f32 radius = RPGolCup::GetRadius() + 2.0f * RPGolBall::GetRadius();

    // Disappointment if the ball stops close to the cup, or passes it
    if (mIsNearEnd && !pBall->IsMoving() && !pBall->IsInCup()) {
        GetPlayer()->StartSe(RPGolPlayer::ESe_Disappoint);
    }

    if (!mIsNearEnd && mIsNearPass && !pBall->IsEndInCup()) {
        if ((frame >= nearestFrame && IsFarXZ(rPos, rPin, radius)) ||
            !pBall->IsMoving()) {
            GetPlayer()->StartSe(RPGolPlayer::ESe_Disappoint);
        }
    }

    // Big cheer when the expected ball falls into the cup
    if ((mIsNearEnd || mIsNearPass) && pBall->IsPredicted() &&
        pBall->IsEndInCup() && rPos.y < rPin.y &&
        IsNearXZ(rPos, rPin, RPGolCup::GetRadius())) {
        GetPlayer()->StartSe(RPGolPlayer::ESe_BigCheer);
    }

    // Pity for a miss from less than 2 meters
    if (!pBall->IsMoving() && !pBall->IsInCup() &&
        pPlayer->GetPinDistanceXZ() < 20.0f) {
        GetPlayer()->StartSe(RPGolPlayer::ESe_Pity);
    }

    // Pity for a ball that touches the rim and rolls on
    if (pBall->mAttr == RPGolKColManager::EAttribute_CupSide) {
        mHasTouchedRim = true;
    }
    if (mHasTouchedRim && IsFarXZ(rPos, rPin, radius)) {
        if (++mPassTimer > 20) {
            GetPlayer()->StartSe(RPGolPlayer::ESe_Pity);
        }
    }
}

/**
 * @brief Updates the explanation of the controls, a window with five messages
 * @details The Minus Button skips it. RPGolPlayerManager::SetupExplain decides
 * who gets it.
 */
void RPGolSequenceStroke::CalcExplain() {
    RPGolPlayerManager::GetInstance()->UpdateLayout();

    bool skip = false;
    if (RPSportsBaseScene::GetInstance()->IsSkipDemo(GetPlayer()->mChannel)) {
        skip = true;
    }

    if (skip) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_Explain, false);
        RPGolPlayerManager::GetInstance()->EndExplain();
        mExplainState = EExplain_None;
        RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
        return;
    }

    switch (mExplainState) {
    case EExplain_None:
        return;

    case EExplain_Start: {
        RPSysMessageWinMgr* pWindow = RP_GET_INSTANCE(RPSysMessageWinMgr);
        pWindow->setWindow(RPSysMessageWinMgr::EWindowType_B,
                           RPSysMessageWinMgr::EPosition_Top);
        pWindow->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C30, 0);
        pWindow->open(false, 0);
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_OPEN);
        GetPlayer()->EndStance(false);
        mExplainState = EExplain_Swing;
        mExplainTimer = 0;
        break;
    }

    case EExplain_Swing:
        // Until the player swings with more than half the power
        if (++mExplainTimer >= 10) {
            if (mExplainTimer == 10) {
                RPSndAudioMgr::GetInstance()->startWaveSound("Bgm_Tutorial");
            }
            if (GetPlayer()->mpSwing->mGauge > 0.5f) {
                mExplainState = EExplain_Gauge;
            }
        }
        break;

    case EExplain_Gauge:
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C31, 0);
        mExplainState = EExplain_GaugeWait;
        mMessageTimer = 0;
        break;

    case EExplain_GaugeWait:
        if (++mMessageTimer > 300) {
            mExplainState = EExplain_Power;
        }
        break;

    case EExplain_Power:
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C32, 0);
        mExplainState = EExplain_PowerWait;
        mMessageTimer = 0;
        break;

    case EExplain_PowerWait:
        if (++mMessageTimer > 450) {
            mExplainState = EExplain_Practice;
        }
        break;

    case EExplain_Practice:
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C33, 0);
        mExplainState = EExplain_PracticeWait;
        mMessageTimer = 0;
        break;

    case EExplain_PracticeWait:
        if (++mMessageTimer > 450) {
            mExplainState = EExplain_Shot;
            RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
        }
        break;

    case EExplain_Shot: {
        RPGolLayoutManager::GetInstance()->GetArg()->mExplainAnm =
            RPGolLayoutArg::EExplainAnm_Shot;
        RPSysMessageWinMgr* pWindow = RP_GET_INSTANCE(RPSysMessageWinMgr);
        pWindow->setWindow(RPSysMessageWinMgr::EWindowType_B,
                           RPSysMessageWinMgr::EPosition_Top);
        pWindow->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C34, 0);
        pWindow->open(false, 0);
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_OPEN);
        mExplainState = EExplain_ShotWait;
        break;
    }

    case EExplain_ShotWait:
        // Until the player holds the Wii Remote down and presses A
        if (GetPlayer()->mpSwing->CanAddress() &&
            GetPlayer()->GetController()->down(EGG::cCORE_BUTTON_A)) {
            RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
            RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_CLOSE);
            mCloseTimer = 20;
            mExplainState = EExplain_Close;
        }
        break;

    case EExplain_Close:
        if (--mCloseTimer < 0 &&
            !RP_GET_INSTANCE(RPSysMessageWinMgr)->isActive()) {
            RPGolLayoutManager::GetInstance()->Show(
                RPGolLayoutManager::ELayout_Explain, false);
            RPGolPlayerManager::GetInstance()->EndExplain();
            mExplainState = EExplain_None;
        }
        break;
    }
}
