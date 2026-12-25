#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Box_sound.h>
#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpView.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraChanger.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound3DActor.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSoundActor.h>
// Last, for the order of the virtual tables
#include <Pack/RPSports/RPBoxScene/RPBoxFxSetter.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

#include <nw4r/snd.h>

// NOTE: The names of the tables are guesses. Most sounds come in pairs: one for
// the speaker of the controller, and one in the _TV table for the TV. The sound
// archive sets the volume of each, see RPSndAudioMgr::setRemote.

//! By EGroupSe
static const u32 GROUP_SE[14] = {
    SE_TR_Tired_BOY, SE_TR_Tired_GAL, SE_TR_parrying_wait, SE_TR_parrying_ok,
    SE_TR_weave_swey, SE_TR_down_mat,
    SE_TR_Training_Sparring_trainer_hit_voice,
    SE_TR_Training_Sparring_trainer_punch_NG_voice,
    SE_TR_Training_Sparring_trainer_praise,
    SE_TR_Training_Tamayoke_trainer_throw_voice,
    SE_TR_Training_SandBag_down_sandbag, SE_TR_Training_SandBag_up_sandbag,
    SE_TR_SandBagHitFloor, SE_TR_SandBagHitWall};
static const u32 GROUP_SE_TV[12] = {
    SE_TR_Tired_BOY_TVSP, SE_TR_Tired_GAL_TVSP, SE_TR_parrying_wait_TVSP,
    SE_TR_parrying_ok_TVSP, SE_TR_weave_swey_TVSP, SE_TR_down_mat_TVSP};

//! By ESe
static const u32 SE[4] = {
    SE_TR_Training_Tamayoke_ok, SE_TR_Common_Sports_Training_NotGood,
    SE_TR_HanteiKekkaHyouji, SE_TR_Training_CountDown};

//! By ERateSe. The archive gives the balls volume 0, except for the tennis ball
static const u32 RATE_SE[7] = {
    SE_TR_body_move, SE_TR_Training_Tamayoke_trainer_throw,
    SE_TR_Training_Tamayoke_hit_pinpon,
    SE_TR_Training_Tamayoke_hit_tennis_ball,
    SE_TR_Training_Tamayoke_hit_baseball_ball,
    SE_TR_Training_Tamayoke_hit_golf_ball,
    SE_TR_Training_Tamayoke_hit_bowling_ball};
static const u32 RATE_SE_TV[7] = {
    SE_TR_body_move_TVSP, 0, SE_TR_Training_Tamayoke_hit_pinpon_TVSP,
    SE_TR_Training_Tamayoke_hit_tennis_ball_TVSP,
    SE_TR_Training_Tamayoke_hit_baseball_ball_TVSP,
    SE_TR_Training_Tamayoke_hit_golf_ball_TVSP,
    SE_TR_Training_Tamayoke_hit_bowling_ball_TVSP};

//! Count of a knockdown
static const u32 COUNT_SE[10] = {
    VOICE_TR_Count_1, VOICE_TR_Count_2, VOICE_TR_Count_3, VOICE_TR_Count_4,
    VOICE_TR_Count_5, VOICE_TR_Count_6, VOICE_TR_Count_7, VOICE_TR_Count_8,
    VOICE_TR_Count_9, VOICE_TR_Count_10};
static const u32 COUNT_SE_TV[10] = {
    VOICE_TR_Count_1_TVSP, VOICE_TR_Count_2_TVSP, VOICE_TR_Count_3_TVSP,
    VOICE_TR_Count_4_TVSP, VOICE_TR_Count_5_TVSP, VOICE_TR_Count_6_TVSP,
    VOICE_TR_Count_7_TVSP, VOICE_TR_Count_8_TVSP, VOICE_TR_Count_9_TVSP,
    VOICE_TR_Count_10_TVSP};
//! For a boxer without a controller
static const u32 COUNT_SE_CPU[10] = {
    VOICE_TR_Count_1_CPU, VOICE_TR_Count_2_CPU, VOICE_TR_Count_3_CPU,
    VOICE_TR_Count_4_CPU, VOICE_TR_Count_5_CPU, VOICE_TR_Count_6_CPU,
    VOICE_TR_Count_7_CPU, VOICE_TR_Count_8_CPU, VOICE_TR_Count_9_CPU,
    VOICE_TR_Count_10_CPU};

//! By EVoice. The first four have no volume for the controller, so both sounds
//! of the pair play on the TV
static const u32 VOICE_SE[6] = {
    VOICE_TR_Round1, VOICE_TR_Round2, VOICE_TR_FinalRound, VOICE_TR_Fight,
    VOICE_TR_KO, VOICE_TR_Down_CTSP};
static const u32 VOICE_SE_TV[6] = {
    VOICE_TR_Round1_TVSP, VOICE_TR_Round2_TVSP, VOICE_TR_FinalRound_TVSP,
    VOICE_TR_Fight_TVSP, VOICE_TR_KO_TVSP, VOICE_TR_Down_TVSP};

//! By ESwingSe. The second set is for the trainings
static const u32 SWING_SE[2][5] = {
    {SE_TR_punch_jab, SE_TR_punch_straight, SE_TR_punch_hook,
     SE_TR_punch_upper, SE_TR_punch_homing_CTSP},
    {SE_TR_Training_punch_jab, SE_TR_Training_punch_straight,
     SE_TR_Training_punch_hook, SE_TR_Training_punch_upper,
     SE_TR_punch_homing_CTSP}};
static const u32 SWING_SE_TV[2][5] = {
    {SE_TR_punch_jab_TVSP, SE_TR_punch_straight_TVSP, SE_TR_punch_hook_TVSP,
     SE_TR_punch_upper_TVSP, SE_TR_punch_homing_TVSP},
    {SE_TR_Training_punch_jab_TVSP, SE_TR_Training_punch_straight_TVSP,
     SE_TR_Training_punch_hook_TVSP, SE_TR_Training_punch_upper_TVSP,
     SE_TR_punch_homing_TVSP}};

//! By EHitSe
static const u32 HIT_SE[11] = {
    SE_TR_HitPunchGuard, SE_TR_HitPunchSmall, SE_TR_HitPunchMid,
    SE_TR_HitPunchBig, SE_TR_HitPunchCounter, SE_TR_HitBody,
    SE_TR_Training_Sparring_open_mitt_punch,
    SE_TR_Training_Sparring_close_mitt_punch,
    SE_TR_Training_Sparring_trainer_hit_punch,
    SE_TR_Training_SandBag_punch_sandbag,
    SE_TR_Training_SandBag_futtobu_sandbag};
static const u32 HIT_SE_TV[11] = {
    SE_TR_HitPunchGuard_TVSP, SE_TR_HitPunchSmall_TVSP,
    SE_TR_HitPunchMid_TVSP, SE_TR_HitPunchBig_TVSP,
    SE_TR_HitPunchCounter_TVSP, SE_TR_HitBody_TVSP,
    SE_TR_Training_Sparring_open_mitt_punch_TVSP,
    SE_TR_Training_Sparring_close_mitt_punch_TVSP,
    SE_TR_Training_Sparring_trainer_hit_punch_TVSP,
    SE_TR_Training_SandBag_punch_sandbag_TVSP,
    SE_TR_Training_SandBag_futtobu_sandbag_TVSP};

//! Noise of the audience
static const u32 CHEER_HOLD_SE[3] = {SE_LV_Kansei, SE_LV_Kansei2,
                                     SE_LV_Kansei3};
//! The same, but quieter
static const u32 CHEER_HOLD_SE_SMALL[3] = {
    SE_LV_Kansei_small, SE_LV_Kansei2_small, SE_LV_Kansei3_small};
//! By ECheer
static const u32 CHEER_SE[9] = {
    SE_TR_KanseiHit, SE_TR_KanseiHitMid, SE_TR_Kansei_Yaji,
    SE_TR_Kansei_Daikansei, SE_TR_Kansei_KnockoutDaikansei,
    SE_TR_Kansei_RoundFinish, SE_TR_Kansei_MatchFinish, SE_TR_Kansei_Down,
    SE_TR_Kansei_DownFukkatsu};

//! By ERingSe
static const u32 RING_SE[9] = {
    SE_TR_DamageMeter_L, SE_TR_DamageMeter_R, SE_TR_DamageMeter_C,
    SE_TR_DamageMeter_L_Me, SE_TR_DamageMeter_R_Me, SE_TR_DamageMeter_C_Me,
    SE_TR_DamageMeter_Recover_L, SE_TR_DamageMeter_Recover_R,
    SE_TR_DamageMeter_Recover_C};

static const u32 BGM[RPBoxSound::EBgm_Max] = {
    BGM_GameResultDisp, BGM_GameResultDisp, BGM_GameSetReplay,
    BGM_Training_Sandbag, BGM_Training_Tamayoke, BGM_Training_Mituchi, 0,
    Fanfare_VS, Fanfare_Round, Fanfare_Judgment};

static const u32 REMOTE_FLAGS[4] = {
    RPSndObject::FLAG_REMOTE_1, RPSndObject::FLAG_REMOTE_2,
    RPSndObject::FLAG_REMOTE_3, RPSndObject::FLAG_REMOTE_4};

//! By EGong
static const u32 GONG_SE[2] = {SE_TR_Gong1Shot, SE_TR_GongKO};

/**
 * @brief Gets the flag of the controller of a boxer, or 0 for the CPU
 */
static inline u32 GetRemoteFlag(u8 boxer) {
    s8 channel = RPBoxScene::GetInstance()
                     ->GetObjManager()
                     ->GetBoxer(boxer)
                     ->mpCtrl->GetChannel();
    if (channel >= 0) {
        return REMOTE_FLAGS[channel];
    }
    return 0;
}

/**
 * @brief Tests whether two players share a split screen
 */
static inline BOOL IsHalf() {
    return RPBoxScene::GetInstance()->GetCameraChanger()->GetSplit() ==
           RPBoxCameraChanger::ESplit_Half;
}

/**
 * @brief Gets the side of the split screen that belongs to a boxer
 */
static inline int GetSide(int boxer) {
    return boxer == 0 ? RPBoxSoundActor::ESide_Left
                      : RPBoxSoundActor::ESide_Right;
}

/**
 * @brief Sets the controller that plays the next sounds of a boxer
 */
inline void RPBoxSound::SetRemote(u8 boxer) {
    u32 flag = GetRemoteFlag(boxer);
    mBoxers[boxer].pActor->setRemoteFlag(flag);
    mBoxers[boxer].pActor2D->mRemoteFlag = flag;
}

/**
 * @brief Sets the controller that plays the next sounds of an arm
 */
inline void RPBoxSound::SetArmRemote(int boxer, u8 arm) {
    u32 flag = GetRemoteFlag(boxer);
    mBoxers[boxer].pArmActors[arm]->setRemoteFlag(flag);
    mBoxers[boxer].pActor2D->mRemoteFlag = flag;
}

void RPBoxSound::Exit() {
    RPSndAudioMgr::GetInstance()->changeScene();
}

/**
 * @brief Fades out the cheer for a knockout
 */
void RPBoxSound::StopCheer() {
    mpActor->StopAll(SE_TR_Kansei_KnockoutDaikansei);
}

/**
 * @brief Stops EBgm_Tutorial
 *
 * @param frames Fade out length
 */
void RPBoxSound::StopWaveBgm(int frames) {
    RPSndAudioMgr::GetInstance()->stopWaveSound(frames);
}

/**
 * @brief Stops the music that plays as a stream
 * @details This is the music of PlayBgm up to EBgm_Mitt and the one of the
 * trainings.
 *
 * @param frames Fade out length
 */
void RPBoxSound::StopStreamBgm(int frames) {
    RPSndAudioMgr::GetInstance()->stopStream(frames);
}

/**
 * @brief Plays music or a fanfare
 *
 * @param bgm See EBgm
 */
void RPBoxSound::PlayBgm(int bgm) {
    if (bgm == EBgm_Tutorial) {
        RPSndAudioMgr::GetInstance()->startWaveSound("Bgm_Tutorial");
    } else if (bgm <= EBgm_Mitt) {
        RPSndAudioMgr::GetInstance()->playStreamOnce(BGM[bgm]);
    } else {
        RPSndAudioMgr::GetInstance()->playWaveSound(BGM[bgm]);
    }
}

/**
 * @brief Holds the noise of the gym, unless a training has ended
 */
void RPBoxSound::HoldGym() {
    if (RPBoxScene::GetInstance()->GetMain()->mState.GetState() ==
        RPBoxMain::ETrainingState_End) {
        return;
    }
    mpActor->Hold(SE_LV_TrainingEnv);
}

void RPBoxSound::PlayRingSe(int se) {
    RPSndAudioMgr::GetInstance()->playSystemSe(RING_SE[se]);
}

/**
 * @brief Plays one of the reactions of the audience
 *
 * @param se See ECheer. The ones from ECheer_RoundEnd on do not change in slow
 * motion.
 */
void RPBoxSound::PlayCheer(int se) {
    if (se < ECheer_RoundEnd) {
        mpActor->Start(CHEER_SE[se]);
    } else {
        RPSndAudioMgr::GetInstance()->playSystemSe(CHEER_SE[se]);
    }
}

/**
 * @brief Holds the noise of the audience, quieter behind the result screens
 *
 * @param se Which of the three noises
 * @param rate Excitement (0 to 1)
 */
void RPBoxSound::HoldCheer(u8 se, f32 rate) {
    if (RPBoxScene::GetInstance()->GetCameraChanger()->GetState() !=
        RPBoxCameraChanger::EState_ResultScreen) {
        mpActor->HoldCheer(CHEER_HOLD_SE[se], rate);
    } else {
        mpActor->HoldCheer(CHEER_HOLD_SE_SMALL[se], rate);
    }
}

/**
 * @brief Plays a footstep of a boxer
 *
 * @param boxer Boxer
 * @param type 0 for the ring, 1 for the gym
 * @param rate Strength (0 to 1)
 */
void RPBoxSound::PlayStep(int boxer, int type, f32 rate) {
    if (mMode == EMode_NoBoxer) {
        return;
    }

    if (!IsHalf()) {
        mBoxers[boxer].pActor->PlayStep(type, rate);
    } else {
        mBoxers[boxer].pActor2D->PlayStep(GetSide(boxer), type, rate);
    }
}

/**
 * @brief Plays a sound of a punch that hits
 *
 * @param boxer Boxer who punches
 * @param arm Arm of the punch
 * @param se See EHitSe
 * @param rate Strength (0 to 1)
 */
void RPBoxSound::PlayHit(int boxer, u8 arm, int se, f32 rate) {
    if (mMode != EMode_Normal) {
        return;
    }

    SetArmRemote(boxer, arm);

    if (!IsHalf()) {
        mBoxers[boxer].pArmActors[arm]->StartPitch(HIT_SE[se], rate);
        mBoxers[boxer].pArmActors[arm]->StartPitch(HIT_SE_TV[se], rate);
    } else {
        // On the side of the opponent
        mBoxers[boxer].pActor2D->StartPitch(HIT_SE[se], rate,
                                            GetSide(1 - boxer));
        mBoxers[boxer].pActor2D->StartPitch(HIT_SE_TV[se], rate,
                                            GetSide(1 - boxer));
    }
}

/**
 * @brief Holds a sound of a moving arm
 *
 * @param boxer Boxer
 * @param arm Arm
 * @param se See ESwingSe
 * @param type Whether to use the sounds of the trainings
 * @param rate Strength (0 to 1)
 */
void RPBoxSound::HoldSwing(int boxer, u8 arm, int se, bool type, f32 rate) {
    if (mMode != EMode_Normal) {
        return;
    }

    SetArmRemote(boxer, arm);

    if (!IsHalf()) {
        mBoxers[boxer].pArmActors[arm]->HoldPitch(SWING_SE[type ? 1 : 0][se],
                                                  rate);
        mBoxers[boxer].pArmActors[arm]->HoldPitch(
            SWING_SE_TV[type ? 1 : 0][se], rate);
    } else {
        mBoxers[boxer].pActor2D->HoldPitch(SWING_SE[type ? 1 : 0][se], rate,
                                           GetSide(boxer));
        mBoxers[boxer].pActor2D->HoldPitch(SWING_SE_TV[type ? 1 : 0][se],
                                           rate, GetSide(boxer));
    }
}

void RPBoxSound::PlayGong(int se) {
    RPSndAudioMgr::GetInstance()->playSystemSe(GONG_SE[se]);
}

/**
 * @brief Plays a voice of the announcer
 *
 * @param se See EVoice
 * @param players Boxers whose controllers play EVoice_KnockOut and EVoice_Down,
 * one bit each. Without such a controller another voice plays on the TV. The
 * other voices do not use it.
 */
void RPBoxSound::PlayVoice(int se, int players) {
    if (se == EVoice_KnockOut || se == EVoice_Down) {
        u32 flag = 0;
        if (players & 1) {
            flag = GetRemoteFlag(0);
        }
        if (players & 2) {
            flag |= GetRemoteFlag(1);
        }

        if (flag != 0) {
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(VOICE_SE[se],
                                                                  flag);
            RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
                VOICE_SE_TV[se], flag);
        } else {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                se == EVoice_KnockOut
                    ? static_cast<unsigned int>(VOICE_TR_KO_CPU)
                    : static_cast<unsigned int>(VOICE_TR_Down_CPU));
        }
    } else {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            VOICE_SE[se], RPSndObject::FLAG_REMOTE_ALL);
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            VOICE_SE_TV[se], RPSndObject::FLAG_REMOTE_ALL);
    }
}

/**
 * @brief Plays the voice that counts for a boxer on the floor
 *
 * @param count Number to say, minus one
 * @param players Boxers whose controllers play the voice, one bit each. Without
 * such a controller another voice plays on the TV.
 */
void RPBoxSound::PlayCount(u8 count, int players) {
    u32 flag = 0;
    if (players & 1) {
        flag = GetRemoteFlag(0);
    }
    if (players & 2) {
        flag |= GetRemoteFlag(1);
    }

    if (flag != 0) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(COUNT_SE[count],
                                                              flag);
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            COUNT_SE_TV[count], flag);
    } else {
        RPSndAudioMgr::GetInstance()->playSystemSe(COUNT_SE_CPU[count]);
    }
}

/**
 * @brief Plays a sound whose volume depends on a rate
 *
 * @param se See ERateSe
 * @param boxer Boxer, only for ERateSe_BodyMove. The other sounds come from the
 * first boxer.
 * @param rate Strength (0 to 1)
 */
void RPBoxSound::PlayRateSe(int se, int boxer, f32 rate) {
    if (se == ERateSe_BodyMove) {
        if (mMode != EMode_Normal) {
            return;
        }

        RPBoxMain::EMode mode = RPBoxScene::GetInstance()->GetMain()->GetMode();
        if (mode == RPBoxMain::EMode_Mitt || mode == RPBoxMain::EMode_Ball ||
            mode == RPBoxMain::EMode_Sandbag) {
            return;
        }

        SetRemote(boxer);

        if (!IsHalf()) {
            mBoxers[boxer].pActor->Hold(RATE_SE[se], rate);
            mBoxers[boxer].pActor->Hold(RATE_SE_TV[se], rate);
        } else {
            mBoxers[boxer].pActor2D->Hold(RATE_SE[se], rate, GetSide(boxer));
            mBoxers[boxer].pActor2D->Hold(RATE_SE_TV[se], rate,
                                          GetSide(boxer));
        }
    } else {
        SetRemote(0);
        mBoxers[0].pActor->StartVolume(RATE_SE[se], rate);

        if (se != ERateSe_BallThrow) {
            SetRemote(0);
            mBoxers[0].pActor->StartVolume(RATE_SE_TV[se], rate);
        }
    }
}

void RPBoxSound::PlaySe(int se) {
    RPSndAudioMgr::GetInstance()->playSystemSe(SE[se]);
}

/**
 * @brief Plays a sound of a boxer or of a training
 * @details The sounds after EGroupSe_Fall play in every mode, from the first
 * boxer.
 *
 * @param group See EGroupSe
 * @param boxer Boxer, only for the sounds up to EGroupSe_Fall
 */
void RPBoxSound::PlayGroupSe(int group, int boxer) {
    if (group > EGroupSe_Fall) {
        SetRemote(0);
        mBoxers[0].pActor->Start(GROUP_SE[group]);
    // The group is never above EGroupSe_Fall here, so the two other tests on it
    // have no effect
    } else if (mMode != EMode_NoBoxer ||
               (mMode == EMode_NoBoxer && group > EGroupSe_SandbagDown &&
                group < EGroupSe_SandbagWall)) {
        SetRemote(boxer);

        if (!IsHalf()) {
            mBoxers[boxer].pActor->Start(GROUP_SE[group]);
        } else {
            mBoxers[boxer].pActor2D->Start(GROUP_SE[group], GetSide(boxer));
        }

        if (group < EGroupSe_TrainerHit) {
            SetRemote(boxer);

            if (!IsHalf()) {
                mBoxers[boxer].pActor->Start(GROUP_SE_TV[group]);
            } else {
                mBoxers[boxer].pActor2D->Start(GROUP_SE_TV[group],
                                               GetSide(boxer));
            }
        }
    }
}

/**
 * @brief Updates the slow motion of the sounds, the places of the boxers and
 * the listener, which is the main camera
 */
void RPBoxSound::Calc() {
    RPBoxSound3DActor::SetSlowOff();
    mpActor->SetSlowOff();
    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pActor2D->SetSlowOff();
    }

    if (RPBoxScene::GetInstance()->GetDirector()->mStatus &
        RPBoxDirector::EStatus_SlowSound) {
        RPBoxSound3DActor::SetSlowOn();
        mpActor->SetSlowOn();
        for (int i = 0; i < BOXER_MAX; i++) {
            mBoxers[i].pActor2D->SetSlowOn();
        }
    }

    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pActor->set3DPosition(mBoxers[i].pos);
        for (int j = 0; j < 2; j++) {
            mBoxers[i].pArmActors[j]->set3DPosition(mBoxers[i].armPos[j]);
        }
    }

    const nw4r::math::MTX34& rMtx = RPGrpRenderer::GetCurrent()
                                        ->GetView(RPBoxScene::EView_Main)
                                        ->GetEnableCamera()
                                        ->GetViewMtx();
    RPSndAudioMgr* pMgr = RPSndAudioMgr::GetInstance();
    pMgr->updateListenerMatrix(0, rMtx);
}

/**
 * @brief Moves the boxers to the center and turns all sounds on
 */
void RPBoxSound::Reset() {
    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pos = RPUtlDohMath::VEC3_ZERO;
        for (int j = 0; j < 2; j++) {
            mBoxers[i].armPos[j] = RPUtlDohMath::VEC3_ZERO;
        }
    }
    mMode = EMode_Normal;
}

/**
 * @brief Loads the sound archive and creates the actors
 */
void RPBoxSound::LoadResource() {
    RPSndAudioMgr::GetInstance()->attachArchive("rp_Box_sound.brsar", false);
    RPSndAudioMgr::GetInstance()->loadGroup(0u);

    for (int i = 0; i < BOXER_MAX; i++) {
        mBoxers[i].pActor = new RPBoxSound3DActor();
        mBoxers[i].pos = RPUtlDohMath::VEC3_ZERO;
        for (int j = 0; j < 2; j++) {
            mBoxers[i].pArmActors[j] = new RPBoxSound3DActor();
            mBoxers[i].armPos[j] = RPUtlDohMath::VEC3_ZERO;
        }
        mBoxers[i].pActor2D = new RPBoxSoundActor();
    }

    mpActor = new RPBoxSoundActor();
}

/**
 * @brief Constructor
 */
RPBoxSound::RPBoxSound() : mpFxSetter(NULL), mpActor(NULL) {
    RPSndAudioMgr::GetInstance()->configureMiniGame(1);
    mpFxSetter = new RPBoxFxSetter();
    mpFxSetter->Apply(0);
}

/**
 * @brief Sets the reverb that fits the output mode
 */
static inline void
SetReverb(RPSndAudioMgr* pMgr, nw4r::snd::AuxBus bus,
          const nw4r::snd::FxReverbHi::ReverbHiParam* pParam) {
    if (nw4r::snd::detail::AxManager::GetInstance().GetOutputMode() ==
        nw4r::snd::OUTPUT_MODE_DPL2) {
        pMgr->setFxReverbHiDpl2(
            bus,
            reinterpret_cast<
                const nw4r::snd::FxReverbHiDpl2::ReverbHiDpl2Param*>(pParam));
    } else {
        pMgr->setFxReverbHi(bus, pParam);
    }
}

/**
 * @brief Sets the range of the 3D sounds and the reverb
 *
 * @param type Only 0 does something
 */
void RPBoxFxSetter::Apply(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 3500.0f;
        param.maxVolumeDistance = 500.0f;
        param.unitDistance = 2000.0f;
        mpAudioMgr->setParam3D(&param);

        nw4r::snd::FxReverbHi::ReverbHiParam reverb;
        reverb.preDelayTime = 0.02f;
        reverb.fusedTime = 2.2f;
        reverb.coloration = 0.6f;
        reverb.damping = 0.4f;
        reverb.crossTalk = 0.1f;
        reverb.outGain = 0.5f;
        SetReverb(RPSndAudioMgr::GetInstance(), nw4r::snd::AUX_A, &reverb);
        break;
    }
    }
}
