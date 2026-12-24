#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSlowManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytReplay.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytVsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <egg/core.h>
#include <egg/gfxe.h>

// NOTE: The names in this file are guesses.
// NOTE: Built with -inline deferred (see configure.py) and in natural order.
// The tables in .rodata are in the opposite order of the code, which only this
// setting gives.

//! View that the fades color
static const int VIEW_FADE = 28;

//! Buttons that skip the replay (A and B)
static const u32 BUTTON_SKIP = 0xC00;

//! Replays after a knockout, in order
static const RPBoxReplay::EKind sReplayKinds[] = {RPBoxReplay::EKind_Down,
                                                  RPBoxReplay::EKind_Finish};

//! Text for each result, with one player and with two
static const u8 sResultTexts[2][4] = {
    {RPSportsText3D::EType_Win, RPSportsText3D::EType_Win,
     RPSportsText3D::EType_Lose, RPSportsText3D::EType_Tie},
    {RPSportsText3D::EType_Win, RPSportsText3D::EType_Win,
     RPSportsText3D::EType_Win, RPSportsText3D::EType_Tie}};

/**
 * @brief Kind of the layouts, see RPBoxLayoutArg::playMode (guess)
 */
enum EGauge {
    EGauge_Versus = 1,
    EGauge_Single,
};

/**
 * @brief First pages of the explanation for the two main hands
 */
enum EPage {
    EPage_Right,
    EPage_Left = 12,
};

/**
 * @brief Sounds of the audience at the end of a round
 */
enum ECheer {
    ECheer_Round = 5,
    ECheer_Last,
};

static void SetFadeColor(f32 ratio, BOOL isBlack,
                         RPGrpView::ScreenEffect* pEffect);
static f32 GetFrameRatio(int frame, f32 start, f32 end);

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

static inline RPBoxObjManager* GetObjManager() {
    return RPBoxScene::GetInstance()->GetObjManager();
}
static inline RPSportsWipeText3D* GetWipe() {
    return RPBoxScene::GetInstance()->GetWipeText3D();
}
static inline RPBoxSound* GetSound() {
    return RPBoxScene::GetInstance()->GetSound();
}

/**
 * @brief Gets the length of the mode in frames
 */
inline f32 RPBoxMain::GetTimeMax() const {
    switch (mMode) {
    case EMode_Single:
    case EMode_Versus: {
        return 3600.0f;
    }

    case EMode_Mitt: {
        return 3600.0f;
    }

    case EMode_Ball: {
        return 4200.0f;
    }

    case EMode_Sandbag: {
        return 3600.0f;
    }

    default: {
        return 0.0f;
    }
    }
}

/**
 * @brief Tests whether there is only one player
 */
inline BOOL RPBoxMain::IsSingle() const {
    return mMode == EMode_Single || mMode == EMode_Demo;
}

/**
 * @brief Tests whether the first round starts with the explanation
 */
inline BOOL RPBoxMain::IsExplain() const {
    BOOL isExplain = FALSE;
    if (mRound == 0 &&
        (mState.GetPrevState() == EMatchState_RoundStart ||
         mState.GetState() == EMatchState_RoundStart) &&
        ((mMode == EMode_Single &&
          0.0f == GetObjManager()->GetMiiManager()->GetSkillLevel(0)) ||
         (mMode == EMode_Versus &&
          0.0f == GetObjManager()->GetMiiManager()->GetSkillLevel(0) &&
          0.0f == GetObjManager()->GetMiiManager()->GetSkillLevel(1)))) {
        isExplain = TRUE;
    }
    return isExplain;
}

/**
 * @brief Tests whether the mode is a match
 */
inline BOOL RPBoxMain::IsMatch() const {
    return mMode == EMode_Single || mMode == EMode_Versus || mMode == EMode_Demo;
}

/**
 * @brief Tests whether a player skips the explanation
 */
static inline BOOL IsSkipExplain(int boxer) {
    return RPBoxScene::GetInstance()->IsSkipDemo(
        GetObjManager()->GetBoxer(boxer)->mpCtrl->GetChannel());
}

/**
 * @brief Sets the names of the players
 */
static inline void SetNames(RPBoxLayoutArg* pArg, const wchar_t* pName0,
                            const wchar_t* pName1) {
    pArg->names[0] = pName0;
    pArg->names[1] = pName1;
}

/**
 * @brief Chooses the layout and its command
 */
static inline void SetCommand(RPBoxLayoutArg* pArg, int layout, int command) {
    pArg->layout = layout;
    pArg->command = command;
}

/**
 * @brief Chooses a page of the explanation for the main hand
 */
static inline int GetPage(BOOL isRight, int right, int left) {
    if (isRight) {
        return right;
    }
    return left;
}

/**
 * @brief Gets the number of frames until a replay ends
 */
static inline f32 GetRemain(f32 length, f32 frame, f32 speed) {
    return (length - frame) / speed;
}

/**
 * @brief Sets the icons of the two players
 */
static inline void SetIcons(RPBoxLayoutArg* pArg, RPSysKokeshiIcon* pIcon0,
                            RPSysKokeshiIcon* pIcon1) {
    pArg->icon0 = pIcon0;
    pArg->icon1 = pIcon1;
}

/**
 * @brief Result of a training
 */
struct TrainingScore {
    f32 score; // at 0x0
    u16 unk4;  // at 0x4
    u16 unk6;  // at 0x6
    u16 unk8;  // at 0x8
};

RPBoxMain::RPBoxMain() : mMode(EMode_None) {
    RPBoxLayoutManager::CreateInstance();
}

void RPBoxMain::Configure() {
    RPBoxLayoutManager::GetInstance()->Configure();
    unkE0 = 0;
}

void RPBoxMain::LoadResource() {
    RPBoxLayoutManager::GetInstance()->LoadResource();
}

void RPBoxMain::Reset() {
    RPGrpView::ScreenEffect* pEffect =
        RPGrpRenderer::GetCurrent()->GetView(VIEW_FADE)->GetScreenEffect();
    pEffect->SetColorMultiply(EGG::DrawGX::WHITE);
    GXColor blend = {0, 0, 0, 0};
    pEffect->SetColorBlend(blend);

    ClearScore();
    mState.Reset(0);
    mPhase.Reset(0);
    mFlags = 0;

    RPBoxLayoutManager::GetInstance()->Reset();
    GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);
}

void RPBoxMain::Calc() {
    //! Mode for each level of the training
    static const EMode sTrainingModes[] = {EMode_Sandbag, EMode_Ball,
                                           EMode_Mitt};

    mState.Calc();
    if (static_cast<int>(mState.GetFrame()) == 0) {
        mPhase.Reset(0);
    }
    mPhase.Calc();

    switch (mMode) {
    case EMode_Single:
    case EMode_Versus:
    case EMode_Demo: {
        CalcMatch();
        break;
    }

    case EMode_Mitt:
    case EMode_Ball:
    case EMode_Sandbag: {
        RPBoxPosition* pPosition = GetObjManager()->GetPosition();

        switch (mState.GetState()) {
        case ETrainingState_Ready: {
            CalcTrainingReady();
            pPosition->SetTraining();
            break;
        }

        case ETrainingState_Play: {
            CalcTrainingPlay();
            break;
        }

        case ETrainingState_End: {
            CalcTrainingEnd();
            break;
        }
        }

        mTimeRatio = mTime / GetTimeMax();
        break;
    }

    case EMode_None: {
        if (static_cast<int>(mState.GetFrame()) == 1) {
            switch (RPBoxScene::GetInstance()->GetMode()) {
            case RPSportsBaseScene::EMode_Training:
            case RPSportsBaseScene::EMode_Physical: {
                mMode = sTrainingModes[RPBoxScene::GetInstance()->GetLevel()];
                break;
            }

            case RPSportsBaseScene::EMode_Normal: {
                if (RPSportsPlayerMgr::GetInstance()->GetPlayerNum() == 1) {
                    mMode = EMode_Single;
                } else {
                    mMode = EMode_Versus;
                }
                break;
            }
            }

            RPBoxScene::GetInstance()->OnReset();
        }
        break;
    }
    }
}

void RPBoxMain::VF_0x1C() {}

void RPBoxMain::CalcLayout() {
    RPBoxLayoutManager::GetInstance()->SetFrameStep(
        RP_DEBUG_STUB_7::GetFrameStep());
    RPBoxLayoutManager::GetInstance()->Calc();
}

void RPBoxMain::Exit() {
    RPBoxLayoutManager::GetInstance()->Exit();
    RPBoxLayoutManager::DestroyInstance();
}

void RPBoxMain::UserDraw() {
    if (RPGrpRenderer::GetDrawPass() != RPGrpRenderer::RENDERPASS_DRAW2D) {
        return;
    }

    switch (RPGrpRenderer::GetCurrentViewID()) {
    case RPBoxScene::EView_2DLeft:
    case RPBoxScene::EView_2DRight: {
        break;
    }

    case RPBoxScene::EView_2D: {
        switch (mMode) {
        case EMode_Single:
        case EMode_Demo: {
            break;
        }

        case EMode_Versus: {
            if (RPGrpRenderer::GetCurrent()
                    ->GetView(RPBoxScene::EView_Right)
                    ->IsSysCalc()) {
                // Line between the halves of the screen
                EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                           EGG::DrawGX::ZMODE_ALWAYS);
                nw4r::math::VEC3 points[2];
points[0].z = points[1].z = 0.0f;
points[0].x = points[1].x = 0.0f;
points[0].y = EGG::Screen::GetSizeYMax() / 2;
points[1].y = -EGG::Screen::GetSizeYMax() / 2;
                EGG::DrawGX::DrawLine(points, 2, EGG::DrawGX::BLACK, 8);
            }
            break;
        }

        case EMode_Mitt:
        case EMode_Ball:
        case EMode_Sandbag: {
            break;
        }
        }

        RPGrpRenderer::BeginDraw2D();
        RPBoxLayoutManager::GetInstance()->UserDraw();
        break;
    }

    default: {
        break;
    }
    }
}

// NOTE: The const locals and the order of the first two pick the registers.
void RPBoxMain::CalcMatch() {
    static const int sRoundBells[] = {0, 1, 2};
    const int frame = mState.GetFrame();
    RPBoxPosition* const pPosition = GetObjManager()->GetPosition();

    switch (mState.GetState()) {
    case EMatchState_Intro: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->Stub_802CAD10();
            RPBoxScene::GetInstance()->GetSlowManager()->Reset();
            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);

            const u8 mii0 = GetObjManager()->GetBoxer(0)->mpGlove->mMiiNo;
            const u8 mii1 = GetObjManager()->GetBoxer(1)->mpGlove->mMiiNo;

            {
                RPBoxLayoutArg arg;
                SetCommand(&arg, RPBoxLayoutArg::ELayout_Gauge, 2);
                SetIcons(&arg, GetObjManager()->GetMiiManager()->GetIcon(mii0),
                         GetObjManager()->GetMiiManager()->GetIcon(mii1));
                SetNames(&arg, GetObjManager()->GetMiiManager()->GetName(mii0),
                         GetObjManager()->GetMiiManager()->GetName(mii1));
                arg.playMode = mMode == EMode_Versus ? EGauge_Versus : EGauge_Single;
                RPBoxLayoutManager::GetInstance()->Send(arg);
            }

            if (mMode == EMode_Demo) {
                mState.ChangeState(EMatchState_Ready);
            } else {
                if (mRound == 0) {
                    RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                        RPBoxCameraChanger::EState_Intro);
                }
                GetWipe()->StartSlide(2, RPBoxScene::EView_Left,
                                      RPBoxScene::EView_Right);
                GetWipe()->StartText(2, RPSportsText3D::EType_Vs, false, 0.0f,
                                     0.0f);
                if (GetObjManager()->GetMiiManager()->GetCpu(mii1) != -1) {
                    RPBoxScene::GetInstance()->GetLytVsPlayer()->SetCpu(
                        GetObjManager()->GetMiiManager()->GetCpu(mii1));
                }
                RPBoxScene::GetInstance()->GetLytVsPlayer()->Open();
            }
        } else if (RPBoxScene::GetInstance()->GetLytVsPlayer()->IsEnd()) {
            GetWipe()->EndSlide();
            GetWipe()->StopText(RPSportsText3D::EType_Vs);
            mState.ChangeState(EMatchState_RoundStart);
        }

        if (frame == 20) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Versus);
        }
        pPosition->SetIntro();
        break;
    }

    case EMatchState_RoundStart: {
        if (frame == 0) {
            mTime = GetTimeMax();
            RPBoxScene::GetInstance()->GetSlowManager()->Reset();
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_RoundStart);
            GetSound()->SetMode(RPBoxSound::EMode_NoPunch);
            // The original reads the scene once more here and does nothing with
            // it, probably for a member function that is empty in this build
            GetSound();
        }
        if (frame == 0) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Round);
        }
        if (frame == 80) {
            GetWipe()->StartNumber(2, RPSportsText3DNumber::EType_Round, mRound,
                                   0.0f, 0.0f);
        }
        if (frame == 130) {
            GetSound()->PlayVoice(sRoundBells[mRound], 15);
        }
        pPosition->CalcIntro();

        if (frame == 320) {
            mState.ChangeState(EMatchState_Ready);
            if (!IsExplain()) {
                GetSound()->PlayGong(0);
            }
            GetWipe()->StartFade(7, 0);
        }
        RPBoxScene::GetInstance()->GetReplay()->SetFlag(
            RPBoxReplay::EFlag_Record);
        break;
    }

    case EMatchState_Ready: {
        if (frame == 0) {
            mDownCount = -1;
            mDownFrame = -1.0f;
            RPBoxScene::GetInstance()->GetSlowManager()->Reset();
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Ready);
            GetSound()->SetMode(RPBoxSound::EMode_Normal);
        }

        if (!IsExplain()) {
            if (frame == 30) {
                GetWipe()->StartText(2, RPSportsText3D::EType_Fight, false,
                                     0.0f, 0.0f);
            }
            if (frame == 52) {
                GetSound()->PlayVoice(3, 15);
            }
        }

        if (frame >= 80) {
            if (IsExplain()) {
                mState.ChangeState(EMatchState_Explain);
            } else {
                mState.ChangeState(EMatchState_Fight);
            }
        }

        pPosition->CalcFight();
        RPBoxLayoutManager::GetInstance()->SetGaugeTime(mTime);
        RPBoxScene::GetInstance()->GetReplay()->SetFlag(
            RPBoxReplay::EFlag_Record);
        break;
    }

    case EMatchState_Explain: {
        RPBoxScene::GetInstance()->GetDirector()->SetExplain();
        CalcExplain();
        pPosition->CalcFight();
        RPBoxScene::GetInstance()->GetReplay()->SetFlag(
            RPBoxReplay::EFlag_Record);
        break;
    }

    case EMatchState_Fight: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Normal);
        }
        CalcFight();
        pPosition->CalcFight();
        RPBoxScene::GetInstance()->GetReplay()->SetFlag(
            RPBoxReplay::EFlag_Record);

        BOOL isPlay = TRUE;
        if (mTime <= 0.0f) {
            mTime = 0.0f;
            if (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_Idle) {
                isPlay = FALSE;
                mState.ChangeState(EMatchState_RoundEnd);
            }
        }
        if (isPlay) {
            RPBoxScene::GetInstance()->GetDirector()->SetFight();
        }
        break;
    }

    case EMatchState_RoundEnd: {
        if (frame == 0) {
            for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
                mDamages[i][mRound] =
                    GetObjManager()->GetBoxer(i)->mpCondition->mRoundDamage;
            }
        }
        if (frame == 10) {
            GetSound()->PlayGong(0);
        }
        if (frame == 10) {
            GetSound()->PlayCheer(mRound == 2 ? ECheer_Last : ECheer_Round);
        }
        if (frame == 60) {
            ShowGauge(FALSE);
        }
        if (frame >= 120) {
            mRound++;
            if (mRound >= 3) {
                mRound = 2;
                mState.ChangeState(EMatchState_Judge);
            } else {
                mState.ChangeState(EMatchState_NextRound);
            }
            GetWipe()->StartFade(7, 0);
        }
        pPosition->Stub_802E8098();
        break;
    }

    case EMatchState_Down: {
        CalcDown();
        RPBoxLayoutManager::GetInstance()->SetGaugeTime(mTime);
        break;
    }

    case EMatchState_NextRound: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->Stub_802CAD10();
        }
        mState.ChangeState(EMatchState_RoundStart);
        pPosition->SetRoundStart();
        break;
    }

    case EMatchState_Judge: {
        CalcJudge();
        pPosition->SetRoundEnd();
        break;
    }

    case EMatchState_Result: {
        CalcResult();
        break;
    }
    }

    mTimeRatio = mTime / GetTimeMax();
}

/**
 * @brief Tests whether any player skips the explanation
 */
inline BOOL RPBoxMain::IsSkipAny() const {
    return IsSkipExplain(0) || (mMode == EMode_Versus && IsSkipExplain(1));
}

void RPBoxMain::CalcExplain() {
    switch (mPhase.GetState()) {
    case 0: {
        int frame = mPhase.GetFrame();
        BOOL isEnd = FALSE;

        if (frame == 0 ||
            !RPBoxLayoutManager::GetInstance()->IsExplainActive()) {
            BOOL isRight = GetObjManager()->GetBoxer(0)->IsRightHand();
            int commands[6] = {isRight ? 5 : 17, isRight ? EPage_Right : EPage_Left, isRight ? 1 : 13, isRight ? 2 : 14, isRight ? 3 : 15, isRight ? 4 : 16};

            if (mPhase.GetStep() >= 6) {
                mPhase.ChangeState(1);
            } else {
                RPBoxLayoutArg arg;
                SetCommand(&arg, RPBoxLayoutArg::ELayout_Explain, commands[mPhase.GetStep()]);
                arg.frame = 600;
                arg.playMode = mMode == EMode_Versus ? EGauge_Versus : EGauge_Single;
                RPBoxLayoutManager::GetInstance()->Send(arg);
                mPhase.SetStep(mPhase.GetStep() + 1);
            }
        } else if (IsSkipAny()) {
            BOOL isRight = GetObjManager()->GetBoxer(0)->IsRightHand();
            int commands[6] = {isRight ? 11 : 23, isRight ? 6 : 18, isRight ? 7 : 19, isRight ? 8 : 20, isRight ? 9 : 21, isRight ? 10 : 22};

            RPBoxLayoutArg arg;
            SetCommand(&arg, RPBoxLayoutArg::ELayout_Explain, commands[mPhase.GetStep() - 1]);
            arg.playMode = mMode == EMode_Versus ? EGauge_Versus : EGauge_Single;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(1);
            GetSound()->StopWaveBgm(60);
            isEnd = TRUE;
        }

        if (!isEnd) {
            if (frame == 75) {
                GetSound()->PlayBgm(RPBoxSound::EBgm_Tutorial);
            }
            if (frame == 3580) {
                GetSound()->StopWaveBgm(60);
            }
        }
        break;
    }

    case 1: {
        if (static_cast<int>(mPhase.GetFrame()) > 80) {
            mPhase.ChangeState(2);
            GetSound()->PlayGong(0);
        }
        break;
    }

    case 2: {
        int frame = mPhase.GetFrame();
        if (frame == 30) {
            GetWipe()->StartText(2, RPSportsText3D::EType_Fight, false, 0.0f,
                                 0.0f);
        }
        if (frame == 52) {
            GetSound()->PlayVoice(3, 15);
        }
        if (static_cast<u32>(mPhase.GetFrame()) >= 120) {
            mState.ChangeState(EMatchState_Fight);
        }
        break;
    }
    }
}

BOOL RPBoxMain::IsIntro() const {
    return (mMode == EMode_Single || mMode == EMode_Versus) &&
           mState.GetState() == EMatchState_Explain && mPhase.GetState() == 0;
}

BOOL RPBoxMain::IsReplay() const {
    return IsMatch() && mState.GetState() == EMatchState_Down &&
           (mPhase.GetState() == EDownPhase_Replay ||
            mPhase.GetState() == EDownPhase_End);
}

void RPBoxMain::CalcFight() {
    mTime -= RP_DEBUG_STUB_7::GetFrameStep();
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    case 0: {
        RPBoxDirector* pDirector = RPBoxScene::GetInstance()->GetDirector();

        if (pDirector->GetEvent() == RPBoxDirector::EEvent_DodgeCamera) {
            if (static_cast<u32>(pDirector->mStateMgr.GetFrame()) == 0) {
                mHintBoxer = pDirector->IsDodge(0) == false;
                ShowHint(1, 1 - mHintBoxer, TRUE);
            } else if (pDirector->mEventRatio >= 0.5f) {
                if (mPhase.GetStep() == 0) {
                    mPhase.SetStep(1);
                }
            }
        } else if (pDirector->GetEvent() == RPBoxDirector::EEvent_DodgeWait) {
            ShowHint(1, 1 - mHintBoxer, FALSE);
            mPhase.ChangeState(1);
        } else if (pDirector->GetEvent() == RPBoxDirector::EEvent_Exhausted) {
            for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
                if (RPBoxScene::GetInstance()->GetDirector()->IsTired(i)) {
                    ShowHint(1, i, TRUE);
                }
            }
            mPhase.ChangeState(2);
        } else if (pDirector->GetActions().down) {
            mState.ChangeState(EMatchState_Down);
        }
        break;
    }

    case 1: {
        if (frame == 0) {
            ShowHint(0, mHintBoxer, TRUE);
            ShowHint(1, 1 - mHintBoxer, TRUE);
        } else if (RPBoxScene::GetInstance()->GetDirector()->GetEvent() !=
                   RPBoxDirector::EEvent_DodgeWait) {
            ShowHint(0, mHintBoxer, FALSE);
            ShowHint(1, 1 - mHintBoxer, FALSE);
            mPhase.ChangeState(0);
        }
        break;
    }

    case 2: {
        if (RPBoxScene::GetInstance()->GetDirector()->GetEvent() !=
            RPBoxDirector::EEvent_Exhausted) {
            for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
                if (RPBoxScene::GetInstance()->GetDirector()->IsTired(i)) {
                    ShowHint(1, i, FALSE);
                }
            }
            mPhase.ChangeState(0);
        }
        break;
    }
    }

    if (static_cast<u32>(mState.GetFrame()) == 0) {
        ShowGauge(TRUE);
    }
    RPBoxLayoutManager::GetInstance()->SetGaugeTime(mTime);
}

void RPBoxMain::CalcDown() {
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    case EDownPhase_Wait: {
        if (frame == 0) {
            mDownCount = 0;
            mDownFrame = 0.0f;
            mReplayIndex = 0;
            ShowGauge(FALSE);
        }
        if (frame == 10) {
            GetSound()->PlayCheer(7);
        }
        if (frame >= 10) {
            const RPBoxDirector::Actions& rActions =
                RPBoxScene::GetInstance()->GetDirector()->GetActions();
            if (rActions.down & rActions.onFloor) {
                mPhase.ChangeState(EDownPhase_Text);
            }
        }
        RPBoxScene::GetInstance()->GetReplay()->SetFlag(
            RPBoxReplay::EFlag_Record);
        break;
    }

    case EDownPhase_Text: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 20, 0, 0);
        }
        if (frame == 8) {
            GetSound()->PlayVoice(5, RPBoxScene::GetInstance()
                                         ->GetDirector()
                                         ->GetActions()
                                         .down);
        }
        if (frame == 8) {
            GetWipe()->StartText(2, RPSportsText3D::EType_Down, false, 0.0f,
                                 0.0f);
        } else if (frame > 8 &&
                   GetWipe()->IsTextEnd(RPSportsText3D::EType_Down)) {
            mPhase.ChangeState(EDownPhase_Count);
        }
        if (frame < 38) {
            RPBoxScene::GetInstance()->GetReplay()->SetFlag(
                RPBoxReplay::EFlag_Record);
        }
        break;
    }

    case EDownPhase_Count: {
        f32 ratio = frame / 50.0f;
        mDownFrame = mDownCount + ratio;

        if (frame == 0) {
            GetWipe()->StartNumber(2, RPSportsText3DNumber::EType_Count10,
                                   mDownCount, 0.0f, 0.0f);
        }
        if (frame == 2) {
            GetSound()->PlayCount(mDownCount, RPBoxScene::GetInstance()
                                                  ->GetDirector()
                                                  ->GetActions()
                                                  .down);
        }

        if (ratio >= 1.0f &&
            GetWipe()->IsNumberEnd(RPSportsText3DNumber::EType_Count10)) {
            if (RPBoxScene::GetInstance()
                    ->GetDirector()
                    ->GetActions()
                    .down) {
mDownFrame = mDownCount + 1.0f;
                mPhase.ChangeState(EDownPhase_NextCount);
            } else {
                RPBoxScene::GetInstance()->GetReplay()->SetFlag(
                    RPBoxReplay::EFlag_Record);
                if (RPBoxScene::GetInstance()->GetDirector()->IsFreeBoth()) {
                    mPhase.ChangeState(EDownPhase_GetUp);
                }
            }
        }
        break;
    }

    case EDownPhase_NextCount: {
        if (frame == 0) {
            if (++mDownCount >= 10) {
                mPhase.ChangeState(EDownPhase_Ko);
            }
        } else if (frame >= 0) {
            mPhase.ChangeState(EDownPhase_Count);
        }
        break;
    }

    case EDownPhase_GetUp: {
        if (frame == 2) {
        } else if (frame > 22) {
            if (RPBoxScene::GetInstance()->GetDirector()->IsFreeBoth()) {
                RPBoxLayoutManager::GetInstance()->SetGaugeTime(mTime);
                mState.ChangeState(EMatchState_Ready);
            }
        }
        RPBoxScene::GetInstance()->GetReplay()->SetFlag(
            RPBoxReplay::EFlag_Record);
        break;
    }

    case EDownPhase_Ko: {
        if (frame == 0) {
            u8 down = RPBoxScene::GetInstance()
                          ->GetDirector()
                          ->GetActions()
                          .down;
            if ((down & 1) && (down & 2)) {
                mResult = EResult_Draw;
            } else if (down & 2) {
                mResult = EResult_Win0;
            } else {
                mResult = EResult_Win1;
            }
        }
        if (frame == 2) {
            GetSound()->PlayGong(1);
        }
        if (frame == 8) {
            GetSound()->PlayCheer(4);
        }
        if (frame == 40) {
            GetSound()->PlayVoice(4, 3);
        }
        if (frame == 20) {
            GetWipe()->StartText(2, RPSportsText3D::EType_Ko, false, 0.0f,
                                 0.0f);
        } else if (frame > 20 &&
                   GetWipe()->IsTextEnd(RPSportsText3D::EType_Ko)) {
            mPhase.ChangeState(EDownPhase_Replay);
        }
        break;
    }

    case EDownPhase_Replay: {
        if (frame == 0) {
            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);
            mReplayIndex = 0;
        }

        switch (mPhase.GetStep()) {
        case 0: {
            BOOL isReady = FALSE;
            if (mReplayIndex == 0) {
                if (frame == 0) {
                    GetWipe()->StartScene(2, RPSportsWipeScene::EType_Replay);
                } else if (GetWipe()->IsSceneCovered()) {
                    isReady = TRUE;
                }
            } else {
                isReady = TRUE;
            }

            if (isReady) {
                RPBoxScene::GetInstance()->GetReplay()->Play(
                    sReplayKinds[mReplayIndex]);
                RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                    RPBoxCameraChanger::EState_Replay);
                if (mReplayIndex == 0) {
                    mPhase.SetStep(2);
                } else {
                    mPhase.SetStep(1);
                }
            }
            break;
        }

        case 1: {
            RPBoxReplay* pReplay = RPBoxScene::GetInstance()->GetReplay();
            f32 remain = GetRemain(pReplay->mLength, pReplay->mPlayFrame,
                                   pReplay->mSpeed);

            if (sReplayKinds[mReplayIndex] == RPBoxReplay::EKind_Finish) {
                if (remain <= 135.0f) {
                    mPhase.ChangeState(EDownPhase_End);
                }
            } else if (remain <= 8.0f) {
                mReplayIndex++;
                GetWipe()->StartFade(7, 0);
                mPhase.SetStep(0);
            }

            if (IsSkipReplay()) {
                mPhase.ChangeState(EDownPhase_End);
            }
            mReplayFrame++;
            break;
        }

        case 2: {
            if (mReplayIndex == 0 && GetWipe()->IsSceneEnd()) {
                RPBoxScene::GetInstance()->GetLytReplay()->Show();
                GetSound()->PlayBgm(RPBoxSound::EBgm_Replay);
                mReplayFrame = 0;
                mPhase.SetStep(1);
            }
            break;
        }
        }
        break;
    }

    case EDownPhase_End: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetLytReplay()->Hide();
            GetSound()->StopStreamBgm(140);
            GetSound()->StopCheer();
        }

        SetFadeColor(1.0f - GetFrameRatio(frame, 0.0f, 80.0f),
                     (mResult == EResult_Win1 && mMode != EMode_Versus) ||
                         mResult == EResult_Draw,
                     RPGrpRenderer::GetCurrent()
                         ->GetView(VIEW_FADE)
                         ->GetScreenEffect());

        if (frame >= 140) {
            RPBoxScene::GetInstance()->GetReplay()->mStateMgr.ChangeState(
                RPBoxReplay::EState_Record);
            mState.ChangeState(EMatchState_Result);
        } else {
            RPBoxScene::GetInstance()->GetReplay()->SetFlag(
                RPBoxReplay::EFlag_Loop);
        }
        break;
    }
    }
}

/**
 * @brief Sets the result of a round
 */
static inline void SetResult(RPBoxLayoutArg* pArg, int round, int result) {
    pArg->round = round;
    pArg->results[round] = result;
}

void RPBoxMain::CalcJudge() {
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    case 0: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Judge);
            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);
            Judge();
        } else if (RPBoxScene::GetInstance()->GetCameraChanger()->IsNormal()) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Judge;
            arg.command = 0;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(1);
        }

        if (frame == 8) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Judge);
        }
        break;
    }

    case 1: {
        if (frame != 0 &&
            RPBoxLayoutManager::GetInstance()->GetJudgeState() != 1 &&
            RPBoxLayoutManager::GetInstance()->GetJudgeState() == 2) {
            RPBoxLayoutArg arg;
            for (int i = 0; i < 3; i++) {
                SetResult(&arg, i, mScores[i]);
            }
            arg.layout = RPBoxLayoutArg::ELayout_Judge;
            arg.command = 1;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(2);
        }
        break;
    }

    case 2: {
        switch (RPBoxLayoutManager::GetInstance()->GetJudgeState()) {
        case 4: {
            if (mPhase.GetStep() == 0) {
                mPhase.SetStep(1);
                GetSound()->PlaySe(2);
            }
            break;
        }

        case 5: {
            if (mPhase.GetStep() == 1) {
                mPhase.SetStep(2);
                GetSound()->PlaySe(2);
                if (mLastRound == 1) {
                    GetSound()->PlayCheer(3);
                }
            }
            break;
        }

        case 6: {
            if (mPhase.GetStep() == 2) {
                mPhase.SetStep(3);
                GetSound()->PlaySe(2);
                if (mLastRound == 2) {
                    GetSound()->PlayCheer(3);
                }
            }
            break;
        }

        case 8: {
            if (mPhase.GetStep() == 3) {
                mPhase.ChangeState(3);
            }
            break;
        }

        case 9: {
            if (mPhase.GetStep() != 5) {
                mPhase.SetStep(5);
            }
            break;
        }

        case 0: {
            if (mPhase.GetStep() == 5) {
                mPhase.ChangeState(4);
            }
            break;
        }
        }
        break;
    }

    case 3: {
        if (frame == 4) {
            GetSound()->PlaySe(2);
        }
        if (frame >= 120) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Judge;
            arg.command = 2;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(4);
        }
        break;
    }

    case 4: {
        if (mResult == EResult_Draw) {
            mState.ChangeState(EMatchState_Result);
        } else {
            SetFadeColor(1.0f - GetFrameRatio(frame, 0.0f, 80.0f),
                         (mResult == EResult_Win1 && mMode != EMode_Versus) ||
                             mResult == EResult_Draw,
                         RPGrpRenderer::GetCurrent()
                             ->GetView(VIEW_FADE)
                             ->GetScreenEffect());
            if (frame >= 140) {
                mState.ChangeState(EMatchState_Result);
            }
        }
        break;
    }
    }
}

void RPBoxMain::CalcResult() {
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    case 0: {
        if (frame == 0) {
            RPBoxPosition* pPosition = GetObjManager()->GetPosition();
            if (mResult == EResult_Draw) {
                pPosition->SetResult(-1);
            } else {
                pPosition->SetResult(mResult != EResult_Win0);
            }

            if (mState.GetPrevState() != EMatchState_Judge ||
                mResult != EResult_Draw) {
                RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                    RPBoxCameraChanger::EState_Result);
            }

            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);
            ShowGauge(FALSE);
        }
        mPhase.ChangeState(1);
        break;
    }

    case 1: {
        if (RPGrpRenderer::GetCurrent()
                ->GetView(VIEW_FADE)
                ->GetScreenEffect()
                ->IsColor()) {
            SetFadeColor(GetFrameRatio(frame, 0.0f, 80.0f),
                         (mResult == EResult_Win1 && mMode != EMode_Versus) ||
                             mResult == EResult_Draw,
                         RPGrpRenderer::GetCurrent()
                             ->GetView(VIEW_FADE)
                             ->GetScreenEffect());
        }

        u8 type = !IsSingle();
        if (frame == 60) {
            GetWipe()->StartText(2, sResultTexts[type][mResult], true, 0.0f,
                                 0.0f);
        }
        if (frame >= 60 && GetWipe()->IsTextEnd(sResultTexts[type][mResult])) {
            mPhase.ChangeState(2);
        }
        if (frame == 290) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Result);
        }
        break;
    }

    case 2: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Winner);
        } else if (RPBoxScene::GetInstance()->GetCameraChanger()->IsNormal()) {
            mPhase.ChangeState(3);
        }
        break;
    }

    case 3: {
        if (frame >= 90) {
            GetWipe()->StartFade(7, 0);
            mPhase.ChangeState(4);
        }
        break;
    }

    case 4: {
        if (frame == 0) {
            CalcSkillLevel();
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_ResultScreen);
        }
        if (frame == 0) {
            RPBoxScene::GetInstance()->StartNormalResult();
        }
        break;
    }
    }
}

void RPBoxMain::CalcTrainingReady() {
    static const u32 sBgms[] = {142, 144, 143};
    static const int sCommands[] = {0, 2, 4};
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    case 0: {
        if (frame == 0) {
            mTime = GetTimeMax();

            RPBoxTraining* pTraining = GetObjManager()->GetTraining(mMode);
            TrainingScore score = {0.0f, 0, 0, 0};
            pTraining->mScore = score.score;
            pTraining->mPoints = score.unk4;
            pTraining->mPenalty = score.unk6;
            pTraining->mCount = score.unk8;

            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);

            if (RPBoxScene::GetInstance()->GetMode() ==
                RPSportsBaseScene::EMode_Physical) {
                RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                    RPBoxCameraChanger::EState_Training);
                mPhase.ChangeState(2);
            } else {
                RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                    RPBoxCameraChanger::EState_TrainingIntro);
            }
        }

        if (frame == 60) {
            RPBoxScene::GetInstance()->GetLytPlayerIntro()->Open();
            mPhase.SetStep(1);
        }

        if (mPhase.GetStep() == 1 &&
            RPBoxScene::GetInstance()->GetLytPlayerIntro()->IsClosing()) {
            mPhase.ChangeState(1);
        }
        break;
    }

    case 1: {
        if (RPBoxScene::GetInstance()->GetLytPlayerIntro()->IsClosed() &&
            frame >= 30) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Training);
            mPhase.ChangeState(2);
        }
        break;
    }

    case 2: {
        if (frame == 30) {
            RPBoxScene::GetInstance()->GetLytGameStart()->Start(
                sBgms[mMode - EMode_Mitt]);
        } else if (frame > 30 &&
                   !RPBoxScene::GetInstance()->GetLytGameStart()->IsPlaying()) {
            mPhase.ChangeState(3);
        }
        break;
    }

    case 3: {
        if (frame == 10) {
            RPBoxLayoutArg arg;
            SetIcons(&arg,
                     GetObjManager()->GetMiiManager()->GetIcon(
                         RPBoxMiiManager::ENTRY_TRAINER),
                     NULL);
            SetCommand(&arg, RPBoxLayoutArg::ELayout_FTest,
                       sCommands[mMode - EMode_Mitt]);
            RPBoxLayoutManager::GetInstance()->Send(arg);
        }
        if (frame == 30) {
            mState.ChangeState(ETrainingState_Play);
        }
        if (frame > 10) {
            CalcFTest(0, 0);
        }
        break;
    }
    }
}

void RPBoxMain::CalcTrainingPlay() {
    if (static_cast<int>(mState.GetFrame()) == 0) {
        GetSound()->SetMode(RPBoxSound::EMode_Normal);
    }

    RPBoxPosition* pPosition = GetObjManager()->GetPosition();
    mTime -= RP_DEBUG_STUB_7::GetFrameStep();
    if (mTime <= 0.0f) {
        mTime = 0.0f;
    }

    RPBoxScene::GetInstance()->GetDirector()->SetTraining();

    int score = 0;
    int miss = -1;
    RPBoxTraining* pTraining = GetObjManager()->GetTraining(mMode);
    mTrainingScore = static_cast<int>(pTraining->mScore);

    switch (mMode) {
    case EMode_Mitt: {
        pPosition->Stub_802E7B90();
        score = pTraining->mPoints;
        miss = pTraining->mPenalty;
        break;
    }

    case EMode_Ball: {
        pPosition->Stub_802E7B8C();
        score = pTraining->mPoints;
        miss = pTraining->mPenalty;
        break;
    }

    case EMode_Sandbag: {
        pPosition->Stub_802E7B88();
        score = pTraining->mPoints;
        break;
    }
    }

    if (0.0f == mTime) {
        GetObjManager()->GetTraining(mMode)->Finish();
        mState.ChangeState(ETrainingState_End);
    }

    CalcFTest(score, miss);
}

void RPBoxMain::CalcTrainingEnd() {
    static const int sCommands[] = {1, 3, 5};
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    case 0: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetLytGameStart()->End();
            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);
            GetSound()->StopStreamBgm(5);
        } else if (!RPBoxScene::GetInstance()->GetLytGameStart()->IsPlaying()) {
            mPhase.ChangeState(1);
        }
        break;
    }

    case 1: {
        if (frame == 40) {
            RPBoxLayoutArg arg;
            SetCommand(&arg, RPBoxLayoutArg::ELayout_FTest,
                       sCommands[mMode - EMode_Mitt]);
            RPBoxLayoutManager::GetInstance()->Send(arg);
        } else if (frame == 10) {
            mPhase.ChangeState(2);
        }
        break;
    }

    case 2: {
        if (frame == 0) {
            RPBoxTraining* pTraining = GetObjManager()->GetTraining(mMode);
            f32 ratio = 0.0f;

            switch (mMode) {
            case EMode_Mitt: {
                ratio = RPBoxGetRatio(pTraining->mScore, 0.0f, 60.0f);
                break;
            }

            case EMode_Ball: {
                ratio = RPBoxGetRatio(pTraining->mScore, 30.0f, 80.0f);
                break;
            }

            case EMode_Sandbag: {
                if (pTraining->mScore < 15.0f) {
                    ratio = 0.3f * RPBoxGetRatio(pTraining->mScore, 0.0f, 15.0f);
                } else {
                    ratio =
                        0.7f * RPBoxGetRatio(pTraining->mScore, 15.0f, 35.0f) +
                        0.3f;
                }
                break;
            }
            }

            ratio *= 1000.0f;

            switch (RPBoxScene::GetInstance()->GetMode()) {
            case RPSportsBaseScene::EMode_Training: {
                RPSportsScore score;
                score.SetValue(1, pTraining->mPoints);
                score.SetValue(2, -pTraining->mPenalty);
                score.SetValue(0, pTraining->mScore);
                RPSportsPlayerMgr::GetInstance()->SetScore(
                    score, GetObjManager()->GetBoxer(0)->mpGlove->mMiiNo);
                RPBoxScene::GetInstance()->StartTrainingResult();
                break;
            }

            case RPSportsBaseScene::EMode_Physical: {
                RPSportsStaticMem* pMem = RPSportsStaticMem::instance();
                pMem->SetCurrentPhysicalScore(static_cast<u16>(ratio));
                pMem->ChangePhysicalScene();
                break;
            }
            }
        }
        break;
    }
    }
}

void RPBoxMain::ClearScore() {
    mTime = 0.0f;
    mTimeRatio = 0.0f;
    mTrainingScore = 0;
    mRound = 0;
    mDownCount = -1;
    mDownFrame = -1.0f;
    mResult = EResult_None;
    mLastRound = -1;

    for (int i = 0; i < SCORE_MAX; i++) {
        for (int j = 0; j < 2; j++) {
            mDamages[j][i] = 0.0f;
        }
        mScores[i] = 0;
    }

    unkDC = 0;
    unkDA = 0;
}

/**
 * @brief Gets how far a number of frames is between two others
 */
static f32 GetFrameRatio(int frame, f32 start, f32 end) {
    if (frame <= start) {
        return 0.0f;
    }
    if (frame >= end) {
        return 1.0f;
    }
    return (frame - start) / (end - start);
}

void RPBoxMain::Judge() {
    int wins[2] = {0, 0};

    mLastRound = 2;
    f32 limit = 0.1f;

    for (int i = 0; i < 3; i++) {
        f32 diff = mDamages[0][i] - mDamages[1][i];
        if (diff < -limit) {
            mScores[i] = EResult_Win0;
            wins[0]++;
        } else if (diff > limit) {
            mScores[i] = EResult_Win1;
            wins[1]++;
        } else {
            mScores[i] = EResult_Draw;
        }

        if (wins[0] == 2 || wins[1] == 2) {
            mLastRound = i;
        }
    }

    if (wins[0] == wins[1]) {
        mResult = EResult_Draw;
    } else if (wins[0] > wins[1]) {
        mResult = EResult_Win0;
    } else {
        mResult = EResult_Win1;
    }
}

/**
 * @brief Multiplies two numbers, a call keeps the product out of an fmadds
 */
static inline f32 Mul(f32 a, f32 b) {
    return a * b;
}

void RPBoxMain::CalcSkillLevel() {
    if (mMode != EMode_Single) {
        return;
    }

    f32 level = GetObjManager()->GetMiiManager()->GetSkillLevel(0);
    f32 roundMax = static_cast<u16>(RPBoxCondition::GetRoundMax());

    f32 damage0 =
        GetObjManager()->GetBoxer(0)->mpCondition->mMatchDamage;
    f32 damage1 =
        GetObjManager()->GetBoxer(1)->mpCondition->mMatchDamage;
    damage0 -= 1.0f;
    damage1 -= 1.0f;
    if (damage0 < 0.0f) {
        damage0 = 0.0f;
    }
    if (damage1 < 0.0f) {
        damage1 = 0.0f;
    }

    f32 round = mRound;
    f32 win = 1.0f - 0.5f * damage0;
    f32 lose = 1.0f - 0.5f * damage1;
    f32 gain = 0.0f;

    if (win < 0.0f) {
        win = 0.0f;
    } else if (win > 1.0f) {
        win = 1.0f;
    }
    if (lose < 0.0f) {
        lose = 0.0f;
    } else if (lose > 1.0f) {
        lose = 1.0f;
    }
    lose *= -1.0f;

    switch (mResult) {
    case EResult_Win0: {
        gain = 75.0f * win;
        break;
    }

    case EResult_Win1: {
        gain = 75.0f * lose;
        break;
    }

    case EResult_Draw: {
        gain = 50.0f * (win + lose) / 2.0f;
        break;
    }
    }

    gain = gain + Mul(50.0f, GetObjManager()->GetMiiManager()->unk80);
    if (gain < 0.0f) {
        gain = 0.0f;
    }
    level = 0.96f * level + gain;

    RPSportsPlayer* pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(0);
    pPlayer->AddStandardPlayCount(1);

    if (GetObjManager()->GetMiiManager()->IsChampion(
            GetObjManager()->GetBoxer(1)->mpGlove->mMiiNo) &&
        mResult == EResult_Win0) {
        pPlayer->SetDefeatChampion();
    }

    RPBoxScene::GetInstance()->GetLytSkillGraph()->SetSkillLevel(0, level);
}

/**
 * @brief Fades the screen to its normal color
 *
 * @param ratio 0 for black or white, 1 for the normal color
 */
static void SetFadeColor(f32 ratio, BOOL isBlack,
                         RPGrpView::ScreenEffect* pEffect) {
    if (isBlack) {
        GXColor color = {0, 0, 0, 255};
        color.r = 255.0f * ratio;
        color.g = 255.0f * ratio;
        color.b = 255.0f * ratio;
        pEffect->SetColorMultiply(color);
    } else {
        GXColor color = {255, 255, 255, 0};
        color.a = 255.0f * (1.0f - ratio);
        pEffect->SetColorBlend(color);
    }
}

bool RPBoxMain::IsSkipReplay() const {
    bool isSkip = false;

    if (mMode == EMode_Single || mMode == EMode_Demo) {
        int chan = GetObjManager()->GetBoxer(0)->mpCtrl->GetChannel();
        isSkip = EGG::CoreControllerMgr::instance()
                     ->getNthController(
                         chan)
                     ->downTrigger(BUTTON_SKIP);
    } else if (mMode == EMode_Versus) {
        for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
            if ((mResult == EResult_Win0 && i == 0) ||
                (mResult == EResult_Win1 && i == 1) ||
                mResult == EResult_Draw) {
                s8 chan = GetObjManager()->GetBoxer(i)->mpCtrl->GetChannel();
                if (chan != -1) {
                    isSkip |= EGG::CoreControllerMgr::instance()
                                  ->getNthController(chan)
                                  ->downTrigger(BUTTON_SKIP);
                }
            }
        }
    }

    return isSkip;
}

/**
 * @brief Sets the position of a layout on the screen
 */
static inline void SetPos(RPBoxLayoutArg* pArg, nw4r::math::VEC2 pos) {
    pArg->pos[0] = pos.x;
    pArg->pos[1] = pos.y;
}

void RPBoxMain::ShowHint(int kind, u8 boxer, BOOL show) const {
    static const int sSingleCommands[2][2] = {{0, 1}, {6, 7}};
    static const int sVersusCommands[2][2][2] = {{{2, 3}, {8, 9}},
                                                 {{4, 5}, {10, 11}}};

    RPBoxBoxer* pBoxer = GetObjManager()->GetBoxer(boxer);
    if (pBoxer->mView3D == -1) {
        return;
    }

    RPBoxLayoutArg arg;
    arg.frame = 120;

    if (mMode == EMode_Single || mMode == EMode_Demo) {
        arg.command = sSingleCommands[kind][show ? 0 : 1];
        arg.layout = RPBoxLayoutArg::ELayout_None;
    } else {
        arg.command = sVersusCommands[boxer][kind][show ? 0 : 1];
        arg.layout = RPBoxLayoutArg::ELayout_None;
    }

    if (kind == 1 && pBoxer->mView3D != -1) {
        nw4r::math::VEC3 pos;
        RPBoxScene::GetInstance()->GetView(static_cast<u8>(pBoxer->mView3D))->GetWorldToScreen(
            &pos, pBoxer->mpHead->mpRigidBody->mPos);
        nw4r::math::VEC2 pos2D;
        pos2D.x = pos.x;
        pos2D.y = pos.y;
        SetPos(&arg, pos2D);
    }

    RPBoxLayoutManager::GetInstance()->Send(arg);
}

void RPBoxMain::ShowGauge(BOOL show) {
    if (show) {
        if (!(mFlags & EFlag_Gauge)) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Gauge;
            arg.command = 0;
            RPBoxLayoutManager::GetInstance()->Send(arg);

            arg.layout = RPBoxLayoutArg::ELayout_Gauge;
            arg.command = 1;
            arg.round = mRound;
            RPBoxLayoutManager::GetInstance()->Send(arg);

            mFlags |= EFlag_Gauge;
        }
    } else {
        if (mFlags & EFlag_Gauge) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Gauge;
            arg.command = 3;
            RPBoxLayoutManager::GetInstance()->Send(arg);

            mFlags &= ~EFlag_Gauge;
        }
    }
}

void RPBoxMain::CalcFTest(int score, int miss) {
    RPBoxLayoutManager::GetInstance()->SetFTestTimeRatio(mTime /
                                                         GetTimeMax());

    {
        RPBoxLayoutArg arg;
        arg.score = score;
        arg.scoreKind = 0;
        SetCommand(&arg, RPBoxLayoutArg::ELayout_FTest, 7);
        RPBoxLayoutManager::GetInstance()->Send(arg);
    }

    if (miss != -1) {
        RPBoxLayoutArg arg;
        arg.score = -miss;
        arg.scoreKind = 1;
        SetCommand(&arg, RPBoxLayoutArg::ELayout_FTest, 7);
        RPBoxLayoutManager::GetInstance()->Send(arg);
    }
}

bool RPBoxMain::IsDefeatChampion(int player) const {
    return RPSportsPlayerMgr::GetInstance()
        ->GetPlayer(player)
        ->IsDefeatChampion();
}

BOOL RPBoxMain::Stub_802CB9C4() const {
    return FALSE;
}
