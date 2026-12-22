#include <Pack/RPSports/RPTnsScene/RPTnsAvatar.h>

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
#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPUtility.h>

#include <cmath>

// Degrees per radian, defined in RPUtlMath.cpp
// TODO Find the class it belongs to
extern const f32 lbl_804C1A24;

// TODO Use RPTnsRacket.h
class RPTnsRacket : public RPUtlModel {
public:
    void Entry();
    void Calc(const nw4r::math::VEC3* pPos);

public:
    RPUtlModel* mpShadowModel; // at 0x44
    RPUtlModel* mpDarkModel;   // at 0x48
    BOOL mIsDark;              // at 0x4C
};

// TODO Use RPTnsSwing.h
class RPTnsSwing {
public:
    char unk0[0x8];
    int mState; // at 0x8
    char unkC[0x14 - 0xC];
    f32 unk14; // at 0x14
    char unk18[0x24 - 0x18];
    nw4r::math::VEC3 mPos; // at 0x24, of the racket
    RPUtlDir mDir;         // at 0x30, of the racket
    char unk54[0x58 - 0x54];
    BOOL unk58; // at 0x58
};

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

static inline f32 ClampMin(f32 x, f32 min) {
    if (x < min) {
        x = min;
    }
    return x;
}

static inline f32 WrapFrame(f32 frame, f32 end) {
    if (frame < 0.0f) {
        frame += end;
    }
    return frame;
}

static inline f32 GetRatio(f32 x, f32 min, f32 max) {
    return Clamp((x - min) / (max - min), 0.0f, 1.0f);
}

static inline f32 GetSpeed(const nw4r::math::VEC3* pVec) {
    return nw4r::math::FSqrt(pVec->x * pVec->x + pVec->z * pVec->z);
}

static inline f32 Dot(const nw4r::math::VEC3& rA, const nw4r::math::VEC3& rB) {
    return rA.x * rB.x + rA.y * rB.y + rA.z * rB.z;
}

static inline f32 RadToDeg(f32 rad) {
    return rad * lbl_804C1A24;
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
            RPGrpModelMaterial::ETevColor_Reg0, 70, 70, 90);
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
 * @param pInfo Mii of the avatar, or NULL if SetModel is used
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

void RPTnsAvatar::SetModel(RPGrpModel* pHead, RPGrpModel* pBody,
                           RPGrpModel* pHand) {
    mpHead->SetModel(pHead);
    mpBody->SetModel(pBody);
    mpHand->SetModel(pHand);
}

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

    if (mpPlayer->mpRecord0 == NULL) {
        mpPlayer->CreateRecord(
            RPTnsMain::GetInstance()->GetReplay()->GetFrameNum(),
            mpBody->GetModel(), mpHead->GetModel());
    }

    mpBody->GetModel()->SetRecord(mpPlayer->mpRecord0);
    mpHead->GetModel()->SetRecord(mpPlayer->mpRecord1);

    const char* names[cSweatNum] = {"Tns_sweat01", "Tns_sweat02"};
    i = cSweatNum - 1;
    do {
        mpSweats[i] = new RPSysEffect(names[i], 0, 0);
    } while (--i >= 0);
}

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
        rBlend.readyAnm = EAnm_WaitR;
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

void RPTnsAvatar::Calc() {
    if (mIsDark) {
        RPSysKokeshiManager::GetInstance()->SetMatTevColorEffect(
            mpHead->GetModel(), 0, 70, 70, 90);
        RPSysKokeshiManager::GetInstance()->SetMatTevColorEffect(
            mpBody->GetModel(), 0, 70, 70, 90);
        RPSysKokeshiManager::GetInstance()->SetMatTevColorEffect(
            mpHand->GetModel(), 0, 70, 70, 90);

        SetDarkColor(mpRacket->mpDarkModel->GetModel());
    }

    RPUtlModel* pBody = mpBody;
    pBody->SetDir(mDir);
    pBody->SetPos(mPos);

    CalcMotion();

    u16 recordFrame = RPTnsMain::GetInstance()->GetReplay()->GetEnd();
    f32 playFrame = RPTnsMain::GetInstance()->GetReplay()->GetFrame();
    switch (RPTnsMain::GetInstance()->GetReplay()->GetState()) {
    case RPUtlMotionRecorder::STATE_RECORD:
        mpBody->GetModel()->GetRecord()->SetRecord(recordFrame);
        mpHead->GetModel()->GetRecord()->SetRecord(recordFrame);
        mpRacket->GetModel()->GetRecord()->SetRecord(recordFrame);
        break;
    case RPUtlMotionRecorder::STATE_PLAY:
        mpBody->GetModel()->GetRecord()->SetPlay(playFrame);
        mpHead->GetModel()->GetRecord()->SetPlay(playFrame);
        mpRacket->GetModel()->GetRecord()->SetPlay(playFrame);
        break;
    case RPUtlMotionRecorder::STATE_STOP:
        break;
    }

    mpBody->Calc();

    if (mpPlayer->mpSwing->mState == 3 || mpPlayer->mpSwing->unk58) {
        mRacketBlend -= 0.2f;
        if (mRacketBlend < 0.0f) {
            mRacketBlend = 0.0f;
        }
    } else {
        mRacketBlend = 1.0f;
    }

    CalcRacket();

    mpRacket->mIsDark = mIsDark;
    nw4r::math::VEC3 pos = pBody->GetPos();
    pos.y += 10.0f;
    mpRacket->Calc(&pos);

    CalcHead();

    const nw4r::math::MTX34* pRacketMtx = mpRacket->GetModel()->GetWorldMtx(0);
    RPUtlDirMath::FromMtx(mpHand->ReferPos(), mpHand->ReferDir(), *pRacketMtx);

    mpHead->Calc();
    mpHand->Calc();

    const nw4r::math::MTX34* pMtx =
        mpBody->GetModel()->GetScnObj()->GetMtxPtr(
            nw4r::g3d::ScnObj::MTX_LOCAL);
    unk3C.x = pMtx->_03;
    unk3C.y = pMtx->_13;
    unk3C.z = pMtx->_23;

    if (mpFaceChanger != NULL) {
        mpFaceChanger->SetModel(mpHead->GetModel());
        mpFaceChanger->SetSpeed(1.0f);
        mpFaceChanger->Calc();
    }

    RPTnsReplay* pReplay = RPTnsMain::GetInstance()->GetReplay();
    if (pReplay->GetState() != RPUtlMotionRecorder::STATE_PLAY) {
        f32 walk = GetRatio(GetSpeed(mpPlayer->GetVelocity()), -0.1f, 0.1f);
        f32 calm = GetRatio(mpPlayer->mpMove->unk48, 0.4f, 0.6f);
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
                pReplay->AddKey(2,
                                *mpHead->GetModel()->GetScnObj()->GetMtxPtr(
                                    nw4r::g3d::ScnObj::MTX_LOCAL),
                                reinterpret_cast<u32>(pEffect));
            } else {
                pEffect->fade();
                pReplay->AddKey(1, NULL, reinterpret_cast<u32>(pEffect));
            }
        } while (--i >= 0);

        CalcGround();

        mpRacket->GetModel()->GetModelAnm()->SetFrame(
            RPGrpModelAnm::Anm_TexPat, 0,
            mpPlayer->mpData->mChannel < 0 ? 4 : mpPlayer->mpData->mPlayer);
    }
}

void RPTnsAvatar::Entry() {
    mpBody->Entry();
    mpHead->Entry();
    mpHand->Entry();
    mpRacket->Entry();
}

void RPTnsAvatar::VF_0x20() {
    SetMotion(EMotion_Toss, TRUE);
}

void RPTnsAvatar::OnSwing(int type) {
    switch (type) {
    case 0:
        SetMotion(EMotion_Forehand, TRUE);
        break;
    case 1:
        SetMotion(EMotion_Backhand, TRUE);
        break;
    case 2:
        SetMotion(EMotion_Serve, TRUE);
        break;
    }
}

void RPTnsAvatar::OnSetPlayer() {
    Reset();

    mpRacket = mpPlayer->mpRacket;
    mpBody->GetModel()->SetReverseCulling(mpData->mHand != 0);

    RPGrpShadowTexture* pShadow = mpPlayer->mpShadow;
    pShadow->ResetList();
    pShadow->AddModel(mpHead->GetModel(), 1.0f);
    pShadow->AddModel(mpBody->GetModel(), 1.0f);
    pShadow->AddModel(mpHand->GetModel(), 1.0f);
    pShadow->AddModelUseMaterial(mpRacket->mpShadowModel->GetModel(), 1.0f);

    mpBody->GetModel()->SetRecord(mpPlayer->mpRecord0);
    mpHead->GetModel()->SetRecord(mpPlayer->mpRecord1);

    if (mpPlayer->mDataIndex == 0) {
        mpFaceChanger = NULL;
    } else {
        mpFaceChanger = mpPlayer->mpFaceChanger;
    }
}

void RPTnsAvatar::CalcHead() {
    nw4r::math::MTX34 mtx;
    mpBody->GetModel()->GetWorldMtx(mHeadJoint, &mtx);

    RPUtlModel* pHeadDir;
    RPUtlModel* pHead = mpHead;
    pHead->ReferPos()->x = mtx._03;
    pHead->ReferPos()->y = mtx._13;
    pHead->ReferPos()->z = mtx._23;

    // The axes of the joint are not the ones of the model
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
        (mpPlayer->mFlags & RPTnsPlayer::EFlag_2)) {
        SetVec(&pHeadDir->ReferDir()->x, dir.y);
        SetVec(&pHeadDir->ReferDir()->y, dir.z);
        SetVec(&pHeadDir->ReferDir()->z, dir.x);
        mHeadPitch = 0.0f;
        mHeadYaw = 0.0f;
    } else if (mpPlayer->mFlags & RPTnsPlayer::EFlag_4) {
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

        flat.x = look.z.x - dir.y.x * up;
        flat.y = look.z.y - dir.y.y * up;
        flat.z = look.z.z - dir.y.z * up;
        if (!RPUtlDirMath::Normalize(&flat, flat)) {
            SetVec(&flat, RPUtlDirMath::VEC3_Z);
        }

        f32 front = Dot(flat, dir.z);
        f32 side = Clamp(Dot(flat, dir.x), -1.0f, 1.0f);

        f32 yaw = RadToDeg(std::asin(side));
        if (front < 0.0f) {
            if (yaw >= 0.0f) {
                yaw += 90.0f;
            } else {
                yaw -= 90.0f;
            }
        }

        f32 pitch = -RadToDeg(std::asin(up));
        pitch = Clamp(pitch, -60.0f, 60.0f);
        yaw = Clamp(yaw, -90.0f, 90.0f);

        mHeadPitch += 0.1f * (pitch - mHeadPitch);
        mHeadYaw += 0.1f * (yaw - mHeadYaw);

        nw4r::math::MTX34RotXYZDeg(&rot, mHeadPitch, mHeadYaw, 0.0f);
        RPUtlDirMath::MultLocal(&out, dir, rot);
        SetVec(&pHeadDir->ReferDir()->x, out.y);
        SetVec(&pHeadDir->ReferDir()->y, out.z);
        SetVec(&pHeadDir->ReferDir()->z, out.x);
    }
}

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
    swingDir = pSwing->mDir;

    if (mpData->mHand != 0) {
        handDir.x.x = -handDir.x.x;
        handDir.x.y = -handDir.x.y;
        handDir.x.z = -handDir.x.z;
        nw4r::math::VEC3Scale(&swingDir.x, &swingDir.x, -1.0f);
        nw4r::math::VEC3Scale(&swingDir.z, &swingDir.z, -1.0f);
    }

    RPTnsRacket* pRacket = mpRacket;
    nw4r::math::VEC3Lerp(pRacket->ReferPos(), &handPos, &pSwing->mPos,
                         mRacketBlend);
    RPUtlDirMath::Lerp(pRacket->ReferDir(), handDir, swingDir, mRacketBlend);
}

void RPTnsAvatar::CalcMotion() {
    f32 speed;
    f32 frame;
    f32 end;
    f32 ratio;
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();

    ratio = (mpPlayer->mpMove->unk48 - 0.4f) / (1.0f - 0.4f);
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

    RPTnsFrameCtrl* pFrame = &mBlends[0].frame;
    if (mMotion == EMotion_WalkR || mMotion == EMotion_WalkL) {
        pFrame->mRate = mRate * (9.5f * speed);

        frame = pFrame->mFrame;
        end = pFrame->mEnd;
        if (mPrevFrame >= 0.0f) {
            int i = ARRAY_SIZE(sStepFrames) - 1;
            do {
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
    StartAnm(pAnm, GetHandAnm(mBlends[0].readyAnm), *pFrame);

    CalcBlend();
}

void RPTnsAvatar::CalcBlend() {
    RPGrpModelAnm* pAnm = mpBody->GetModel()->GetModelAnm();
    int anms[cBlendNum];
    int readyAnms[cBlendNum];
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
        readyAnms[i] = GetHandAnm(rBlend.readyAnm);
    }

    i = cBlendNum - 1;
    do {
        f32 ratio;
        u8 no = i * 2;
        u8 readyNo = i * 2 + 1;

        if (anms[i] == readyAnms[i]) {
            pAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, readyNo, 0);
            ratio = 1.0f;
        } else {
            ratio = mBlends[i].ratio;
            pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, readyNo,
                              static_cast<u8>(readyAnms[i]));
            pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, readyNo,
                                 (1.0f - ratio) * weights[i], 0);
        }

        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, no,
                          static_cast<u8>(anms[i]));
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, no, ratio * weights[i],
                             0);
    } while (--i >= 0);
}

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
        if (mpPlayer->mpSwing->unk58) {
            ratio = 0.0f;
        } else {
            f32 side = mpPlayer->mpSwing->unk14;
            if (mpPlayer->mpData->mHand != 0) {
                side = -side;
            }
            ratio = GetRatio(side, -0.5f, 1.3f);
        }
        break;
    }

    int anm;
    int readyAnm;
    GetMotionAnm(motion, &anm, &readyAnm);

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
        mBlends[0].readyAnm = readyAnm;
        mBlends[0].ratio = ratio;
        mBlends[0].weight = 0.0f;
        mBlends[0].speed = speed;
        mMotionTime = 0;
        mPrevFrame = -1.0f;
    }
}

void RPTnsAvatar::GetMotionAnm(int motion, int* pAnm, int* pReadyAnm) const {
    int anm;

    switch (motion) {
    case EMotion_Wait:
        if (RPTnsMain::GetInstance()
                    ->GetSequenceManager()
                    ->GetRule()
                    ->mState == 2 &&
            mpPlayer->IsTurn()) {
            if (mpPlayer->mSide == RPTnsPlayer::ESide_1) {
                anm = EAnm_Wait2L;
            } else if (mpPlayer->mSide == RPTnsPlayer::ESide_0) {
                anm = EAnm_Wait2R;
            } else {
                anm = EAnm_WaitR;
            }
        } else {
            anm = EAnm_WaitR;
        }
        break;
    case EMotion_WalkR:
        if (mpPlayer->IsTurn() && mpPlayer->mSide == RPTnsPlayer::ESide_1) {
            anm = EAnm_WalkBackR;
        } else {
            anm = EAnm_WalkR;
        }
        break;
    case EMotion_WalkL:
        if (mpPlayer->IsTurn() && mpPlayer->mSide == RPTnsPlayer::ESide_0) {
            anm = EAnm_WalkBackL;
        } else {
            anm = EAnm_WalkL;
        }
        break;
    case EMotion_Forehand:
        if (mpPlayer->mpMove->unk44 >= 0.4f) {
            anm = EAnm_ForehandSp;
        } else {
            anm = EAnm_Forehand;
        }
        break;
    case EMotion_Backhand:
        if (mpPlayer->mpMove->unk44 >= 0.4f) {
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

    int readyAnm;
    switch (motion) {
    case EMotion_Wait:
    case EMotion_WalkR:
    case EMotion_WalkL:
        readyAnm = anm + EAnm_WaitTR;
        break;
    case EMotion_Serve:
        readyAnm = EAnm_Serve2;
        break;
    default:
        readyAnm = anm;
        break;
    }

    *pAnm = anm;
    *pReadyAnm = readyAnm;
}

/**
 * @brief Gets how much of the pose comes from the serve animation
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
                mpPlayer->mpSoundObject->VF_0x60(0x22, 0);
                RPTnsMain::GetInstance()->GetReplay()->AddKey(3, pos, 0);
            }
            rGround.isGround = TRUE;
        }
    } while (--i >= 0);
}
