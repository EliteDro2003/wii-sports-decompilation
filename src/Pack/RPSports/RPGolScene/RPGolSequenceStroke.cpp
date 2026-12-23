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

//! Distances that decide the reaction of the audience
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

int RPGolSequenceStroke::GetLie(const RPGolBall* pBall) {
    if (pBall->IsOnGreen()) {
        return RPGolLayoutArg::ELie_Green;
    }
    if (pBall->mState == RPGolBall::EState_OB) {
        return RPGolLayoutArg::ELie_OB;
    }
    if (pBall->mState == RPGolBall::EState_3) {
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

void RPGolSequenceStroke::HoleStart::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        int par = RPGolConfig::GetCurrentPar();
        pArg->mHoleNo = RPGolConfig::GetHoleNo();
        pArg->mPar = par;
        pArg->mMode = RPGolLayoutArg::EMode_HoleInfo;

        int speed;
        int dir;
        RPGolConfig::GetInstance()->GetWind(&dir, &speed);
        RPGolFieldManager::GetInstance()->SetWind(dir, speed);
        RPGolConfig::GetInstance()->SelectRandomPin();
        RPGolFieldManager::GetInstance()->SetupTraining();
    }

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mHoleDemo);
}

static inline void SetParScores(RPGolLayoutManager* pLayout) {
    int playerNum = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    for (int i = 0; i < playerNum; i++) {
        int score = RPGolConfig::GetTotalParScore(i, FALSE);
        pLayout->GetArg()->scores[i] = score;
    }
}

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

void RPGolSequenceStroke::Shot::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolSequenceStroke* pSequence = GetSequence();
        RPGolBallManager::GetInstance()->HideBalloons();
        pSequence->mIsNearEnd = false;
        pSequence->mIsNearPass = false;
        pSequence->mIsCupSide = false;
        pSequence->mPassTimer = 0;

        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->Show(RPGolLayoutManager::ELayout_ShotInfo, true);
        pLayout->GetArg()->mIsHideMap = false;

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoom();
        RPGolPlayerManager::GetInstance()->ShowGauge();
        RPGolPlayerManager::GetInstance()->SetupExplain();
    }

    if (Step() && NextStep()) {
        RPGolSequenceStroke* pSequence = GetSequence();
        if (RPGolPlayerManager::GetInstance()->IsExplain()) {
            RPGolLayoutManager::GetInstance()->Show(
                RPGolLayoutManager::ELayout_Explain, true);
            RPGolLayoutManager::GetInstance()->GetArg()->mExplainAnm = 0;
            pSequence->mExplainState = 1;
        } else {
            RPGolLayoutManager::GetInstance()->Show(
                RPGolLayoutManager::ELayout_Explain, false);
            pSequence->mExplainState = 0;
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
            GetPlayer()->RequestLowSe(4);
            break;
        }
    }

    if (GetPlayer()->mResult == RPGolPlayer::EResult_CupIn) {
        RPGolSequenceManager::SetNext(&GetSequence()->mCupIn);
    } else {
        RPGolSequenceManager::SetNext(&GetSequence()->mShotResult);
    }
}

void RPGolSequenceStroke::CupIn::Calc() {
    BeginStep();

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

    if (StepWhile(RPGolSequenceManager::GetFrame() < 358, false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mNextShot);
}

static inline f32 GetPinDist(const RPGolBall* pBall) {
    const RPGolVec3& rPos = pBall->GetPos();
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    return nw4r::math::FSqrt(DistSqXZ(rPos, rPin));
}

void RPGolSequenceStroke::ShotResult::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolBall* pBall = GetBall();
        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        pArg->SetShotDistance(GetPinDist(pBall));
        pArg->mIsFeet = pBall->IsOnGreen();
        pArg->mIsOutOfRange = false;
        pArg->mIsTryAgain = false;
        pArg->mLie = GetLie(pBall);
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_LiePinTA, true);

        if (GetPlayer()->mResult == RPGolPlayer::EResult_Normal) {
            RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_BallStop);
        }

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

    if (GetPlayer()->IsMaxScore()) {
        RPGolSequenceManager::SetNext(&GetSequence()->mGiveUp);
    } else {
        RPGolSequenceManager::SetNext(&GetSequence()->mNextShot);
    }
}

void RPGolSequenceStroke::GiveUp::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->Show(RPGolLayoutManager::ELayout_GiveUp, true);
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

void RPGolSequenceStroke::NextHole::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        if (!RPGolConfig::GetInstance()->NextHole()) {
            RPGolSequenceManager::SetNext(&GetSequence()->mScorecard);
        }
    }

    if (StepWhile(RPGolSequenceManager::GetFrame() < 258, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPSndObjMgr::stopAllActorSound(80);
    }
    if (StepFrame(40, false)) {
        return;
    }

    RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(-1, true);
}

void RPGolSequenceStroke::Scorecard::Calc() {
    BeginStep();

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
        RPGolMain::GetInstance()->SetUnk11(true);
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
        result = RPGolLayoutArg::RESULT_NAME + 1;
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Albatross);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceAlbatross);
        break;
    case -2:
        result = RPGolLayoutArg::RESULT_NAME + 2;
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Eagle);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceEagle);
        break;
    case -1:
        result = RPGolLayoutArg::RESULT_NAME + 3;
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Birdie);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceBirdie);
        break;
    case 0:
        result = RPGolLayoutArg::RESULT_NAME + 4;
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Par);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NicePar);
        break;
    case 1:
        result = RPGolLayoutArg::RESULT_NAME + 5;
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_Bogey);
        break;
    case 2:
        result = RPGolLayoutArg::RESULT_NAME + 6;
        RPSndAudioMgr::GetInstance()->startWaveSound(FANFARE_DoubleBogey);
        break;
    case 3:
        result = RPGolLayoutArg::RESULT_NAME + 7;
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

// NOTE: Not matching yet. The start of the score row and the row itself have
// swapped registers. The order of the declarations and inline helpers (for one
/// score, one hole and all holes) did not fix it. Nor did about 40 more forms: row
// pointers, accessors of the argument, and splits of the other two loops.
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
        RPSportsPlayerData::ECourse course =
            static_cast<RPSportsPlayerData::ECourse>(
                RPSportsStaticMem::instance()->GetUnkAC());
        int best = pPlayer->GetGolStandardBest(course);
        int score = RPGolConfig::GetTotalParScore(i, TRUE);
        if (score < best) {
            pPlayer->SetGolStandardBest(score, course);
            pArg->flags[i] = true;
        } else {
            pArg->flags[i] = false;
        }
    }
}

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

// NOTE: Inlined and stripped. The order of the constants shows that it was here.
f32 RPGolSequenceStroke::GetSkillGain(f32 diff) {
    f32 gain = Pow(2.0f, -diff / 2.0f);
    gain *= 30.0f;
    return gain;
}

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
                pPlayer->SetUnk2A(RPGolConfig::GetHole(j) + 1, 1);
            }
        }
    }
}

void RPGolSequenceStroke::RequestEndSe() {
    RPGolBall* pBall = GetBall();
    RPGolPlayer* pPlayer = GetPlayer();
    const RPGolVec3& rPos = pBall->GetPos();
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    int par = RPGolConfig::GetCurrentPar();
    int score = pPlayer->mScore;

    switch (pBall->mAttr) {
    case RPGolKColManager::EAttribute_Bunker:
        if (IsFarXZ(rPos, rPin, sNearDist)) {
            GetPlayer()->RequestSe(4);
        } else if ((par != 5 || score > 2) &&
                   IsNearXZ(pBall->mLandPos, rPos, 30.0f)) {
            GetPlayer()->RequestSe(4);
        }
        break;

    case RPGolKColManager::EAttribute_Fairway:
    case RPGolKColManager::EAttribute_GreenEdge: {
        if (!IsPar3() &&
            pPlayer->mGroundAttr == RPGolKColManager::EAttribute_Tee &&
            RPGolClubManager::GetInstance()->GetClubType() ==
                RPGolClubManager::EClub_WD) {
            f32 power = pPlayer->GetShotPower();
            if (RPGolSwing::UNK_0_9 < power && power < 1.0f) {
                GetPlayer()->RequestLowSe(2);
            }
        }

        bool isNear = IsNearXZ(pPlayer->mBallPos, rPin, sNearDist);
        bool isShort = IsNearXZ(pPlayer->mBallPos, rPos, sFarDist);
        if (!isNear && !isShort) {
            GetPlayer()->RequestLowSe(0);
        }
        break;
    }

    case RPGolKColManager::EAttribute_Green:
        if (!pPlayer->IsOnGreen()) {
            GetPlayer()->RequestSe(0);
            if (score - par <= -1) {
                GetPlayer()->RequestLowSe(2);
            }
            if (IsNearXZ(rPos, rPin, 30.0f)) {
                GetPlayer()->RequestSe(1);
            }
        }
        break;
    }

    if (pPlayer->IsOnGreen() && !pBall->IsOnGreen()) {
        GetPlayer()->RequestLowSe(4);
    }

    if (pBall->IsInCup()) {
        GetPlayer()->RequestSe(0);
        if (pPlayer->GetPinDistanceXZ() > 100.0f) {
            GetPlayer()->StartSe(1);
        }

        int result = score - par;
        if (result <= -1) {
            GetPlayer()->RequestLowSe(2);
        }
        if (result <= 0 && !pPlayer->IsOnGreen()) {
            GetPlayer()->StartSe(7);
        }
    }

    if (pBall->mState == RPGolBall::EState_Water) {
        GetPlayer()->StartSe(4);
    }

    RPGolSequenceManager::ResetFrame();
}

// NOTE: Not matching yet, only the registers of the locals differ. The order of
/// the declarations and direct member accesses did not fix it. With the pin from an
// inline getter, 82 instead of 108 lines differ. About 30 more forms (sets and
// orders of the locals, inline members that take the ball) were not better.
void RPGolSequenceStroke::CalcMoveSe() {
    RPGolBall* pBall = GetBall();
    RPGolPlayer* pPlayer = GetPlayer();
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();

    if (!pBall->IsPredicted()) {
        return;
    }

    int frame = pBall->mFrame;
    int endFrame = pBall->mEndFrame;
    const RPGolVec3& rNearest = pBall->mNearestPos;
    int nearestFrame = pBall->mNearestFrame;
    const RPGolVec3& rPos = pBall->GetPos();

    if (pPlayer->GetPinDistanceXZ() > 100.0f || !pPlayer->IsPutt()) {
        if (!pBall->mIsSimHitPin) {
            f32 distSq = DistSqXZ(pBall->mEndPos, rPin);
            if (!mIsNearEnd && distSq < 36.0f && endFrame - frame < 60) {
                GetPlayer()->StartSe(6);
                mIsNearEnd = true;
            }

            if (!mIsNearEnd && !mIsNearPass && distSq < 5625.0f &&
                IsNearXZ(rNearest, rPin, 7.5f) && nearestFrame - frame >= 20 &&
                nearestFrame - frame <= 60) {
                RPGolVec2 toNearest;
                RPGolVec2 toPin;
                RPGolMath::SubXZ(&toNearest, rNearest, rPos);
                RPGolMath::SubXZ(&toPin, rPin, rPos);
                f32 angle = ToDeg(Abs(RPGolMath::GetAngle(toNearest, toPin)));
                if (angle < 15.0f) {
                    GetPlayer()->StartSe(6);
                    mIsNearPass = true;
                }
            }
        }
    }

    f32 radius = RPGolCup::fn_802B7448() + 2.0f * RPGolBall::fn_8029792C();

    if (mIsNearEnd && !pBall->IsMoving() && !pBall->IsInCup()) {
        GetPlayer()->StartSe(5);
    }

    if (!mIsNearEnd && mIsNearPass && !pBall->IsEndInCup()) {
        if ((frame >= nearestFrame && IsFarXZ(rPos, rPin, radius)) ||
            !pBall->IsMoving()) {
            GetPlayer()->StartSe(5);
        }
    }

    if ((mIsNearEnd || mIsNearPass) && pBall->IsPredicted() &&
        pBall->IsEndInCup() && rPos.y < rPin.y &&
        IsNearXZ(rPos, rPin, RPGolCup::fn_802B7448())) {
        GetPlayer()->StartSe(3);
    }

    if (!pBall->IsMoving() && !pBall->IsInCup() &&
        pPlayer->GetPinDistanceXZ() < 20.0f) {
        GetPlayer()->StartSe(4);
    }

    if (pBall->mAttr == RPGolKColManager::EAttribute_CupSide) {
        mIsCupSide = true;
    }
    if (mIsCupSide && IsFarXZ(rPos, rPin, radius)) {
        if (++mPassTimer > 20) {
            GetPlayer()->StartSe(4);
        }
    }
}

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
        mExplainState = 0;
        RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
        return;
    }

    switch (mExplainState) {
    case 0:
        return;

    case 1: {
        RPSysMessageWinMgr* pWindow = RP_GET_INSTANCE(RPSysMessageWinMgr);
        pWindow->setWindow(RPSysMessageWinMgr::EWindowType_B,
                           RPSysMessageWinMgr::EPosition_0);
        pWindow->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C30, 0);
        pWindow->open(false, 0);
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_OPEN);
        GetPlayer()->EndStance(false);
        mExplainState = 2;
        mExplainTimer = 0;
        break;
    }

    case 2:
        if (++mExplainTimer >= 10) {
            if (mExplainTimer == 10) {
                RPSndAudioMgr::GetInstance()->startWaveSound("Bgm_Tutorial");
            }
            if (GetPlayer()->mpSwing->mGauge > 0.5f) {
                mExplainState = 3;
            }
        }
        break;

    case 3:
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C31, 0);
        mExplainState = 4;
        mMessageTimer = 0;
        break;

    case 4:
        if (++mMessageTimer > 300) {
            mExplainState = 5;
        }
        break;

    case 5:
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C32, 0);
        mExplainState = 6;
        mMessageTimer = 0;
        break;

    case 6:
        if (++mMessageTimer > 450) {
            mExplainState = 7;
        }
        break;

    case 7:
        RP_GET_INSTANCE(RPSysMessageWinMgr)
            ->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C33, 0);
        mExplainState = 8;
        mMessageTimer = 0;
        break;

    case 8:
        if (++mMessageTimer > 450) {
            mExplainState = 9;
            RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
        }
        break;

    case 9: {
        RPGolLayoutManager::GetInstance()->GetArg()->mExplainAnm = 1;
        RPSysMessageWinMgr* pWindow = RP_GET_INSTANCE(RPSysMessageWinMgr);
        pWindow->setWindow(RPSysMessageWinMgr::EWindowType_B,
                           RPSysMessageWinMgr::EPosition_0);
        pWindow->setMessage(RPGolMain::GetInstance()->GetMessage(), 0x5C34, 0);
        pWindow->open(false, 0);
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_OPEN);
        mExplainState = 10;
        break;
    }

    case 10:
        if (GetPlayer()->mpSwing->CanAddress() &&
            GetPlayer()->GetController()->down(EGG::cCORE_BUTTON_A)) {
            RP_GET_INSTANCE(RPSysMessageWinMgr)->close();
            RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_CLOSE);
            mCloseTimer = 20;
            mExplainState = 11;
        }
        break;

    case 11:
        if (--mCloseTimer < 0 &&
            !RP_GET_INSTANCE(RPSysMessageWinMgr)->isActive()) {
            RPGolLayoutManager::GetInstance()->Show(
                RPGolLayoutManager::ELayout_Explain, false);
            RPGolPlayerManager::GetInstance()->EndExplain();
            mExplainState = 0;
        }
        break;
    }
}
