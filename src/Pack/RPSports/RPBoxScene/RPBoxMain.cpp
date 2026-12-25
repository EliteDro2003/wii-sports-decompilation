#include <Pack/RPAudio/archive/rp_Box_sound.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLayoutManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytExplain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLytJudge.h>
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
// MATCH: Built with -inline deferred (see configure.py). Only this setting puts
// the tables in .rodata in the opposite order of the code.

//! View of the common layouts, its screen effect fades the whole picture
static const int VIEW_FADE = 28;

//! Buttons that skip the replay
static const u32 BUTTON_SKIP = EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B;

//! Replays after a knockout, in order
static const RPBoxReplay::EKind REPLAY_KINDS[] = {RPBoxReplay::EKind_Down,
                                                  RPBoxReplay::EKind_Finish};

//! Text for each EResult, with one player and with two
static const u8 RESULT_TEXTS[2][4] = {
    {RPSportsText3D::EType_Win, RPSportsText3D::EType_Win,
     RPSportsText3D::EType_Lose, RPSportsText3D::EType_Tie},
    {RPSportsText3D::EType_Win, RPSportsText3D::EType_Win,
     RPSportsText3D::EType_Win, RPSportsText3D::EType_Tie}};

static void SetFadeColor(f32 ratio, BOOL isBlack,
                         RPGrpView::ScreenEffect* pEffect);
static f32 GetFrameRatio(int frame, f32 start, f32 end);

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
 * @brief Gets the length of a round or of a training in game frames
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
 * @brief Tests whether the mode is a match with one player
 */
inline BOOL RPBoxMain::IsSingle() const {
    return mMode == EMode_Single || mMode == EMode_Demo;
}

/**
 * @brief Tests whether the first round starts with the explanation
 * @details It does when the skill level of every player is 0, but not again
 * after a knockdown.
 */
inline BOOL RPBoxMain::IsExplainRound() const {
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
    return mMode == EMode_Single || mMode == EMode_Versus ||
           mMode == EMode_Demo;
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
 * @brief Result of a training, see the members of RPBoxTraining
 */
struct TrainingScore {
    f32 score;   // at 0x0
    u16 points;  // at 0x4
    u16 penalty; // at 0x6
    u16 count;   // at 0x8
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

/**
 * @brief Clears the match and starts the first state, but keeps the mode
 */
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

/**
 * @brief Runs the state of the match or of the training
 * @details The mode is unknown at first. In the second frame this picks it from
 * the settings of the scene and the number of players, and resets the scene.
 */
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

/**
 * @brief Does nothing. RPBoxScene calls it between the two updates of the
 * objects.
 */
void RPBoxMain::VF_0x1C() {}

void RPBoxMain::CalcLayout() {
    RPBoxLayoutManager::GetInstance()->SetFrameStep(
        RPUtlDohObjMgrBase::GetFrameStep());
    RPBoxLayoutManager::GetInstance()->Calc();
}

void RPBoxMain::Exit() {
    RPBoxLayoutManager::GetInstance()->Exit();
    RPBoxLayoutManager::DestroyInstance();
}

/**
 * @brief Draws the 2D layouts, and a line between the two halves of the screen
 */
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

/**
 * @brief Runs a match: three rounds, and the end by a knockout or by the judges
 */
// MATCH: The const locals and the order of the first two pick the registers.
void RPBoxMain::CalcMatch() {
    //! Voice for each round
    static const int sRoundVoices[] = {RPBoxSound::EVoice_Round1,
                                       RPBoxSound::EVoice_Round2,
                                       RPBoxSound::EVoice_FinalRound};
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

            // Give the names and the faces to the gauge
            {
                RPBoxLayoutArg arg;
                SetCommand(&arg, RPBoxLayoutArg::ELayout_Gauge,
                           RPBoxLayoutArg::EGaugeCommand_SetNames);
                SetIcons(&arg, GetObjManager()->GetMiiManager()->GetIcon(mii0),
                         GetObjManager()->GetMiiManager()->GetIcon(mii1));
                SetNames(&arg, GetObjManager()->GetMiiManager()->GetName(mii0),
                         GetObjManager()->GetMiiManager()->GetName(mii1));
                arg.playMode = mMode == EMode_Versus
                                   ? RPBoxLayoutArg::EPlay_Versus
                                   : RPBoxLayoutArg::EPlay_Single;
                RPBoxLayoutManager::GetInstance()->Send(arg);
            }

            // Open the "VS" screen
            if (mMode == EMode_Demo) {
                mState.ChangeState(EMatchState_Ready);
            } else {
                if (mRound == 0) {
                    RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                        RPBoxCameraChanger::EState_Intro);
                }
                GetWipe()->StartSlide(RPBoxScene::EView_Main,
                                      RPBoxScene::EView_Left,
                                      RPBoxScene::EView_Right);
                GetWipe()->StartText(RPBoxScene::EView_Main,
                                     RPSportsText3D::EType_Vs, false, 0.0f,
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
            // MATCH: The original reads the scene once more here and does
            // nothing with it
            GetSound();
        }
        if (frame == 0) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Round);
        }

        // Show and say the number of the round
        if (frame == 80) {
            GetWipe()->StartNumber(RPBoxScene::EView_Main,
                                   RPSportsText3DNumber::EType_Round, mRound,
                                   0.0f, 0.0f);
        }
        if (frame == 130) {
            GetSound()->PlayVoice(sRoundVoices[mRound], 15);
        }

        // The boxers walk to the center
        pPosition->CalcIntro();

        if (frame == 320) {
            mState.ChangeState(EMatchState_Ready);
            if (!IsExplainRound()) {
                GetSound()->PlayGong(RPBoxSound::EGong_Round);
            }
            GetWipe()->StartFade(RPBoxScene::EView_2D, 0);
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

        // Without the explanation, "Fight" comes now
        if (!IsExplainRound()) {
            if (frame == 30) {
                GetWipe()->StartText(RPBoxScene::EView_Main,
                                     RPSportsText3D::EType_Fight, false, 0.0f,
                                     0.0f);
            }
            if (frame == 52) {
                GetSound()->PlayVoice(RPBoxSound::EVoice_Fight, 15);
            }
        }

        if (frame >= 80) {
            if (IsExplainRound()) {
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

        // When the time is over, wait until nothing happens in the ring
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
            // Keep the damage for the judges
            for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
                mDamages[i][mRound] =
                    GetObjManager()->GetBoxer(i)->mpCondition->mRoundDamage;
            }
        }
        if (frame == 10) {
            GetSound()->PlayGong(RPBoxSound::EGong_Round);
        }
        if (frame == 10) {
            GetSound()->PlayCheer(mRound == 2 ? RPBoxSound::ECheer_MatchEnd
                                               : RPBoxSound::ECheer_RoundEnd);
        }
        if (frame == 60) {
            ShowGauge(FALSE);
        }

        // Go on with the next round, or with the judges after the third
        if (frame >= 120) {
            mRound++;
            if (mRound >= 3) {
                mRound = 2;
                mState.ChangeState(EMatchState_Judge);
            } else {
                mState.ChangeState(EMatchState_NextRound);
            }
            GetWipe()->StartFade(RPBoxScene::EView_2D, 0);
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
        pPosition->SetJudge();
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

/**
 * @brief Explains the controls page by page, then starts the first round
 * @details Each page stays for 600 frames. A player can skip all of them with
 * the Minus button.
 */
void RPBoxMain::CalcExplain() {
    typedef RPBoxLayoutArg Arg;
    typedef RPBoxLytExplain Lyt;

    switch (mPhase.GetState()) {
    case 0: {
        int frame = mPhase.GetFrame();
        BOOL isEnd = FALSE;

        // The step of the phase counts the pages. Open the next one when the
        // last one has closed
        if (frame == 0 ||
            !RPBoxLayoutManager::GetInstance()->IsExplainActive()) {
            BOOL isRight = GetObjManager()->GetBoxer(0)->IsRightHand();
            int commands[6] = {
                isRight ? Arg::EExplainCommand_OpenRight + Lyt::cPage_Stance
                        : Arg::EExplainCommand_OpenLeft + Lyt::cPage_Stance,
                // MATCH: cPage_GuardFace (0) is left out, a sum adds code here
                isRight ? Arg::EExplainCommand_OpenRight
                        : Arg::EExplainCommand_OpenLeft,
                isRight ? Arg::EExplainCommand_OpenRight + Lyt::cPage_PunchFace
                        : Arg::EExplainCommand_OpenLeft + Lyt::cPage_PunchFace,
                isRight ? Arg::EExplainCommand_OpenRight + Lyt::cPage_GuardBody
                        : Arg::EExplainCommand_OpenLeft + Lyt::cPage_GuardBody,
                isRight ? Arg::EExplainCommand_OpenRight + Lyt::cPage_PunchBody
                        : Arg::EExplainCommand_OpenLeft + Lyt::cPage_PunchBody,
                isRight ? Arg::EExplainCommand_OpenRight + Lyt::cPage_Dodge
                        : Arg::EExplainCommand_OpenLeft + Lyt::cPage_Dodge,
            };

            if (mPhase.GetStep() >= 6) {
                mPhase.ChangeState(1);
            } else {
                RPBoxLayoutArg arg;
                SetCommand(&arg, RPBoxLayoutArg::ELayout_Explain,
                           commands[mPhase.GetStep()]);
                arg.frame = 600;
                arg.playMode = mMode == EMode_Versus
                                   ? RPBoxLayoutArg::EPlay_Versus
                                   : RPBoxLayoutArg::EPlay_Single;
                RPBoxLayoutManager::GetInstance()->Send(arg);
                mPhase.SetStep(mPhase.GetStep() + 1);
            }
        } else if (IsSkipAny()) {
            // Close the open page and go on
            BOOL isRight = GetObjManager()->GetBoxer(0)->IsRightHand();
            int commands[6] = {
                isRight ? Arg::EExplainCommand_CloseRight + Lyt::cPage_Stance
                        : Arg::EExplainCommand_CloseLeft + Lyt::cPage_Stance,
                isRight ? Arg::EExplainCommand_CloseRight + Lyt::cPage_GuardFace
                        : Arg::EExplainCommand_CloseLeft + Lyt::cPage_GuardFace,
                isRight ? Arg::EExplainCommand_CloseRight + Lyt::cPage_PunchFace
                        : Arg::EExplainCommand_CloseLeft + Lyt::cPage_PunchFace,
                isRight ? Arg::EExplainCommand_CloseRight + Lyt::cPage_GuardBody
                        : Arg::EExplainCommand_CloseLeft + Lyt::cPage_GuardBody,
                isRight ? Arg::EExplainCommand_CloseRight + Lyt::cPage_PunchBody
                        : Arg::EExplainCommand_CloseLeft + Lyt::cPage_PunchBody,
                isRight ? Arg::EExplainCommand_CloseRight + Lyt::cPage_Dodge
                        : Arg::EExplainCommand_CloseLeft + Lyt::cPage_Dodge,
            };

            RPBoxLayoutArg arg;
            SetCommand(&arg, RPBoxLayoutArg::ELayout_Explain,
                       commands[mPhase.GetStep() - 1]);
            arg.playMode = mMode == EMode_Versus
                               ? RPBoxLayoutArg::EPlay_Versus
                               : RPBoxLayoutArg::EPlay_Single;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(1);
            GetSound()->StopWaveBgm(60);
            isEnd = TRUE;
        }

        // The music fades out just before the last page closes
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

    // Wait, then ring the bell
    case 1: {
        if (static_cast<int>(mPhase.GetFrame()) > 80) {
            mPhase.ChangeState(2);
            GetSound()->PlayGong(RPBoxSound::EGong_Round);
        }
        break;
    }

    // "Fight"
    case 2: {
        int frame = mPhase.GetFrame();
        if (frame == 30) {
            GetWipe()->StartText(RPBoxScene::EView_Main,
                                 RPSportsText3D::EType_Fight, false, 0.0f,
                                 0.0f);
        }
        if (frame == 52) {
            GetSound()->PlayVoice(RPBoxSound::EVoice_Fight, 15);
        }
        if (static_cast<u32>(mPhase.GetFrame()) >= 120) {
            mState.ChangeState(EMatchState_Fight);
        }
        break;
    }
    }
}

/**
 * @brief Tests whether a match shows the explanation of the controls
 */
BOOL RPBoxMain::IsExplaining() const {
    return (mMode == EMode_Single || mMode == EMode_Versus) &&
           mState.GetState() == EMatchState_Explain && mPhase.GetState() == 0;
}

/**
 * @brief Tests whether a match shows a replay, or fades out after it
 */
BOOL RPBoxMain::IsReplay() const {
    return IsMatch() && mState.GetState() == EMatchState_Down &&
           (mPhase.GetState() == EDownPhase_Replay ||
            mPhase.GetState() == EDownPhase_End);
}

/**
 * @brief Runs the time of the round, and leaves the fight at a knockdown
 * @details The rest shows hints for three events of the director. Nothing
 * starts these events, so the phase stays 0.
 */
void RPBoxMain::CalcFight() {
    mTime -= RPUtlDohObjMgrBase::GetFrameStep();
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

/**
 * @brief Counts after a knockdown, and shows the replays after a knockout
 */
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
            GetSound()->PlayCheer(RPBoxSound::ECheer_Down);
        }

        // Wait until a boxer that is down lies on the floor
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
        // Back to normal speed
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 20, 0, 0);
        }
        if (frame == 8) {
            GetSound()->PlayVoice(RPBoxSound::EVoice_Down,
                                  RPBoxScene::GetInstance()
                                      ->GetDirector()
                                      ->GetActions()
                                      .down);
        }
        if (frame == 8) {
            GetWipe()->StartText(RPBoxScene::EView_Main,
                                 RPSportsText3D::EType_Down, false, 0.0f, 0.0f);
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
        // 50 frames for each number. RPBoxCondition gets the boxer up when
        // mDownFrame is high enough
        f32 ratio = frame / 50.0f;
        mDownFrame = mDownCount + ratio;

        if (frame == 0) {
            GetWipe()->StartNumber(RPBoxScene::EView_Main,
                                   RPSportsText3DNumber::EType_Count10,
                                   mDownCount, 0.0f, 0.0f);
        }
        if (frame == 2) {
            GetSound()->PlayCount(mDownCount, RPBoxScene::GetInstance()
                                                  ->GetDirector()
                                                  ->GetActions()
                                                  .down);
        }

        // The next number, or the end of the count when nobody is down any more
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
        // The fight goes on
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
            // The boxer that still stands wins
            if ((down & 1) && (down & 2)) {
                mResult = EResult_Draw;
            } else if (down & 2) {
                mResult = EResult_Win0;
            } else {
                mResult = EResult_Win1;
            }
        }
        if (frame == 2) {
            GetSound()->PlayGong(RPBoxSound::EGong_KnockOut);
        }
        if (frame == 8) {
            GetSound()->PlayCheer(RPBoxSound::ECheer_KnockOut);
        }
        if (frame == 40) {
            GetSound()->PlayVoice(RPBoxSound::EVoice_KnockOut, 3);
        }
        if (frame == 20) {
            GetWipe()->StartText(RPBoxScene::EView_Main,
                                 RPSportsText3D::EType_Ko, false, 0.0f, 0.0f);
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
        // Start a replay, the first one when the wipe covers the screen
        case 0: {
            BOOL isReady = FALSE;
            if (mReplayIndex == 0) {
                if (frame == 0) {
                    GetWipe()->StartScene(RPBoxScene::EView_Main,
                                          RPSportsWipeScene::EType_Replay);
                } else if (GetWipe()->IsSceneCovered()) {
                    isReady = TRUE;
                }
            } else {
                isReady = TRUE;
            }

            if (isReady) {
                RPBoxScene::GetInstance()->GetReplay()->Play(
                    REPLAY_KINDS[mReplayIndex]);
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

        // Play. After the first one comes the second. The end of the second one
        // runs during the fade
        case 1: {
            RPBoxReplay* pReplay = RPBoxScene::GetInstance()->GetReplay();
            f32 remain = GetRemain(pReplay->mLength, pReplay->mPlayFrame,
                                   pReplay->mSpeed);

            if (REPLAY_KINDS[mReplayIndex] == RPBoxReplay::EKind_Finish) {
                if (remain <= 135.0f) {
                    mPhase.ChangeState(EDownPhase_End);
                }
            } else if (remain <= 8.0f) {
                mReplayIndex++;
                GetWipe()->StartFade(RPBoxScene::EView_2D, 0);
                mPhase.SetStep(0);
            }

            if (IsSkipReplay()) {
                mPhase.ChangeState(EDownPhase_End);
            }
            mReplayFrame++;
            break;
        }

        // Wait for the end of the wipe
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

        // Fade to black when the player lost against the CPU or nobody won,
        // else to white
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
                RPBoxReplay::EFlag_KeepEnd);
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

/**
 * @brief Shows who won each round after three rounds without a knockout
 */
void RPBoxMain::CalcJudge() {
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    // Find the winner, and open the layout after the camera has moved
    case 0: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Judge);
            GetSound()->SetMode(RPBoxSound::EMode_NoBoxer);
            Judge();
        } else if (RPBoxScene::GetInstance()->GetCameraChanger()->IsNormal()) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Judge;
            arg.command = RPBoxLayoutArg::EJudgeCommand_Start;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(1);
        }

        if (frame == 8) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Judge);
        }
        break;
    }

    // Send the results once the layout is open
    case 1: {
        if (frame != 0 &&
            RPBoxLayoutManager::GetInstance()->GetJudgeState() !=
                RPBoxLytJudge::cState_In &&
            RPBoxLayoutManager::GetInstance()->GetJudgeState() ==
                RPBoxLytJudge::cState_Open) {
            RPBoxLayoutArg arg;
            for (int i = 0; i < 3; i++) {
                SetResult(&arg, i, mScores[i]);
            }
            arg.layout = RPBoxLayoutArg::ELayout_Judge;
            arg.command = RPBoxLayoutArg::EJudgeCommand_SetResult;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(2);
        }
        break;
    }

    // Follow the layout and play the sounds. Each step belongs to a round: the
    // layout goes to the next state when it lights the lamp of the winner
    case 2: {
        switch (RPBoxLayoutManager::GetInstance()->GetJudgeState()) {
        case RPBoxLytJudge::cState_Round1: {
            if (mPhase.GetStep() == 0) {
                mPhase.SetStep(1);
                GetSound()->PlaySe(RPBoxSound::ESe_Judge);
            }
            break;
        }

        case RPBoxLytJudge::cState_Round2: {
            if (mPhase.GetStep() == 1) {
                mPhase.SetStep(2);
                GetSound()->PlaySe(RPBoxSound::ESe_Judge);
                if (mLastRound == 1) {
                    GetSound()->PlayCheer(RPBoxSound::ECheer_Judge);
                }
            }
            break;
        }

        case RPBoxLytJudge::cState_Point: {
            if (mPhase.GetStep() == 2) {
                mPhase.SetStep(3);
                GetSound()->PlaySe(RPBoxSound::ESe_Judge);
                if (mLastRound == 2) {
                    GetSound()->PlayCheer(RPBoxSound::ECheer_Judge);
                }
            }
            break;
        }

        case RPBoxLytJudge::cState_Finish: {
            if (mPhase.GetStep() == 3) {
                mPhase.ChangeState(3);
            }
            break;
        }

        // Not reached, only the next phase closes the layout
        case RPBoxLytJudge::cState_Out: {
            if (mPhase.GetStep() != 5) {
                mPhase.SetStep(5);
            }
            break;
        }

        case RPBoxLytJudge::cState_None: {
            if (mPhase.GetStep() == 5) {
                mPhase.ChangeState(4);
            }
            break;
        }
        }
        break;
    }

    // Show the points for a while, then close the layout
    case 3: {
        if (frame == 4) {
            GetSound()->PlaySe(RPBoxSound::ESe_Judge);
        }
        if (frame >= 120) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Judge;
            arg.command = RPBoxLayoutArg::EJudgeCommand_End;
            RPBoxLayoutManager::GetInstance()->Send(arg);
            mPhase.ChangeState(4);
        }
        break;
    }

    // Fade out like after a knockout, but not after a draw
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

/**
 * @brief Shows the winner, then hands over to the result screen
 */
void RPBoxMain::CalcResult() {
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    // Place the boxers. After a draw by the judges the camera does not change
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

    // Fade in and show the text with the result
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
            GetWipe()->StartText(RPBoxScene::EView_Main,
                                 RESULT_TEXTS[type][mResult], true, 0.0f, 0.0f);
        }
        if (frame >= 60 && GetWipe()->IsTextEnd(RESULT_TEXTS[type][mResult])) {
            mPhase.ChangeState(2);
        }
        if (frame == 290) {
            GetSound()->PlayBgm(RPBoxSound::EBgm_Result);
        }
        break;
    }

    // Show the winner
    case 2: {
        if (frame == 0) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Winner);
        } else if (RPBoxScene::GetInstance()->GetCameraChanger()->IsNormal()) {
            mPhase.ChangeState(3);
        }
        break;
    }

    // Wait a moment
    case 3: {
        if (frame >= 90) {
            GetWipe()->StartFade(RPBoxScene::EView_2D, 0);
            mPhase.ChangeState(4);
        }
        break;
    }

    // Open the result screen with the new skill level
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

/**
 * @brief Introduces a training and shows "Start"
 * @details The fitness test leaves out the introduction.
 */
void RPBoxMain::CalcTrainingReady() {
    //! Music for each training, from EMode_Mitt on
    static const u32 sBgms[] = {BGM_Training_Mituchi, BGM_Training_Tamayoke,
                                BGM_Training_Sandbag};
    static const int sCommands[] = {RPBoxLayoutArg::EFTestCommand_OpenMitt,
                                    RPBoxLayoutArg::EFTestCommand_OpenBall,
                                    RPBoxLayoutArg::EFTestCommand_OpenSandbag};
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    // Clear the score, and introduce the player
    case 0: {
        if (frame == 0) {
            mTime = GetTimeMax();

            RPBoxTraining* pTraining = GetObjManager()->GetTraining(mMode);
            TrainingScore score = {0.0f, 0, 0, 0};
            pTraining->mScore = score.score;
            pTraining->mPoints = score.points;
            pTraining->mPenalty = score.penalty;
            pTraining->mCount = score.count;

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

    // Wait for the end of the introduction
    case 1: {
        if (RPBoxScene::GetInstance()->GetLytPlayerIntro()->IsClosed() &&
            frame >= 30) {
            RPBoxScene::GetInstance()->GetCameraChanger()->SetState(
                RPBoxCameraChanger::EState_Training);
            mPhase.ChangeState(2);
        }
        break;
    }

    // "Start"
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

    // Open the layout with the time and the score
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

/**
 * @brief Runs the time of a training and shows the score
 */
void RPBoxMain::CalcTrainingPlay() {
    if (static_cast<int>(mState.GetFrame()) == 0) {
        GetSound()->SetMode(RPBoxSound::EMode_Normal);
    }

    RPBoxPosition* pPosition = GetObjManager()->GetPosition();
    mTime -= RPUtlDohObjMgrBase::GetFrameStep();
    if (mTime <= 0.0f) {
        mTime = 0.0f;
    }

    RPBoxScene::GetInstance()->GetDirector()->SetTraining();

    int points = 0;
    int penalty = -1; // The sandbags have none
    RPBoxTraining* pTraining = GetObjManager()->GetTraining(mMode);
    mTrainingScore = static_cast<int>(pTraining->mScore);

    switch (mMode) {
    case EMode_Mitt: {
        pPosition->Stub_802E7B90();
        points = pTraining->mPoints;
        penalty = pTraining->mPenalty;
        break;
    }

    case EMode_Ball: {
        pPosition->Stub_802E7B8C();
        points = pTraining->mPoints;
        penalty = pTraining->mPenalty;
        break;
    }

    case EMode_Sandbag: {
        pPosition->Stub_802E7B88();
        points = pTraining->mPoints;
        break;
    }
    }

    if (0.0f == mTime) {
        GetObjManager()->GetTraining(mMode)->Finish();
        mState.ChangeState(ETrainingState_End);
    }

    CalcFTest(points, penalty);
}

/**
 * @brief Shows "Finish" and hands the score over
 */
void RPBoxMain::CalcTrainingEnd() {
    static const int sCommands[] = {RPBoxLayoutArg::EFTestCommand_CloseMitt,
                                    RPBoxLayoutArg::EFTestCommand_CloseBall,
                                    RPBoxLayoutArg::EFTestCommand_CloseSandbag};
    int frame = mPhase.GetFrame();

    switch (mPhase.GetState()) {
    // "Finish"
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

    // Wait a moment. The phase ends at frame 10, so the command to close the
    // layout is never sent and it stays open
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

    // Give the points to the result screen, or a score of 0 to 1000 to the
    // fitness test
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
                    ratio =
                        0.3f * RPBoxGetRatio(pTraining->mScore, 0.0f, 15.0f);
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

/**
 * @brief Forgets the time, the rounds and the results of the last match
 */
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

/**
 * @brief Decides who won each round and the match
 * @details The boxer that took less damage wins a round. Up to 0.1 more or less
 * is a draw, a full health is 1. The one with more rounds wins the match.
 *
 * mLastRound becomes the second round only for a boxer that wins all three. For
 * all other results it is the third.
 */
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
 * @brief Multiplies two numbers
 */
// MATCH: A call keeps the product out of an fmadds.
static inline f32 Mul(f32 a, f32 b) {
    return a * b;
}

/**
 * @brief Gives the player the new skill level after a match against the CPU
 * @details The level loses 4%. Then it gains up to 50 points for the skill of
 * the opponent. A win adds up to 75 to them, and a defeat takes up to 75 away,
 * but not below 0. A draw is in between and depends on the damage of both.
 */
void RPBoxMain::CalcSkillLevel() {
    if (mMode != EMode_Single) {
        return;
    }

    f32 level = GetObjManager()->GetMiiManager()->GetSkillLevel(0);
    f32 roundMax = static_cast<u16>(RPBoxCondition::GetRoundMax()); // Not used

    // The damage that each boxer took, without the first full health
    f32 damage0 = GetObjManager()->GetBoxer(0)->mpCondition->mMatchDamage;
    f32 damage1 = GetObjManager()->GetBoxer(1)->mpCondition->mMatchDamage;
    damage0 -= 1.0f;
    damage1 -= 1.0f;
    if (damage0 < 0.0f) {
        damage0 = 0.0f;
    }
    if (damage1 < 0.0f) {
        damage1 = 0.0f;
    }

    // How clear a win is: 1 for little damage, 0 for two more healths. How bad
    // a defeat is depends on the damage of the opponent in the same way.
    f32 round = mRound; // Not used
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

    gain = gain + Mul(50.0f, GetObjManager()->GetMiiManager()->mOpponentSkill);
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
 * @brief Colors the screen for a fade
 *
 * @param ratio 0 for black or white, 1 for the normal picture
 * @param isBlack Whether to use black, else white
 * @param pEffect Effect of the view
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

/**
 * @brief Tests whether a player skips the replay with the A or B button
 * @details With two players only the winner can do it, or both after a draw.
 */
bool RPBoxMain::IsSkipReplay() const {
    bool isSkip = false;

    if (mMode == EMode_Single || mMode == EMode_Demo) {
        int chan = GetObjManager()->GetBoxer(0)->mpCtrl->GetChannel();
        isSkip = EGG::CoreControllerMgr::instance()
                     ->getNthController(chan)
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

/**
 * @brief Shows or hides a hint for a player
 * @details It has no effect: the command goes to no layout. Also, nothing
 * starts the events that lead here, see CalcFight.
 *
 * @param kind 0 for the boxer that dodged. 1 for its opponent or for a tired
 * boxer, this one follows the head. The text of the hints is unknown.
 * @param boxer Boxer of the player
 * @param show Whether to show the hint
 */
void RPBoxMain::ShowHint(int kind, u8 boxer, BOOL show) const {
    //! Commands to show and to hide each kind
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
        RPBoxScene::GetInstance()
            ->GetView(static_cast<u8>(pBoxer->mView3D))
            ->GetWorldToScreen(&pos, pBoxer->mpHead->mpRigidBody->mPos);
        nw4r::math::VEC2 pos2D;
        pos2D.x = pos.x;
        pos2D.y = pos.y;
        SetPos(&arg, pos2D);
    }

    RPBoxLayoutManager::GetInstance()->Send(arg);
}

/**
 * @brief Shows or hides the gauge with the time and the round
 */
void RPBoxMain::ShowGauge(BOOL show) {
    if (show) {
        if (!(mFlags & EFlag_Gauge)) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Gauge;
            arg.command = RPBoxLayoutArg::EGaugeCommand_Show;
            RPBoxLayoutManager::GetInstance()->Send(arg);

            arg.layout = RPBoxLayoutArg::ELayout_Gauge;
            arg.command = RPBoxLayoutArg::EGaugeCommand_SetRound;
            arg.round = mRound;
            RPBoxLayoutManager::GetInstance()->Send(arg);

            mFlags |= EFlag_Gauge;
        }
    } else {
        if (mFlags & EFlag_Gauge) {
            RPBoxLayoutArg arg;
            arg.layout = RPBoxLayoutArg::ELayout_Gauge;
            arg.command = RPBoxLayoutArg::EGaugeCommand_Hide;
            RPBoxLayoutManager::GetInstance()->Send(arg);

            mFlags &= ~EFlag_Gauge;
        }
    }
}

/**
 * @brief Updates the time and the score of a training
 *
 * @param points Points that the player won
 * @param penalty Points that the player lost, or -1 to leave them out
 */
void RPBoxMain::CalcFTest(int points, int penalty) {
    RPBoxLayoutManager::GetInstance()->SetFTestTimeRatio(mTime /
                                                         GetTimeMax());

    {
        RPBoxLayoutArg arg;
        arg.score = points;
        arg.scoreKind = RPBoxLayoutArg::EScore_Won;
        SetCommand(&arg, RPBoxLayoutArg::ELayout_FTest,
                   RPBoxLayoutArg::EFTestCommand_SetScore);
        RPBoxLayoutManager::GetInstance()->Send(arg);
    }

    if (penalty != -1) {
        RPBoxLayoutArg arg;
        arg.score = -penalty;
        arg.scoreKind = RPBoxLayoutArg::EScore_Lost;
        SetCommand(&arg, RPBoxLayoutArg::ELayout_FTest,
                   RPBoxLayoutArg::EFTestCommand_SetScore);
        RPBoxLayoutManager::GetInstance()->Send(arg);
    }
}

/**
 * @brief Tests whether a player has beaten the champion
 */
bool RPBoxMain::IsDefeatChampion(int player) const {
    return RPSportsPlayerMgr::GetInstance()
        ->GetPlayer(player)
        ->IsDefeatChampion();
}

/**
 * @brief Always FALSE. What it tested is unknown.
 */
BOOL RPBoxMain::Stub_802CB9C4() const {
    return FALSE;
}
