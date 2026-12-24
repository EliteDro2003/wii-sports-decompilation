#include <Pack/RPSports/RPGolScene/RPGolAvatar.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx2.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.h>

#include <egg/math.h>
#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// Limits a value to a range. Defined in RPGolTree.cpp.
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

//! Animations of the body: swing and wait with a club, then with a putter
static const char* sAnmNames[] = {
    "glf_w_swing_h_R", "glf_w_swing_m_R", "glf_w_swing_l_R", "glf_w_wait_h_R",
    "glf_w_wait_m_R",  "glf_w_wait_l_R",  "glf_p_swing_h",   "glf_p_swing_m",
    "glf_p_swing_l",   "glf_p_wait_h_R",  "glf_p_wait_m_R",  "glf_p_wait_l_R",
};

u16 RPGolAvatar::sWristL;
u16 RPGolAvatar::sAnkleL;
u16 RPGolAvatar::sAnkleR;

RPGolAvatar::RPGolAvatar(const RPSysKokeshiGenInfo* pGenInfo)
    : RPSysKokeshi(pGenInfo) {
    mpBody = new RPGolModel();
    mpHead = new RPGolModel();
    mpHand = new RPGolModel();
    mpFaceChanger = new RPSportsFaceChanger();
}

/**
 * @brief Creates the models of the Mii, and loads the golf animations
 */
void RPGolAvatar::LoadModel() {
    RPSysKokeshiOverloadInfo info;
    info.SetClothesType(5);
    LoadResource(&info);
    ApplyLightTexture(0);

    mpBody->SetModel(GetBodyModel(), "avatar_body");
    mpHead->SetModel(GetHeadModel(), "avatar_head");
    mpHand->SetModel(GetLeftHandModel(), "avatar_hand");

    mpBody->GetModel()->CreateBoundingInfo(1);
    mpHead->GetModel()->CreateBoundingInfo(1);
    mpHand->GetModel()->CreateBoundingInfo(1);

    mpFaceChanger->SetModel(mpHead->GetModel());

    RPGrpHandle handle = RPGolResourceManager::createModel(
        "G3D/glf_avatar.brres", RPGolResourceManager::EArchive_GameCommon);

    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, ARRAY_SIZE(sAnmNames));
    for (u16 i = 0; i < ARRAY_SIZE(sAnmNames); i++) {
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, i, handle,
                                sAnmNames[i]);
        pAnm->Start(RPGrpModelAnm::Anm_Chr, i);
        if (i <= 2 || (i >= 6 && i <= 8)) {
            // The swing sets the frame
            pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, i, 0.0f);
        } else {
            pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, i, 1.0f);
        }
    }

    RPGrpModel* pModel = mpBody->GetModel();
    pModel->SetCallback(this);
    sWristL = pModel->GetJointIndex("wrist_l");
    sAnkleL = pModel->GetJointIndex("ankle_l");
    sAnkleR = pModel->GetJointIndex("ankle_r");
}

inline void RPGolAvatar::SetDrawGroup(int group) {
    mpBody->GetModel()->SetDrawGroup(group);
    mpHead->GetModel()->SetDrawGroup(group);
    mpHand->GetModel()->SetDrawGroup(group);
    RPGolClubManager::GetInstance()->SetDrawGroup(group);
}

/**
 * @brief Updates the pose, and makes the player translucent in the way of the
 * camera
 *
 * @param rPose Orientation and position of the body
 * @param fade Whether to make the player translucent at any distance, in a view
 * that follows the ball
 */
void RPGolAvatar::Calc(const RPGolPose& rPose, BOOL fade) {
    mpFaceChanger->Calc();

    mpBody->SetTransform(rPose.dir, rPose.pos);
    mpBody->UpdateFrame();

    // Group 1 is drawn with the alpha of RPGolDrawManager
    SetDrawGroup(2);

    if (RPGolCameraManager::IsFollowing() &&
        !RPGolCameraManager::IsPlayerView()) {
        if (fade) {
            RPGolDrawManager::GetInstance()->LimitAlpha(128);
            SetDrawGroup(1);
        }

        // Fade out between a distance of 30 and 15 units
        f32 distSq =
            RPGolCameraManager::GetInstance()->GetCurrent()->GetViewDistSqXZ(
                rPose.pos);
        if (distSq < 900.0f) {
            f32 alpha =
                RPGolTreeClamp(RPGolUtlInline::Map(8.0f, 255.0f, 15.0f, 30.0f,
                                                   nw4r::math::FSqrt(distSq)),
                               8.0f, 255.0f);
            RPGolDrawManager::GetInstance()->LimitAlpha(alpha);
            SetDrawGroup(1);
        }
    }
}

/**
 * @brief Starts the sound of the step to the ball
 */
void RPGolAvatar::StartReadySe() {
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        static_cast<unsigned int>(SE_TR_StepFront),
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        static_cast<unsigned int>(SE_TR_StepFront_TVSP),
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
}

/**
 * @brief Starts the sound of the step back from the ball
 */
void RPGolAvatar::StartUnreadySe() {
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        static_cast<unsigned int>(SE_TR_StepBack),
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        static_cast<unsigned int>(SE_TR_StepBack_TVSP),
        1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
}

/**
 * @brief Places a model, and updates its shadow
 */
static inline void UpdateModel(RPGolModel* pModel,
                               const nw4r::math::MTX34& rMtx) {
    pModel->SetMtx(rMtx);
    pModel->UpdateMtx();
    RPGolFieldManager::AddShadowModel(RPGolFieldManager::EShadow_Player,
                                      pModel->GetModel(), FALSE);
    pModel->Calc();
}

/**
 * @brief Updates the models, and places the head, the hand and the club
 *
 * @param pClub Model of the club
 * @param mirror Whether the body is mirrored (left-handed player). This negates
 * an axis of each joint matrix, to place the other models
 */
void RPGolAvatar::CalcModel(RPGolModel* pClub, BOOL mirror) {
    mpBody->UpdateMtx();
    RPGolFieldManager::AddShadowModel(RPGolFieldManager::EShadow_Player,
                                      mpBody->GetModel(), FALSE);
    mpBody->Calc();

    EGG::Matrix34f mtx;
    GetHeadJointMtx(&mtx);
    if (mirror) {
        mtx._02 = -mtx._02;
        mtx._12 = -mtx._12;
        mtx._22 = -mtx._22;
    }
    UpdateModel(mpHead, mtx);

    GetLeftHandJointMtx(&mtx);
    if (mirror) {
        mtx._00 = -mtx._00;
        mtx._10 = -mtx._10;
        mtx._20 = -mtx._20;
    }
    UpdateModel(mpHand, mtx);

    if (mirror) {
        mtx._00 = -mtx._00;
        mtx._10 = -mtx._10;
        mtx._20 = -mtx._20;
        mtx._02 = -mtx._02;
        mtx._12 = -mtx._12;
        mtx._22 = -mtx._22;
    }
    UpdateModel(pClub, mtx);

    // The sound of the club comes from a point 10 units along its Y axis
    nw4r::math::VEC3 head(0.0f, 10.0f, 0.0f);
    nw4r::math::VEC3TransformCoord(&head, &mtx, &head);
    RPGolClubManager::GetInstance()->SetSoundPosition(head);
}

void RPGolAvatar::SetFootMtx(const nw4r::math::MTX34& rMtx) {
    mFootMtx = rMtx;
}

/**
 * @brief Turns both feet by the rotation of SetFootMtx
 */
void RPGolAvatar::EditWorldMtx(RPGrpModel* pModel) {
    RPGolUtlMtx2::Rotate(mFootMtx, pModel->ReferWorldMtx(sAnkleL));
    RPGolUtlMtx2::Rotate(mFootMtx, pModel->ReferWorldMtx(sAnkleR));
}

/**
 * @brief Gets the index of the first animation for the current club
 */
inline int RPGolAvatar::GetAnmOffset() {
    return RPGolClubManager::GetInstance()->GetClubType() ==
                   RPGolClubManager::EClub_PT
               ? EBlend_Max
               : 0;
}

/**
 * @brief Sets the frame of the swing animations for the current club
 */
void RPGolAvatar::SetSwingFrame(f32 frame) {
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    int offset = GetAnmOffset();
    pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, offset, frame);
    pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, offset + 1, frame);
    pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, offset + 2, frame);
}

/**
 * @brief Sets the weight of the animation in a slot, and removes it at zero
 */
inline void RPGolAvatar::SetBlend(int slot, f32 weight) {
    int offset = GetAnmOffset();
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    if (weight <= 0.0f) {
        pAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, slot, 0);
    } else {
        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, slot, offset + slot);
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, slot, weight, 0);
    }
}

/**
 * @brief Blends the animations for a high, middle and low posture
 * @details mStanceRate gives the share of the wait animations.
 */
void RPGolAvatar::SetBlendWeight(f32 high, f32 middle, f32 low) {
    f32 wait = mStanceRate;
    f32 swing = 1.0f - wait;
    SetBlend(EBlend_SwingH, high * swing);
    SetBlend(EBlend_SwingM, middle * swing);
    SetBlend(EBlend_SwingL, low * swing);
    SetBlend(EBlend_WaitH, high * wait);
    SetBlend(EBlend_WaitM, middle * wait);
    SetBlend(EBlend_WaitL, low * wait);
}

void RPGolAvatar::ResetBlend() {
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    for (u32 i = 0; i < EBlend_Max; i++) {
        pAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, i, 0);
    }
}

void RPGolAvatar::SetReverseCulling(BOOL reverse) {
    mpBody->SetReverseCulling(reverse);
    mpHand->SetReverseCulling(reverse);
}
