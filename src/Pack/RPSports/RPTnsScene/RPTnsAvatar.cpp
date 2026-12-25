#include <Pack/RPSports/RPTnsScene/RPTnsAvatar.h>

#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRacket.h>
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>
#include <Pack/RPUtility.h>

#include <cmath>

//! Position of the racket in the space of the hand
static const nw4r::math::VEC3 sRacketOffset(0.875f, 0.0f, 0.25f);
//! Points for the ground check, in the space of their joints
static const nw4r::math::VEC3 sRootOffset(0.0f, 0.0f, 0.0f);
static const nw4r::math::VEC3 sChestOffset(0.0f, 0.0f, 0.0f);

//! Animation resource
static const char* sAnmFileName = "G3D/tns_avatar_anim.brres";

//! Names of the animations (RPTnsAvatar::EAnm)
static const char* sAnmNames[RPTnsAvatar::EAnm_Max] = {
    "tns_waitR",     "tns_wait2R",    "tns_wait2L",    "tns_walkR",
    "tns_walk_r_R",  "tns_walkL",     "tns_walk_r_L",  "tns_wait_tR",
    "tns_wait2R",    "tns_wait2L",    "tns_walk_tR",   "tns_walk_r_tR",
    "tns_walk_tL",   "tns_walk_r_tL", "tns_forehandR", "tns_fore_spR",
    "tns_backhandL", "tns_back_spL",  "tns_tossR",     "tns_toss_waitR",
    "tns_serveR",    "tns_serve2R",
};

//! Frame modes of the animations
static const int sAnmModes[RPTnsAvatar::EAnm_Max] = {
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Loop, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Once, RPTnsFrameCtrl::EMode_Once,
    RPTnsFrameCtrl::EMode_Once, RPTnsFrameCtrl::EMode_Once,
    RPTnsFrameCtrl::EMode_Once, RPTnsFrameCtrl::EMode_Loop,
    RPTnsFrameCtrl::EMode_Once, RPTnsFrameCtrl::EMode_Once,
};

//! Frames of the walk animations where a foot touches the ground
static const f32 sStepFrames[2] = {5.5f, 25.0f};

//! Color of a shade
static const u8 SHADE_R = 70;
static const u8 SHADE_G = 70;
static const u8 SHADE_B = 90;

//! At this stamina (RPTnsPlayerMoveBase::mStamina) and below, waiting and
//! walking only use the tired animations
static const f32 TIRED_STAMINA = 0.4f;
//! Smallest RPTnsPlayerMoveBase::mSwingDistRate for the swings at a ball far
//! away
static const f32 FAR_SWING_RATE = 0.4f;

//! Largest angles of the head (degrees)
static const f32 HEAD_PITCH_MAX = 60.0f;
static const f32 HEAD_YAW_MAX = 90.0f;
//! Part of the way to the target angles that the head turns per frame
static const f32 HEAD_RATE = 0.1f;


static inline void SetVec(nw4r::math::VEC3* pOut,
                          const nw4r::math::VEC3& rVec) {
    pOut->x = rVec.x;
    pOut->y = rVec.y;
    pOut->z = rVec.z;
}

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }
    return x;
}

/**
 * @brief Gets the position of a value between two others, from 0 to 1
 */
static inline f32 GetRatio(f32 x, f32 min, f32 max) {
    return Clamp((x - min) / (max - min), 0.0f, 1.0f);
}

/**
 * @brief Gets the speed over the court, without the height
 */
static inline f32 GetSpeed(const nw4r::math::VEC3* pVec) {
    return nw4r::math::FSqrt(pVec->x * pVec->x + pVec->z * pVec->z);
}

static inline f32 Dot(const nw4r::math::VEC3& rA, const nw4r::math::VEC3& rB) {
    return rA.x * rB.x + rA.y * rB.y + rA.z * rB.z;
}

static inline f32 RadToDeg(f32 rad) {
    return rad * RPUtlDirMath::RAD_TO_DEG;
}

/**
 * @brief Starts an animation that only moves when its frame is set
 */
static inline void StartAnm(RPGrpModelAnm* pAnm, u16 anm,
                            RPTnsFrameCtrl& rFrame) {
    pAnm->Start(RPGrpModelAnm::Anm_Chr, anm, 0.0f);
    pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, anm, 0.0f);
    f32 frame = rFrame.mFrame;
    pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, anm, frame);
}

/**
 * @brief Gives every material of a model the color of a shade
 */
static inline void SetDarkColor(RPGrpModel* pModel) {
    int i = pModel->GetMaterialNum() - 1;
    do {
        RPGrpModelMaterial* pMaterial = pModel->GetMaterials()[i];
        pMaterial->GetMatTevColor()->SetTevColorAlpha(
            RPGrpModelMaterial::ETevColor_Reg0, 0);
        pMaterial->GetMatTevColor()->SetTevColor(
            RPGrpModelMaterial::ETevColor_Reg0, SHADE_R, SHADE_G, SHADE_B);
        pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResMatTev);
    } while (--i >= 0);
}

/**
 * @brief Destructor
 */
RPTnsAvatar::~RPTnsAvatar() {}

/**
 * @brief Constructor
 *
 * @param pInfo Mii of the avatar, or NULL for a shade
 * @param pData Data of the player
 */
RPTnsAvatar::RPTnsAvatar(const RPSysKokeshiGenInfo* pInfo,
                         RPTnsPlayerData* pData) {
    mpKokeshi = NULL;
    if (pInfo != NULL) {
        mpKokeshi = new RPSysKokeshi(pInfo);
    }

    mpHead = new RPUtlModel();
    mpBody = new RPUtlModel();
    mpHand = new RPUtlModel();
    mpData = pData;
    mpFaceChanger = NULL;
    mRacketJoint = 0;
    mHeadJoint = 0;
    mRate = 1.0f;
    mIsDark = FALSE;
}

/**
 * @brief Sets the models
 *
 * @details LoadResource does this for an avatar with a Mii. A shade gets its
 * models from RPTnsMiiManager.
 *
 * @param pHead Head
 * @param pBody Body
 * @param pHand Hand that holds the racket
 */
void RPTnsAvatar::SetModel(RPGrpModel* pHead, RPGrpModel* pBody,
                           RPGrpModel* pHand) {
    mpHead->SetModel(pHead);
    mpBody->SetModel(pBody);
    mpHand->SetModel(pHand);
}

/**
 * @brief Loads the models, the animations and the effects
 *
 * @details mpPlayer must be set before. The first avatar of a player also
 * creates the replay records, which all its avatars share.
 *
 * @param pInfo Options for the Mii, not used without a Mii
 */
void RPTnsAvatar::LoadResource(const RPSysKokeshiOverloadInfo* pInfo) {
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();
    RPUtlGameResourceMgr* pGameResMgr = RPUtlGameResourceMgr::instance();

    if (mpKokeshi != NULL) {
        mpKokeshi->LoadResource(pInfo);
        SetModel(mpKokeshi->GetHeadModel(), mpKokeshi->GetBodyModel(),
                 mpKokeshi->GetLeftHandModel());
        mpKokeshi->ApplyLightTexture(0);
    }

    mpHead->GetModel()->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    mpBody->GetModel()->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    mpHand->GetModel()->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);

    mRacketJoint = mpBody->GetModel()->GetJointIndex("wrist_r");
    mHeadJoint = mpBody->GetModel()->GetJointIndex("head_set");

    RPGrpHandle handle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile,
        pGameResMgr->GetFile(sAnmFileName,
                             RPUtlGameResourceMgr::EArchive_GameCommon),
        0);

    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, EAnm_Max);

    int i = EAnm_Max - 1;
    do {
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, i, handle,
                                sAnmNames[i]);
    } while (--i >= 0);

    pAnm->SetEnableQuaternionBlend(true);

    if (mpPlayer->mpBodyRecord == NULL) {
        mpPlayer->CreateRecord(
            RPTnsMain::GetInstance()->GetReplay()->GetFrameNum(),
            mpBody->GetModel(), mpHead->GetModel());
    }

    mpBody->GetModel()->SetRecord(mpPlayer->mpBodyRecord);
    mpHead->GetModel()->SetRecord(mpPlayer->mpHeadRecord);

    const char* names[cSweatNum] = {"Tns_sweat01", "Tns_sweat02"};
    i = cSweatNum - 1;
    do {
        mpSweats[i] = new RPSysEffect(names[i], 0, 0);
    } while (--i >= 0);
}

/**
 * @brief Goes back to the wait motion and sets the points for the ground check
 */
void RPTnsAvatar::Reset() {
    mMotionTime = 0;
    mHeadPitch = 0.0f;
    mHeadYaw = 0.0f;
    mRacketBlend = 0.0f;
    mPrevFrame = -1.0f;

    int i = cBlendNum - 1;
    do {
        Blend& rBlend = mBlends[i];
        rBlend.anm = EAnm_WaitR;
        rBlend.mixAnm = EAnm_WaitR;
        rBlend.ratio = 1.0f;
        rBlend.weight = 1.0f;
        rBlend.speed = 1.0f;
    } while (--i >= 0);

    i = cGroundNum - 1;
    do {
        GroundPoint& rGround = mGrounds[i];
        SetVec(&rGround.pos, RPUtlDirMath::VEC3_ZERO);
        rGround.isGround = FALSE;
    } while (--i >= 0);

    mGrounds[0].height = 0.0f;
    SetVec(&mGrounds[0].offset, sRootOffset);
    mGrounds[0].joint = mpBody->GetModel()->GetJointIndex("skl_root");

    mGrounds[1].height = 3.0f;
    SetVec(&mGrounds[1].offset, sChestOffset);
    mGrounds[1].joint = mpBody->GetModel()->GetJointIndex("chest");

    SetMotion(EMotion_Wait, TRUE);
}

/**
 * @brief Updates the animation, the models, the racket and the effects
 */
void RPTnsAvatar::Calc() {
    if (mIsDark) {
        RPSysKokeshiManager::GetInstance()->SetMatTevColorEffect(
            mpHead->GetModel(), 0, SHADE_R, SHADE_G, SHADE_B);
        RPSysKokeshiManager::GetInstance()->SetMatTevColorEffect(
            mpBody->GetModel(), 0, SHADE_R, SHADE_G, SHADE_B);
        RPSysKokeshiManager::GetInstance()->SetMatTevColorEffect(
            mpHand->GetModel(), 0, SHADE_R, SHADE_G, SHADE_B);

        SetDarkColor(GetRacket()->mpColorModel->GetModel());
    }

    RPUtlModel* pBody = mpBody;
    pBody->SetDir(mDir);
    pBody->SetPos(mPos);

    CalcMotion();

    // Record the models, or take their pose from the record in a replay
    u16 recordFrame = RPTnsMain::GetInstance()->GetReplay()->GetEnd();
    f32 playFrame = RPTnsMain::GetInstance()->GetReplay()->GetFrame();
    switch (RPTnsMain::GetInstance()->GetReplay()->GetState()) {
    case RPUtlMotionRecorder::STATE_RECORD:
        mpBody->GetModel()->GetRecord()->SetRecord(recordFrame);
        mpHead->GetModel()->GetRecord()->SetRecord(recordFrame);
        GetRacket()->GetModel()->GetRecord()->SetRecord(recordFrame);
        break;
    case RPUtlMotionRecorder::STATE_PLAY:
        mpBody->GetModel()->GetRecord()->SetPlay(playFrame);
        mpHead->GetModel()->GetRecord()->SetPlay(playFrame);
        GetRacket()->GetModel()->GetRecord()->SetPlay(playFrame);
        break;
    case RPUtlMotionRecorder::STATE_STOP:
        break;
    }

    mpBody->Calc();

    // In a swing that hits a ball the racket leaves the hand of the animation.
    // After the swing it goes back over five frames
    if (mpPlayer->mpSwing->mState == RPTnsSwing::EState_None ||
        mpPlayer->mpSwing->mIsMiss) {
        mRacketBlend -= 0.2f;
        if (mRacketBlend < 0.0f) {
            mRacketBlend = 0.0f;
        }
    } else {
        mRacketBlend = 1.0f;
    }

    CalcRacket();

    // The racket stays outside of the ground and the net. The check starts at
    // the body
    GetRacket()->mIsColor = mIsDark;
    nw4r::math::VEC3 pos = pBody->GetPos();
    pos.y += 10.0f;
    GetRacket()->Calc(&pos);

    CalcHead();

    // The hand follows the racket
    const nw4r::math::MTX34* pRacketMtx =
        GetRacket()->GetModel()->GetWorldMtxPtr(0);
    RPUtlDirMath::FromMtx(mpHand->ReferPos(), mpHand->ReferDir(), *pRacketMtx);

    mpHead->Calc();
    mpHand->Calc();

    const nw4r::math::MTX34* pMtx =
        mpBody->GetModel()->GetScnObj()->GetMtxPtr(
            nw4r::g3d::ScnObj::MTX_LOCAL);
    mViewPos.x = pMtx->_03;
    mViewPos.y = pMtx->_13;
    mViewPos.z = pMtx->_23;

    if (mpFaceChanger != NULL) {
        mpFaceChanger->SetModel(mpHead->GetModel());
        mpFaceChanger->SetSpeed(1.0f);
        mpFaceChanger->Calc();
    }

    RPTnsReplay* pReplay = RPTnsMain::GetInstance()->GetReplay();
    if (pReplay->GetState() != RPUtlMotionRecorder::STATE_PLAY) {
        // Sweat of a tired player. There is more of it when the player walks
        f32 walk = GetRatio(GetSpeed(mpPlayer->GetVelocity()), -0.1f, 0.1f);
        f32 calm = GetRatio(mpPlayer->mpMove->mStamina, 0.4f, 0.6f);
        f32 sweat = (1.0f - calm) * walk;

        BOOL isSweat[cSweatNum];
        if (sweat >= 0.5f) {
            isSweat[0] = FALSE;
            isSweat[1] = TRUE;
        } else if (sweat > 0.0f) {
            isSweat[0] = TRUE;
            isSweat[1] = FALSE;
        } else {
            isSweat[0] = FALSE;
            isSweat[1] = FALSE;
        }

        if ((mpPlayer->mFlags & RPTnsPlayer::EFlag_Hide) ||
            mpPlayer->mState == RPTnsPlayer::EState_None) {
            isSweat[0] = isSweat[1] = FALSE;
        }

        int i = cSweatNum - 1;
        do {
            RPSysEffect* pEffect = mpSweats[i];
            if (isSweat[i]) {
                pEffect->create();
                pEffect->setMtx(*mpHead->GetModel()->GetScnObj()->GetMtxPtr(
                    nw4r::g3d::ScnObj::MTX_LOCAL));
                pEffect->update();
                pReplay->AddKey(RPTnsReplay::EKey_EffectStart,
                                *mpHead->GetModel()->GetScnObj()->GetMtxPtr(
                                    nw4r::g3d::ScnObj::MTX_LOCAL),
                                reinterpret_cast<u32>(pEffect));
            } else {
                pEffect->fade();
                pReplay->AddKey(RPTnsReplay::EKey_EffectFade, NULL,
                                reinterpret_cast<u32>(pEffect));
            }
        } while (--i >= 0);

        CalcGround();

        // Color of the racket: one for each player and one for the CPUs
        GetRacket()->GetModel()->GetModelAnm()->SetFrame(
            RPGrpModelAnm::Anm_TexPat, 0,
            mpPlayer->mpData->mChannel < 0 ? 4 : mpPlayer->mpData->mPlayer);
    }
}

void RPTnsAvatar::Entry() {
    mpBody->Entry();
    mpHead->Entry();
    mpHand->Entry();
    GetRacket()->Entry();
}

void RPTnsAvatar::OnToss() {
    SetMotion(EMotion_Toss, TRUE);
}

/**
 * @brief Starts the motion of a swing
 *
 * @param type Swing, RPTnsSwing::EState
 */
void RPTnsAvatar::OnSwing(int type) {
    switch (type) {
    case RPTnsSwing::EState_Forehand:
        SetMotion(EMotion_Forehand, TRUE);
        break;
    case RPTnsSwing::EState_Backhand:
        SetMotion(EMotion_Backhand, TRUE);
        break;
    case RPTnsSwing::EState_Serve:
        SetMotion(EMotion_Serve, TRUE);
        break;
    }
}

/**
 * @brief Takes the racket, the shadow, the replay records and the face changer
 * of the player
 */
void RPTnsAvatar::OnSetPlayer() {
    Reset();

    mpRacket = mpPlayer->mpRacket;
    // This also mirrors the body, for a left-handed player
    mpBody->GetModel()->SetReverseCulling(mpData->mHand != 0);

    RPGrpShadowTexture* pShadow = mpPlayer->mpShadow;
    pShadow->ResetList();
    pShadow->AddModel(mpHead->GetModel(), 1.0f);
    pShadow->AddModel(mpBody->GetModel(), 1.0f);
    pShadow->AddModel(mpHand->GetModel(), 1.0f);
    pShadow->AddModelUseMaterial(GetRacket()->mpShadowModel->GetModel(), 1.0f);

    mpBody->GetModel()->SetRecord(mpPlayer->mpBodyRecord);
    mpHead->GetModel()->SetRecord(mpPlayer->mpHeadRecord);

    // The first data belongs to the shade, which has no Mii
    if (mpPlayer->mDataIndex == 0) {
        mpFaceChanger = NULL;
    } else {
        mpFaceChanger = mpPlayer->mpFaceChanger;
    }
}

/**
 * @brief Places the head on the body and turns it slowly to the ball
 *
 * @details In a serve or with RPTnsPlayer::EFlag_FixHead the head only follows
 * the animation. With EFlag_HangHead, which the losers get at the end of a
 * match, it hangs down. Without a ball the player looks at the server, and the
 * server at the middle of the court.
 */
void RPTnsAvatar::CalcHead() {
    nw4r::math::MTX34 mtx;
    mpBody->GetModel()->GetWorldMtx(mHeadJoint, &mtx);

    RPUtlModel* pHeadDir;
    RPUtlModel* pHead = mpHead;
    pHead->ReferPos()->x = mtx._03;
    pHead->ReferPos()->y = mtx._13;
    pHead->ReferPos()->z = mtx._23;

    // The joint has its X axis up and its Y axis forward. The Z axis of the
    // mirrored body of a left-handed player points to the other side
    pHeadDir = mpHead;
    RPUtlDir dir;
    if (mpData->mHand != 0) {
        dir.y.x = mtx._00;
        dir.y.y = mtx._10;
        dir.y.z = mtx._20;
        dir.z.x = mtx._01;
        dir.z.y = mtx._11;
        dir.z.z = mtx._21;
        dir.x.x = -mtx._02;
        dir.x.y = -mtx._12;
        dir.x.z = -mtx._22;
    } else {
        dir.y.x = mtx._00;
        dir.y.y = mtx._10;
        dir.y.z = mtx._20;
        dir.z.x = mtx._01;
        dir.z.y = mtx._11;
        dir.z.z = mtx._21;
        dir.x.x = mtx._02;
        dir.x.y = mtx._12;
        dir.x.z = mtx._22;
    }

    if ((mpPlayer->mState == RPTnsPlayer::EState_Serve) |
        (mpPlayer->mFlags & RPTnsPlayer::EFlag_FixHead)) {
        SetVec(&pHeadDir->ReferDir()->x, dir.y);
        SetVec(&pHeadDir->ReferDir()->y, dir.z);
        SetVec(&pHeadDir->ReferDir()->z, dir.x);
        mHeadPitch = 0.0f;
        mHeadYaw = 0.0f;
    } else if (mpPlayer->mFlags & RPTnsPlayer::EFlag_HangHead) {
        mHeadYaw = 0.0f;
        mHeadPitch = 50.0f;

        RPUtlDir out;
        nw4r::math::MTX34 rot;
        nw4r::math::MTX34RotXYZDeg(&rot, mHeadPitch, mHeadYaw, 0.0f);
        RPUtlDirMath::MultLocal(&out, dir, rot);
        SetVec(&pHeadDir->ReferDir()->x, out.y);
        SetVec(&pHeadDir->ReferDir()->y, out.z);
        SetVec(&pHeadDir->ReferDir()->z, out.x);
    } else {
        RPUtlDir look;
        RPUtlDir out;
        nw4r::math::MTX34 rot;
        nw4r::math::VEC3 target;
        nw4r::math::VEC3 flat;

        // Nothing sets this flag, so the player never looks at the camera
        if (mpPlayer->mFlags & 2) {
            SetVec(&target, RPTnsMain::GetInstance()
                                ->GetDrawManager()
                                ->GetCameraManager(0)
                                ->mpCurrent->mPos);
        } else {
            RPTnsBall* pBall = mpPlayer->GetBall();
            if (pBall != NULL) {
                SetVec(&target, pBall->GetPos());
            } else {
                int server = RPTnsMain::GetInstance()
                                 ->GetSequenceManager()
                                 ->GetRule()
                                 ->GetServer();
                if (server == mpPlayer->mIndex) {
                    SetVec(&target, RPUtlDirMath::VEC3_ZERO);
                } else {
                    SetVec(&target, RPTnsMain::GetInstance()
                                        ->GetPlayerManager()
                                        ->GetPlayer(server)
                                        ->mPos);
                }
            }
        }

        // Axes that point to the target
        look.z.x = target.x - pHead->GetPos().x;
        look.z.y = target.y - pHead->GetPos().y;
        look.z.z = target.z - pHead->GetPos().z;
        if (!RPUtlDirMath::Normalize(&look.z, look.z)) {
            SetVec(&look.z, RPUtlDirMath::VEC3_Z);
        }

        nw4r::math::VEC3Cross(&look.x, &dir.y, &look.z);
        if (!RPUtlDirMath::Normalize(&look.x, look.x)) {
            SetVec(&look.x, RPUtlDirMath::VEC3_X);
        }
        nw4r::math::VEC3Cross(&look.y, &look.z, &look.x);

        f32 up = Clamp(Dot(look.z, dir.y), -1.0f, 1.0f);

        // Direction to the target without the part along the up axis
        flat.x = look.z.x - dir.y.x * up;
        flat.y = look.z.y - dir.y.y * up;
        flat.z = look.z.z - dir.y.z * up;
        if (!RPUtlDirMath::Normalize(&flat, flat)) {
            SetVec(&flat, RPUtlDirMath::VEC3_Z);
        }

        f32 front = Dot(flat, dir.z);
        f32 side = Clamp(Dot(flat, dir.x), -1.0f, 1.0f);

        // asin only knows the angles in front of the body. For a target behind
        // it, the added angle puts the yaw at its limit
        f32 yaw = RadToDeg(std::asin(side));
        if (front < 0.0f) {
            if (yaw >= 0.0f) {
                yaw += 90.0f;
            } else {
                yaw -= 90.0f;
            }
        }

        f32 pitch = -RadToDeg(std::asin(up));
        pitch = Clamp(pitch, -HEAD_PITCH_MAX, HEAD_PITCH_MAX);
        yaw = Clamp(yaw, -HEAD_YAW_MAX, HEAD_YAW_MAX);

        mHeadPitch += HEAD_RATE * (pitch - mHeadPitch);
        mHeadYaw += HEAD_RATE * (yaw - mHeadYaw);

        nw4r::math::MTX34RotXYZDeg(&rot, mHeadPitch, mHeadYaw, 0.0f);
        RPUtlDirMath::MultLocal(&out, dir, rot);
        SetVec(&pHeadDir->ReferDir()->x, out.y);
        SetVec(&pHeadDir->ReferDir()->y, out.z);
        SetVec(&pHeadDir->ReferDir()->z, out.x);
    }
}

/**
 * @brief Places the racket between the hand of the animation and the pose from
 * RPTnsSwing, by mRacketBlend
 */
void RPTnsAvatar::CalcRacket() {
    RPUtlDir handDir;
    nw4r::math::MTX34 mtx;
    mpBody->GetModel()->GetWorldMtx(mRacketJoint, &mtx);

    handDir.x.x = mtx._00;
    handDir.x.y = mtx._10;
    handDir.x.z = mtx._20;
    handDir.y.x = mtx._01;
    handDir.y.y = mtx._11;
    handDir.y.z = mtx._21;
    handDir.z.x = mtx._02;
    handDir.z.y = mtx._12;
    handDir.z.z = mtx._22;

    RPUtlDir swingDir;
    nw4r::math::VEC3 handPos;
    handPos.x = mtx._03 + mtx._00 * sRacketOffset.x +
                mtx._01 * sRacketOffset.y + mtx._02 * sRacketOffset.z;
    handPos.y = mtx._13 + mtx._10 * sRacketOffset.x +
                mtx._11 * sRacketOffset.y + mtx._12 * sRacketOffset.z;
    handPos.z = mtx._23 + mtx._20 * sRacketOffset.x +
                mtx._21 * sRacketOffset.y + mtx._22 * sRacketOffset.z;

    RPTnsSwing* pSwing = mpPlayer->mpSwing;
    swingDir = pSwing->mRacketDir;

    // Undo the mirroring of a left-handed player's hand, and turn the racket of
    // the swing by 180 degrees around its length
    if (mpData->mHand != 0) {
        handDir.x.x = -handDir.x.x;
        handDir.x.y = -handDir.x.y;
        handDir.x.z = -handDir.x.z;
        nw4r::math::VEC3Scale(&swingDir.x, &swingDir.x, -1.0f);
        nw4r::math::VEC3Scale(&swingDir.z, &swingDir.z, -1.0f);
    }

    RPTnsRacket* const pRacket = GetRacket();
    nw4r::math::VEC3Lerp(pRacket->ReferPos(), &handPos, &pSwing->mRacketPos,
                         mRacketBlend);
    RPUtlDirMath::Lerp(pRacket->ReferDir(), handDir, swingDir, mRacketBlend);
}

/**
 * @brief Picks the next motion, plays the footsteps and advances the animation
 */
void RPTnsAvatar::CalcMotion() {
    f32 speed;
    f32 frame;
    f32 end;
    f32 ratio;
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();

    // Weight of the normal animations against the tired ones
    ratio =
        (mpPlayer->mpMove->mStamina - TIRED_STAMINA) / (1.0f - TIRED_STAMINA);
    if (ratio < 0.0f) {
        ratio = 0.0f;
    }

    mMotionTime++;

    const nw4r::math::VEC3* pVelocity = mpPlayer->GetVelocity();
    speed = GetSpeed(pVelocity);

    switch (mMotion) {
    case EMotion_TossWait:
        if (mpPlayer->mpTossBall == NULL) {
            SetMotion(EMotion_Wait, TRUE);
        }
        break;

    case EMotion_Forehand:
    case EMotion_Backhand:
    case EMotion_Serve:
        // After 30 frames the walk or wait motion replaces the swing, even if
        // its animation has not ended
        if (mMotionTime < 30) {
            break;
        }
        // Fall through

    case EMotion_Wait:
        if (mMotionTime < 5) {
            break;
        }

        mBlends[0].ratio = ratio;
        if (speed >= 0.01f) {
            if (pVelocity->x > 0.0f) {
                SetMotion(EMotion_WalkR, TRUE);
            } else {
                SetMotion(EMotion_WalkL, TRUE);
            }
        } else {
            SetMotion(EMotion_Wait, FALSE);
        }
        break;

    case EMotion_WalkR:
        mBlends[0].ratio = ratio;
        if (speed <= 0.009f) {
            SetMotion(EMotion_Wait, TRUE);
        } else if (pVelocity->x < -0.005f) {
            SetMotion(EMotion_Wait, TRUE);
        } else {
            SetMotion(EMotion_WalkR, FALSE);
        }
        break;

    case EMotion_WalkL:
        mBlends[0].ratio = ratio;
        if (speed <= 0.009f) {
            SetMotion(EMotion_Wait, TRUE);
        } else if (pVelocity->x > 0.005f) {
            SetMotion(EMotion_Wait, TRUE);
        } else {
            SetMotion(EMotion_WalkL, FALSE);
        }
        break;

    case EMotion_Toss:
        break;
    }

    // The walk animation follows the speed of the player. A footstep sounds
    // when it passes one of the step frames
    RPTnsFrameCtrl* pFrame = &mBlends[0].frame;
    if (mMotion == EMotion_WalkR || mMotion == EMotion_WalkL) {
        pFrame->mRate = mRate * (9.5f * speed);

        frame = pFrame->mFrame;
        end = pFrame->mEnd;
        if (mPrevFrame >= 0.0f) {
            int i = ARRAY_SIZE(sStepFrames) - 1;
            do {
                // Distances from the last frame to the step and from the step
                // to this frame. The step is between them if the sum is small
                f32 before = sStepFrames[i] - mPrevFrame;
                if (before < 0.0f) {
                    before += end;
                }
                f32 after = frame - sStepFrames[i];
                if (after < 0.0f) {
                    after += end;
                }

                if (before + after < 0.5f * end) {
                    f32 volume = Clamp(speed / 0.23f, 0.0f, 1.0f);
                    mpPlayer->mpSoundObject->PlayStep(
                        mpPlayer->mIndex,
                        RPTnsMain::GetInstance()
                            ->GetObjManager()
                            ->mpField->GetType(),
                        volume);
                }
            } while (--i >= 0);
        }
        mPrevFrame = frame;
    }

    // Motions that end with their animation
    if (pFrame->IsEnd()) {
        switch (mMotion) {
        case EMotion_Forehand:
        case EMotion_Backhand:
        case EMotion_Serve:
            SetMotion(EMotion_Wait, TRUE);
            break;
        case EMotion_Toss:
            SetMotion(EMotion_TossWait, TRUE);
            break;
        }
    }

    pFrame->Calc();

    u16 anm = GetHandAnm(mBlends[0].anm);
    StartAnm(pAnm, anm, *pFrame);
    StartAnm(pAnm, GetHandAnm(mBlends[0].mixAnm), *pFrame);

    CalcBlend();
}

/**
 * @brief Advances the blend of the motions and sets the weights of the body
 * model
 *
 * @details The newest motion takes its weight first. Each older one gets a part
 * of what is left.
 */
void RPTnsAvatar::CalcBlend() {
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    int anms[cBlendNum];
    int mixAnms[cBlendNum];
    f32 weights[cBlendNum];

    int i;
    f32 rest = 1.0f;
    for (i = 0; i < cBlendNum; i++) {
        Blend& rBlend = mBlends[i];
        rBlend.weight += rBlend.speed;
        if (rBlend.weight > 1.0f) {
            rBlend.weight = 1.0f;
        }

        weights[i] = rest * rBlend.weight;
        rest -= weights[i];
        anms[i] = GetHandAnm(rBlend.anm);
        mixAnms[i] = GetHandAnm(rBlend.mixAnm);
    }

    i = cBlendNum - 1;
    do {
        f32 ratio;
        u8 no = i * 2;
        u8 mixNo = i * 2 + 1;

        if (anms[i] == mixAnms[i]) {
            pAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, mixNo, 0);
            ratio = 1.0f;
        } else {
            ratio = mBlends[i].ratio;
            pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, mixNo,
                              static_cast<u8>(mixAnms[i]));
            pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, mixNo,
                                 (1.0f - ratio) * weights[i], 0);
        }

        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, no,
                          static_cast<u8>(anms[i]));
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, no, ratio * weights[i],
                             0);
    } while (--i >= 0);
}

/**
 * @brief Gets the animation to play for the hand of the player
 *
 * @param anm Animation of a right-handed player (EAnm)
 * @return The one for the other side for a left-handed player
 */
int RPTnsAvatar::GetHandAnm(int anm) const {
    if (mpData->mHand != 0) {
        switch (anm) {
        case EAnm_WalkR:
            anm = EAnm_WalkL;
            break;
        case EAnm_WalkBackR:
            anm = EAnm_WalkBackL;
            break;
        case EAnm_WalkL:
            anm = EAnm_WalkR;
            break;
        case EAnm_WalkBackL:
            anm = EAnm_WalkBackR;
            break;
        case EAnm_WalkTR:
            anm = EAnm_WalkTL;
            break;
        case EAnm_WalkBackTR:
            anm = EAnm_WalkBackTL;
            break;
        case EAnm_WalkTL:
            anm = EAnm_WalkTR;
            break;
        case EAnm_WalkBackTL:
            anm = EAnm_WalkBackTR;
            break;
        case EAnm_Forehand:
            anm = EAnm_Backhand;
            break;
        case EAnm_ForehandSp:
            anm = EAnm_BackhandSp;
            break;
        case EAnm_Backhand:
            anm = EAnm_Forehand;
            break;
        case EAnm_BackhandSp:
            anm = EAnm_ForehandSp;
            break;
        case EAnm_Wait2R:
            anm = EAnm_Wait2L;
            break;
        case EAnm_Wait2L:
            anm = EAnm_Wait2R;
            break;
        case EAnm_WaitT2R:
            anm = EAnm_WaitT2L;
            break;
        case EAnm_WaitT2L:
            anm = EAnm_WaitT2R;
            break;
        }
    }

    return anm;
}

/**
 * @brief Starts a motion and lets the older ones fade out
 *
 * @param motion Motion (EMotion)
 * @param isForce Whether to start again if the animation is the same
 */
void RPTnsAvatar::SetMotion(int motion, BOOL isForce) {
    f32 speed;
    f32 ratio = 1.0f;

    switch (motion) {
    case EMotion_Wait:
        speed = 0.08f;
        break;
    case EMotion_WalkR:
    case EMotion_WalkL:
        speed = 0.08f;
        break;
    case EMotion_Forehand:
    case EMotion_Backhand:
        speed = 0.3f;
        break;
    case EMotion_Toss:
        speed = 0.2f;
        break;
    case EMotion_TossWait:
        speed = 1.0f;
        break;
    case EMotion_Serve:
        speed = 1.0f;
        // The height of the ball picks the mix of both serve animations
        if (mpPlayer->mpSwing->mIsMiss) {
            ratio = 0.0f;
        } else {
            f32 pitch = mpPlayer->mpSwing->mHitPitch;
            if (mpPlayer->mpData->mHand != 0) {
                pitch = -pitch;
            }
            ratio = GetRatio(pitch, -0.5f, 1.3f);
        }
        break;
    }

    int anm;
    int mixAnm;
    GetMotionAnm(motion, &anm, &mixAnm);

    if (isForce || anm != mBlends[0].anm) {
        mMotion = motion;

        int i = cBlendNum - 1;
        do {
            mBlends[i] = mBlends[i - 1];
        } while (--i >= 1);

        RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
        u16 handAnm = GetHandAnm(anm);
        mBlends[0].frame.Set(
            0.0f, pAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, handAnm), mRate,
            sAnmModes[handAnm]);
        mBlends[0].anm = anm;
        mBlends[0].mixAnm = mixAnm;
        mBlends[0].ratio = ratio;
        mBlends[0].weight = 0.0f;
        mBlends[0].speed = speed;
        mMotionTime = 0;
        mPrevFrame = -1.0f;
    }
}

/**
 * @brief Picks the animations for a motion
 *
 * @param motion Motion (EMotion)
 * @param[out] pAnm Main animation, for a right-handed player (EAnm)
 * @param[out] pMixAnm Animation to mix with it, the same one if there is none
 */
void RPTnsAvatar::GetMotionAnm(int motion, int* pAnm, int* pMixAnm) const {
    int anm;

    // While the player waits for the ball, the body is turned to its side
    switch (motion) {
    case EMotion_Wait:
        if (RPTnsMain::GetInstance()
                    ->GetSequenceManager()
                    ->GetRule()
                    ->mState == RPTnsRuleBase::EState_Play &&
            mpPlayer->IsTurn()) {
            if (mpPlayer->mSide == RPTnsPlayer::ESide_Left) {
                anm = EAnm_Wait2L;
            } else if (mpPlayer->mSide == RPTnsPlayer::ESide_Right) {
                anm = EAnm_Wait2R;
            } else {
                anm = EAnm_WaitR;
            }
        } else {
            anm = EAnm_WaitR;
        }
        break;
    case EMotion_WalkR:
        if (mpPlayer->IsTurn() && mpPlayer->mSide == RPTnsPlayer::ESide_Left) {
            anm = EAnm_WalkBackR;
        } else {
            anm = EAnm_WalkR;
        }
        break;
    case EMotion_WalkL:
        if (mpPlayer->IsTurn() && mpPlayer->mSide == RPTnsPlayer::ESide_Right) {
            anm = EAnm_WalkBackL;
        } else {
            anm = EAnm_WalkL;
        }
        break;
    case EMotion_Forehand:
        if (mpPlayer->mpMove->mSwingDistRate >= FAR_SWING_RATE) {
            anm = EAnm_ForehandSp;
        } else {
            anm = EAnm_Forehand;
        }
        break;
    case EMotion_Backhand:
        if (mpPlayer->mpMove->mSwingDistRate >= FAR_SWING_RATE) {
            anm = EAnm_BackhandSp;
        } else {
            anm = EAnm_Backhand;
        }
        break;
    case EMotion_Toss:
        anm = EAnm_Toss;
        break;
    case EMotion_TossWait:
        anm = EAnm_TossWait;
        break;
    case EMotion_Serve:
        anm = EAnm_Serve;
        break;
    }

    // Do not turn the body while a serve still fades out
    switch (anm) {
    case EAnm_Wait2R:
    case EAnm_Wait2L:
        if (GetServeWeight() > 0.0f) {
            anm = EAnm_WaitR;
        }
        break;
    case EAnm_WalkBackL:
        if (GetServeWeight() > 0.0f) {
            anm = EAnm_WalkL;
        }
        break;
    case EAnm_WalkBackR:
        if (GetServeWeight() > 0.0f) {
            anm = EAnm_WalkR;
        }
        break;
    }

    int mixAnm;
    switch (motion) {
    case EMotion_Wait:
    case EMotion_WalkR:
    case EMotion_WalkL:
        // The tired versions have the same order as the normal ones
        mixAnm = anm + EAnm_WaitTR;
        break;
    case EMotion_Serve:
        mixAnm = EAnm_Serve2;
        break;
    default:
        mixAnm = anm;
        break;
    }

    *pAnm = anm;
    *pMixAnm = mixAnm;
}

/**
 * @brief Gets how much of the pose comes from the serve motion (0 to 1)
 */
f32 RPTnsAvatar::GetServeWeight() const {
    f32 sum = 0.0f;
    f32 rest = 1.0f;
    for (int i = 0; i < cBlendNum; i++) {
        const Blend& rBlend = mBlends[i];
        f32 weight = rest * rBlend.weight;
        rest -= weight;
        if (rest < 0.0f) {
            rest = 0.0f;
        }
        if (GetHandAnm(rBlend.anm) == EAnm_Serve) {
            sum += weight;
        }
    }
    return sum;
}

/**
 * @brief Makes smoke and a sound when a part of the body falls to the court
 */
void RPTnsAvatar::CalcGround() {
    int i = cGroundNum - 1;
    do {
        GroundPoint& rGround = mGrounds[i];

        nw4r::math::MTX34 mtx;
        mpBody->GetModel()->GetWorldMtx(rGround.joint, &mtx);
        PSMTXMultVec(mtx, rGround.offset, rGround.pos);

        if (rGround.pos.y >= rGround.height) {
            rGround.isGround = FALSE;
        } else {
            if (!rGround.isGround) {
                RPSysEffect effect("Tns_jumpsmoke", 0, 0);
                effect.create();
                nw4r::math::VEC3 pos = rGround.pos;
                pos.y = 0.0f;
                effect.setPos(pos);
                effect.update();
                // The player falls to the court
                mpPlayer->mpSoundObject->startSound(
                    static_cast<unsigned int>(SE_TR_KokeshiKokeru), 0);
                RPTnsMain::GetInstance()->GetReplay()->AddKey(
                    RPTnsReplay::EKey_JumpSmoke, pos, 0);
            }
            rGround.isGround = TRUE;
        }
    } while (--i >= 0);
}
