// NOTE: The value is inferred. RPTnsObjPool::FreeAll and the constructors of the
// pool are only called, not inlined, with a limit below the default.
#pragma inline_max_size(320)

#include <Pack/RPSports/RPTnsScene/RPTnsTarget.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <nw4r/math.h>

#include <revolution/MTX.h>

#include <cstdio>

// NOTE: The functions are written in reverse address order (-inline deferred).

// TODO: use RPTnsRuleKabeuchi.h
class RPTnsRuleKabeuchi : public RPTnsRuleBase {};

// TODO: use RPTnsSound.h
struct RPTnsBallSoundBase {
    u8 unk0[0x78];
};
class RPTnsBallSound : public RPTnsBallSoundBase {
public:
    virtual void VF_0x8();
    virtual void VF_0xC();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void VF_0x48();
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual void VF_0x5C();
    virtual void StartSound(unsigned int id, int actor); // at 0x60
};

//! Speed that a piece gets from the ball, before scaling
static nw4r::math::VEC3 sBreakVelocity(0.0f, 0.0f, 0.05f);
//! Center of the texture of the target
static nw4r::math::VEC3 sTextureCenter(0.5f, 0.5f, 0.0f);

/**
 * @brief Gets the name of the material of the target
 */
static const char* GetMaterialName() {
    return "mato";
}

/******************************************************************************
 *
 * RPTnsTargetPiece
 *
 ******************************************************************************/
RPTnsTargetPiece::RPTnsTargetPiece() {}

inline void RPTnsTargetPiece::Reset() {
    mPos.x = RPUtlDirMath::VEC3_ZERO.x;
    mPos.y = RPUtlDirMath::VEC3_ZERO.y;
    mPos.z = RPUtlDirMath::VEC3_ZERO.z;
    mVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
    mVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
    mVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
    mDir = RPUtlDirMath::DIR_IDENTITY;
}

void RPTnsTargetPiece::Calc() {
    mVelocity.x *= 0.9985f;
    mVelocity.y *= 0.9985f;
    mVelocity.z *= 0.9985f;

    mAngularVelocity.x *= 0.9985f;
    mAngularVelocity.y *= 0.9985f;
    mAngularVelocity.z *= 0.9985f;

    mVelocity.y += -0.006f;

    mPos.x += mVelocity.x;
    mPos.y += mVelocity.y;
    mPos.z += mVelocity.z;

    f32 speed = nw4r::math::VEC3Len(&mAngularVelocity);

    if (speed > 0.0f) {
        nw4r::math::VEC3 axis;
        RPUtlDirMath::WorldToLocal(&axis, mDir, mAngularVelocity);

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotAxisRad(&mtx, &axis, speed);
        RPUtlDirMath::MultLocal(&mDir, mDir, mtx);
    }
}

/**
 * @brief Adds a scaled value
 */
static inline void AddScaled(f32* pDst, f32 x, f32 scale) {
    *pDst += x * scale;
}

void RPTnsTargetPiece::Break(RPTnsBall* pBall) {
    nw4r::math::VEC3 diff;
    diff.x = mPos.x - pBall->GetPos().x;
    diff.y = mPos.y - pBall->GetPos().y;
    diff.z = 0.0f;

    f32 distSq = diff.x * diff.x + diff.y * diff.y;
    f32 dist = nw4r::math::FSqrt(distSq);

    f32 spin;
    f32 roll;

    if (0.0f == dist) {
        mVelocity.z = 0.0f;
        mVelocity.y = 0.4f;
        mVelocity.x = 0.0f;
        spin = 0.05f;
        roll = 0.02f;
    } else {
        f32 power = pBall->mSpeedRate * pBall->mSpeedRate / distSq;

        f32 speed = 23.0f * power;
        if (speed > 0.4f) {
            speed = 0.4f;
        }

        f32 scale = speed / dist;
        mVelocity.x = diff.x * scale;
        mVelocity.y = diff.y * scale;
        mVelocity.z = 0.0f;

        spin = 0.5f * power;
        if (spin > 0.05f) {
            spin = 0.05f;
        }

        roll = 0.7f * power;
        if (roll > 0.02f) {
            roll = 0.02f;
        }
    }

    AddScaled(&mVelocity.x, sBreakVelocity.x, pBall->mSpeedRate);
    AddScaled(&mVelocity.y, sBreakVelocity.y, pBall->mSpeedRate);
    AddScaled(&mVelocity.z, sBreakVelocity.z, pBall->mSpeedRate);

    nw4r::math::VEC3 axis;
    nw4r::math::VEC3Cross(&axis, &diff, &RPUtlDirMath::VEC3_Z);
    f32 len = nw4r::math::VEC3Len(&axis);

    if (0.0f == len) {
        nw4r::math::VEC3Scale(&mAngularVelocity, &RPUtlDirMath::VEC3_X, 0.05f);
    } else {
        f32 scale = spin / len;
        mAngularVelocity.x = axis.x * scale;
        mAngularVelocity.y = axis.y * scale;
        mAngularVelocity.z = axis.z * scale;
    }

    if (diff.x >= 0.0f) {
        mAngularVelocity.z -= roll;
    } else {
        mAngularVelocity.z += roll;
    }
}

/******************************************************************************
 *
 * RPTnsTargetModel
 *
 ******************************************************************************/
RPTnsTargetModel::RPTnsTargetModel() {}

void RPTnsTargetModel::Load(const char* pName) {
    void* pFile = RPUtlGameResourceMgr::instance()->GetFile(
        "G3D/tns_mato.brres", RPUtlGameResourceMgr::EArchive_GameCommon);
    RPGrpHandle handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);

    Construct(handle, pName, 2, -1, 0, 0x204);

    int jointNum = mpModel->GetJointNum();

    if (jointNum == 1) {
        mPieceNum = 1;
        mpPieces = new RPTnsTargetPiece();
        mpPieces->mJoint = 0;

        RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
        pAnm->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0, handle, pName);
    } else {
        mPieceNum = jointNum - 1;
        mpPieces = new RPTnsTargetPiece[mPieceNum];

        int i = mPieceNum - 1;
        do {
            char name[16];
            std::sprintf(name, "parts%d", i + 1);
            mpPieces[i].mJoint = mpModel->GetJointIndex(name);
        } while (--i >= 0);

        RPGrpModelAnm* pAnm = mpModel->GetModelAnm();
        pAnm->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0, handle, pName);
        pAnm->Start(RPGrpModelAnm::Anm_Clr, 0);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    }

    mpModel->SetCallback(this);
    mpModel->GetMaterialIndex(GetMaterialName());
}

inline void RPTnsTargetModel::Reset() {
    RPTnsTargetPiece* pPiece = &mpPieces[mPieceNum - 1];
    do {
        pPiece->Reset();
    } while (--pPiece >= mpPieces);

    mState = EState_Init;
}

inline void RPTnsTargetModel::Break(RPTnsBall* pBall) {
    RPTnsTargetPiece* pPiece = &mpPieces[mPieceNum - 1];
    do {
        pPiece->Break(pBall);
    } while (--pPiece >= mpPieces);

    mpModel->SetUnk4(9);
}

inline void RPTnsTargetModel::CalcEffectMtx() {
    RPGrpModelMaterial* pMaterial = mpModel->GetMaterial(GetMaterialName());
    nw4r::math::MTX34* pEffectMtx = pMaterial->GetEffectMtx(1);

    nw4r::math::MTX34 light;
    C_MTXLightOrtho(light, 0.9f, -0.9f, -0.9f, 0.9f, 1.0f, 1.0f, 0.5f, 0.5f);

    nw4r::math::MTX34 pose;
    RPUtlDirMath::MakeMtx(&pose, sTextureCenter, mDir);
    nw4r::math::MTX34 inverse;
    RPUtlDirMath::InverseRigid(&inverse, pose);
    PSMTXConcat(light, inverse, *pEffectMtx);

    pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResTexSrt);
}

inline void RPTnsTargetModel::SetTransform(const nw4r::math::VEC3& rPos,
                                           const RPUtlDir& rDir) {
    mPos.x = rPos.x;
    mPos.y = rPos.y;
    mPos.z = rPos.z;
    mDir = rDir;
    mState = EState_Init;

    nw4r::math::MTX34 mtx;
    RPUtlDirMath::MakeMtx(&mtx, mPos, mDir);
    if (mpModel->GetModelEx()->getScnObj() != NULL) {
        mpModel->GetModelEx()->getScnObj()->SetMtx(
            nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
    }
    mpModel->Calc();

    mState = EState_Move;
    CalcEffectMtx();

    if (mPieceNum == 1) {
        mpModel->GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, 0);
    }

    mpModel->SetUnk4(8);
}

void RPTnsTargetModel::EditWorldMtx(RPGrpModel* pModel) {
    switch (mState) {
    case EState_Init: {
        RPTnsTargetPiece* pPiece = &mpPieces[mPieceNum - 1];
        do {
            const nw4r::math::MTX34* pMtx =
                pModel->ReferWorldMtx(pPiece->mJoint);

            RPUtlDir dir;
            nw4r::math::VEC3 pos(pMtx->_03, pMtx->_13, pMtx->_23);
            dir.x.x = pMtx->_00;
            dir.x.y = pMtx->_10;
            dir.x.z = pMtx->_20;
            dir.y.x = pMtx->_01;
            dir.y.y = pMtx->_11;
            dir.y.z = pMtx->_21;
            dir.z.x = pMtx->_02;
            dir.z.y = pMtx->_12;
            dir.z.z = pMtx->_22;

            pPiece->mPos.x = pos.x;
            pPiece->mPos.y = pos.y;
            pPiece->mPos.z = pos.z;
            pPiece->mDir = dir;
        } while (--pPiece >= mpPieces);
        break;
    }

    case EState_Move: {
        RPTnsTargetPiece* pPiece = &mpPieces[mPieceNum - 1];
        do {
            RPUtlDirMath::MakeMtx(pModel->ReferWorldMtx(pPiece->mJoint),
                                  pPiece->mPos, pPiece->mDir);
        } while (--pPiece >= mpPieces);
        break;
    }
    }
}

/******************************************************************************
 *
 * RPTnsTargetBoard
 *
 ******************************************************************************/
RPTnsTargetBoard::RPTnsTargetBoard() : mpOwner(NULL) {
    mpModels = new RPTnsTargetModel[EModel_Max];
}

void RPTnsTargetBoard::LoadResource() {
    mpModels[EModel_Whole].Load("tns_mato_a");
    mpModels[EModel_BreakCenter].Load("tns_mato_b");
    mpModels[EModel_BreakEdge].Load("tns_mato_c");
}

inline void RPTnsTargetBoard::Reset() {
    mPos.x = RPUtlDirMath::VEC3_ZERO.x;
    mPos.y = RPUtlDirMath::VEC3_ZERO.y;
    mPos.z = RPUtlDirMath::VEC3_ZERO.z;
    mState = EState_Idle;
    mAlpha = 1.0f;

    RPTnsTargetModel* pModel = &mpModels[EModel_Max - 1];
    do {
        pModel->Reset();
    } while (--pModel >= mpModels);

    mpModel = mpModels;
}

inline void RPTnsTargetBoard::SetPos(const nw4r::math::VEC3& rPos) {
    mPos.x = rPos.x;
    mPos.y = rPos.y;
    mPos.z = rPos.z;
    mpModel->SetTransform(mPos, RPUtlDirMath::DIR_IDENTITY);
}

inline void RPTnsTargetBoard::CalcState() {
    switch (mState) {
    case RPTnsTargetBoard::EState_Break: {
        if (--mTimer <= 0) {
            mAlpha -= 0.08f;

            if (mAlpha < 0.0f) {
                mAlpha = 0.0f;
                mpOwner->mpPool->FreeCurrent();
            }

            mpModel->GetModel()->GetModelAnm()->SetFrame(
                RPGrpModelAnm::Anm_Clr, 0, 1.0f - mAlpha);
        }
        break;
    }

    case RPTnsTargetBoard::EState_Idle:
    case RPTnsTargetBoard::EState_Active: {
        break;
    }
    }

}

inline void RPTnsTargetBoard::Calc() {
    CalcState();
    mpModel->Calc();
}

void RPTnsTargetBoard::CollideBall(RPTnsBall* pBall, BOOL isReal) {
    if (!IsHittable()) {
        return;
    }

    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mRadius;
    f32 front = 1.0f + mPos.z;

    if (pBall->GetPos().z >= front + radius) {
        return;
    }

    nw4r::math::VEC3 diff;
    diff.x = pBall->GetPos().x - mPos.x;
    diff.y = pBall->GetPos().y - mPos.y;
    f32 depth;
    nw4r::math::VEC3 normal;
    f32 dist = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);

    if (dist >= 17.0f + radius) {
        return;
    }

    f32 edge = dist - 17.0f;
    f32 height = pBall->GetPos().z - front;

    if (edge <= 0.0f && height >= edge) {
        depth = radius - height;
        normal.x = RPUtlDirMath::VEC3_Z.x;
        normal.y = RPUtlDirMath::VEC3_Z.y;
        normal.z = RPUtlDirMath::VEC3_Z.z;
    } else {
        return;
    }

    if (pBall->Collide(&normal, depth, 0.0f, 0.8f)) {
        pBall->mpPlayer = NULL;
        pBall->AddHit(RPTnsBall::EHit_Unk4);

        if (isReal) {
            Break(pBall);
            RPTnsMain::GetInstance()
                ->GetSequenceManager()
                ->mpRuleKabeuchi->NotifyBallEvent(pBall, 11);
        }
    }
}

void RPTnsTargetBoard::Break(RPTnsBall* pBall) {
    static_cast<RPTnsBallSound*>(pBall->mpSoundObject)->StartSound(0, 0);
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x3B);

    mState = EState_Break;
    mTimer = 20;
    mPos.z -= 0.01f;

    nw4r::math::VEC3 diff;
    diff.x = pBall->GetPos().x - mPos.x;
    diff.y = pBall->GetPos().y - mPos.y;
    diff.z = 0.0f;
    f32 dist = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);

    RPUtlDir dir;
    if (0.0f == dist) {
        dir.x.x = RPUtlDirMath::VEC3_X.x;
        dir.x.y = RPUtlDirMath::VEC3_X.y;
        dir.x.z = RPUtlDirMath::VEC3_X.z;
    } else {
        f32 scale = 1.0f / dist;
        dir.x.x = diff.x * scale;
        dir.x.y = diff.y * scale;
        dir.x.z = 0.0f;
    }

    dir.z.x = RPUtlDirMath::VEC3_Z.x;
    dir.z.y = RPUtlDirMath::VEC3_Z.y;
    dir.z.z = RPUtlDirMath::VEC3_Z.z;
    nw4r::math::VEC3Cross(&dir.y, &dir.z, &dir.x);

    if (dist <= 4.25f) {
        mpModel = &mpModels[EModel_BreakCenter];
    } else {
        mpModel = &mpModels[EModel_BreakEdge];
    }

    mpModel->GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0,
                                                 0.0f);
    mpModel->SetTransform(mPos, dir);

    mpModel->Break(pBall);

    nw4r::math::VEC3 pos = pBall->GetPos();
    pos.z = 2.0f;

    RPSysEffect hit("Tns_mato_hit", 0, 0);
    hit.create();
    hit.setPos(pos);
    hit.update();

    RPSysEffect smoke("Tns_mato_break", 0, 0);
    smoke.create();
    smoke.setPos(mPos);
    smoke.update();
}

/******************************************************************************
 *
 * RPTnsTarget
 *
 ******************************************************************************/
RPTnsTarget::RPTnsTarget() {
    mpPool = new RPTnsObjPool<RPTnsTargetBoard>(cBoardNum);

    int i = cBoardNum - 1;
    do {
        mpPool->Get(i)->mpOwner = this;
    } while (--i >= 0);
}

void RPTnsTarget::LoadResource() {
    int i = cBoardNum - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

void RPTnsTarget::OnReset() {
    mpPool->FreeAll();

    int i = cBoardNum - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);

    RPTnsTargetBoard* pBoard = mpPool->Alloc();
    if (pBoard != NULL) {
        nw4r::math::VEC3 pos(0.0f, 17.0f, 1.0f);
        pBoard->Reset();
        pBoard->SetPos(pos);
        mPos.x = pos.x;
        mPos.y = pos.y;
        mPos.z = pos.z;
        mRange = 0.0f;
    }
}

void RPTnsTarget::SubCalc() {
    mpPool->Rewind();

    RPTnsTargetBoard* pBoard;
    while ((pBoard = mpPool->Next()) != NULL) {
        if (pBoard->mState == RPTnsTargetBoard::EState_Break) {
            RPTnsTargetModel* pModel = pBoard->mpModel;
            RPTnsTargetPiece* pPiece = &pModel->mpPieces[pModel->mPieceNum - 1];
            do {
                pPiece->Calc();
            } while (--pPiece >= pModel->mpPieces);
        }
    }
}

void RPTnsTarget::Calc() {
    mpPool->Rewind();

    RPTnsTargetBoard* pBoard;
    while ((pBoard = mpPool->Next()) != NULL) {
        pBoard->Calc();
    }
}

void RPTnsTarget::CalcModel() {
    mpPool->Rewind();

    RPTnsTargetBoard* pBoard;
    while ((pBoard = mpPool->Next()) != NULL) {
        pBoard->mpModel->Entry();
    }
}

void RPTnsTarget::CollideBall(RPTnsBall* pBall, int isReal) {
    mpPool->Rewind();

    RPTnsTargetBoard* pBoard;
    while ((pBoard = mpPool->Next()) != NULL) {
        pBoard->CollideBall(pBall, isReal);
    }
}

void RPTnsTarget::PlaceNext() {
    RPTnsTargetBoard* pBoard = mpPool->Alloc();
    if (pBoard == NULL) {
        return;
    }

    mRange += 3.0f;
    if (mRange > 143.0f) {
        mRange = 143.0f;
    }

    nw4r::math::VEC3 pos;
    f32 minDist = 34.0f;
    minDist *= minDist;

    int i = 100;
    do {
        pos.x = mRange * RPUtlRand::RandSignedF();
        pos.y = 11.0f * RPUtlRand::RandF() + 17.0f;
        pos.z = 1.0f;

        nw4r::math::VEC3 diff;
        diff.x = pos.x - mPos.x;
        diff.y = pos.y - mPos.y;

        if (diff.x * diff.x + diff.y * diff.y >= minDist) {
            break;
        }
    } while (--i >= 0);

    pBoard->Reset();
    pBoard->SetPos(pos);
    mPos.x = pos.x;
    mPos.y = pos.y;
    mPos.z = pos.z;
}

void RPTnsTarget::ReduceRange() {
    mRange = 0.5f * mRange;
}
