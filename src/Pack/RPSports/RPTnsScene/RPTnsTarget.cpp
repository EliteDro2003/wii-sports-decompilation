#include <Pack/RPSports/RPTnsScene/RPTnsTarget.h>

#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleKabeuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <nw4r/math.h>

#include <revolution/MTX.h>

#include <cstdio>

// MATCH: The functions are written in reverse address order (-inline deferred).

//! Radius of a target
static const f32 TARGET_RADIUS = 17.0f;
//! Distance from the center of a target to its front face
static const f32 TARGET_FRONT = 1.0f;
//! Z position of a new target, just in front of the wall (Z = 0)
static const f32 TARGET_POS_Z = 1.0f;
//! Lowest Y position of a target. It is also the position of the first one
static const f32 TARGET_MIN_Y = 17.0f;
//! Hits up to this distance from the center use EModel_BreakCenter
static const f32 BREAK_CENTER_RADIUS = 4.25f;

//! Largest value of RPTnsTarget::mRange
static const f32 RANGE_MAX = 143.0f;

//! Part of the speed that a piece keeps in each ball step
static const f32 PIECE_DAMPING = 0.9985f;
//! Largest speed that pushes a piece away from the ball, per ball step
static const f32 PIECE_SPEED_MAX = 0.4f;
//! Largest rotation of a piece that tilts it away from the ball (radians per
//! ball step)
static const f32 PIECE_SPIN_MAX = 0.05f;
//! Largest rotation of a piece around the Z axis (radians per ball step)
static const f32 PIECE_ROLL_MAX = 0.02f;

//! Extra velocity of every piece at full ball speed, away from the wall
static nw4r::math::VEC3 sBreakVelocity(0.0f, 0.0f, 0.05f);
//! Center of the target's texture, in texture coordinates
static nw4r::math::VEC3 sTextureCenter(0.5f, 0.5f, 0.0f);

/******************************************************************************
 *
 * RPTnsTargetPiece
 *
 ******************************************************************************/
RPTnsTargetPiece::RPTnsTargetPiece() {}

/**
 * @brief Clears the position, velocity and orientation of the piece
 * @details The angular velocity keeps its value. Break sets it before its use.
 */
inline void RPTnsTargetPiece::Reset() {
    mPos.x = RPUtlDirMath::VEC3_ZERO.x;
    mPos.y = RPUtlDirMath::VEC3_ZERO.y;
    mPos.z = RPUtlDirMath::VEC3_ZERO.z;
    mVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
    mVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
    mVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
    mDir = RPUtlDirMath::DIR_IDENTITY;
}

/**
 * @brief Moves and turns the flying piece by one ball step
 */
void RPTnsTargetPiece::Calc() {
    mVelocity.x *= PIECE_DAMPING;
    mVelocity.y *= PIECE_DAMPING;
    mVelocity.z *= PIECE_DAMPING;

    mAngularVelocity.x *= PIECE_DAMPING;
    mAngularVelocity.y *= PIECE_DAMPING;
    mAngularVelocity.z *= PIECE_DAMPING;

    // Gravity
    mVelocity.y += -0.006f;

    mPos.x += mVelocity.x;
    mPos.y += mVelocity.y;
    mPos.z += mVelocity.z;

    f32 speed = nw4r::math::VEC3Len(&mAngularVelocity);

    // The angular velocity is in world space, but the rotation is applied in
    // the local space of the piece
    if (speed > 0.0f) {
        nw4r::math::VEC3 axis;
        RPUtlDirMath::WorldToLocal(&axis, mDir, mAngularVelocity);

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotAxisRad(&mtx, &axis, speed);
        RPUtlDirMath::MultLocal(&mDir, mDir, mtx);
    }
}

/**
 * @brief Adds a scaled value to a number
 */
static inline void AddScaled(f32* pDst, f32 x, f32 scale) {
    *pDst += x * scale;
}

/**
 * @brief Makes the piece fly away from the ball
 * @details The push gets stronger with the square of the ball's speed, and
 * weaker with the square of the distance to the ball.
 *
 * @param pBall Ball that broke the target
 */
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
        // The ball gives no direction, so the piece flies up
        mVelocity.z = 0.0f;
        mVelocity.y = PIECE_SPEED_MAX;
        mVelocity.x = 0.0f;
        spin = PIECE_SPIN_MAX;
        roll = PIECE_ROLL_MAX;
    } else {
        f32 power = pBall->mSpeedRate * pBall->mSpeedRate / distSq;

        f32 speed = 23.0f * power;
        if (speed > PIECE_SPEED_MAX) {
            speed = PIECE_SPEED_MAX;
        }

        f32 scale = speed / dist;
        mVelocity.x = diff.x * scale;
        mVelocity.y = diff.y * scale;
        mVelocity.z = 0.0f;

        spin = 0.5f * power;
        if (spin > PIECE_SPIN_MAX) {
            spin = PIECE_SPIN_MAX;
        }

        roll = 0.7f * power;
        if (roll > PIECE_ROLL_MAX) {
            roll = PIECE_ROLL_MAX;
        }
    }

    AddScaled(&mVelocity.x, sBreakVelocity.x, pBall->mSpeedRate);
    AddScaled(&mVelocity.y, sBreakVelocity.y, pBall->mSpeedRate);
    AddScaled(&mVelocity.z, sBreakVelocity.z, pBall->mSpeedRate);

    // Tilt around the axis that is in the plane of the target, at a right angle
    // to the push
    nw4r::math::VEC3 axis;
    nw4r::math::VEC3Cross(&axis, &diff, &RPUtlDirMath::VEC3_Z);
    f32 len = nw4r::math::VEC3Len(&axis);

    if (0.0f == len) {
        nw4r::math::VEC3Scale(&mAngularVelocity, &RPUtlDirMath::VEC3_X,
                              PIECE_SPIN_MAX);
    } else {
        f32 scale = spin / len;
        mAngularVelocity.x = axis.x * scale;
        mAngularVelocity.y = axis.y * scale;
        mAngularVelocity.z = axis.z * scale;
    }

    // Roll outwards: the pieces on both sides turn in opposite directions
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

inline RPGrpModelAnm* RPTnsTargetModel::GetModelAnm() const {
    return GetModel()->GetModelAnm();
}

/**
 * @brief Creates the color animation of the model
 *
 * @param handle Model resource handle
 * @param pName Animation name, the same as the model's
 * @return Animations of the model
 */
inline RPGrpModelAnm* RPTnsTargetModel::LoadColorAnm(u16 handle,
                                                     const char* pName) {
    RPGrpModelAnm* pAnm = GetModelAnm();
    pAnm->CreateBuffer(RPGrpModelAnm::Anm_Clr, 1);
    pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Clr, 0, handle, pName);
    return pAnm;
}

/**
 * @brief Loads the model and creates its pieces
 * @details A model with one joint is a whole target. Any other model has one
 * joint per piece ("parts1", "parts2", ...) and one more that is not a piece.
 *
 * @param pName Model name in tns_mato.brres
 */
void RPTnsTargetModel::Load(const char* pName) {
    RPUtlGameResourceMgr* pGameResMgr = RPUtlGameResourceMgr::instance();
    void* pFile = pGameResMgr->GetFile(
        "G3D/tns_mato.brres", RPUtlGameResourceMgr::EArchive_GameCommon);
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();
    RPGrpHandle handle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);

    Construct(handle, pName, 2, -1, 0, nw4r::g3d::ScnMdl::ANM_TEXSRT);

    int jointNum = GetModel()->GetJointNum();

    if (jointNum == 1) {
        mPieceNum = 1;
        mpPieces = new RPTnsTargetPiece();
        mpPieces->mJoint = 0;

        LoadColorAnm(handle, pName);
    } else {
        mPieceNum = jointNum - 1;
        mpPieces = new RPTnsTargetPiece[mPieceNum];

        int i = mPieceNum - 1;
        do {
            char name[16];
            std::sprintf(name, "parts%d", i + 1);
            u16 joint = GetModel()->GetJointIndex(name);
            mpPieces[i].mJoint = joint;
        } while (--i >= 0);

        // The board sets the frame of this animation itself, to fade the pieces
        RPGrpModelAnm* pAnm = LoadColorAnm(handle, pName);
        pAnm->Start(RPGrpModelAnm::Anm_Clr, 0);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    }

    GetModel()->SetCallback(this);

    // MATCH: The original has this call too, and does not use the result.
    GetModel()->GetMaterial("mato");
}

/**
 * @brief Resets the pieces. The next update takes their pose from the model
 */
inline void RPTnsTargetModel::Reset() {
    RPTnsTargetPiece* pPiece = &mpPieces[mPieceNum - 1];
    do {
        pPiece->Reset();
    } while (--pPiece >= mpPieces);

    mState = EState_Init;
}

/**
 * @brief Makes every piece fly away from the ball
 *
 * @param pBall Ball that broke the target
 */
inline void RPTnsTargetModel::Break(RPTnsBall* pBall) {
    RPTnsTargetPiece* pPiece = &mpPieces[mPieceNum - 1];
    do {
        pPiece->Break(pBall);
    } while (--pPiece >= mpPieces);

    // Translucent draw priority (an intact target has 8)
    mpModel->SetPriorityXlu(9);
}

/**
 * @brief Turns the target's texture against the orientation of the model
 * @details The texture coordinates turn around the center and are scaled by
 * 1 / 0.9. The board turns the broken models towards the ball, so this probably
 * keeps the picture upright (guess).
 */
void RPTnsTargetModel::CalcEffectMtx() {
    RPGrpModelMaterial* pMaterial = mpModel->GetMaterial("mato");
    // MATCH: Without the const on the pointer, two saved registers swap in the
    // functions that inline this one.
    nw4r::math::MTX34* const pEffectMtx = pMaterial->GetEffectMtx(1);

    nw4r::math::MTX34 light;
    C_MTXLightOrtho(light, 0.9f, -0.9f, -0.9f, 0.9f, 1.0f, 1.0f, 0.5f, 0.5f);

    nw4r::math::MTX34 pose;
    RPUtlDirMath::MakeMtx(&pose, sTextureCenter, mDir);
    nw4r::math::MTX34 inverse;
    RPUtlDirMath::InverseRigid(&inverse, pose);
    PSMTXConcat(light, inverse, *pEffectMtx);

    pMaterial->SetSyncFlags(RPGrpModelMaterial::ESyncFlag_ResTexSrt);
}

/**
 * @brief Places the model and takes the pose of the pieces from it
 *
 * @param rPos Position
 * @param rDir Orientation
 */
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
    // This calls EditWorldMtx, which copies the pose in EState_Init
    mpModel->Calc();

    mState = EState_Move;
    CalcEffectMtx();

    // Only the whole target plays its color animation by itself
    if (mPieceNum == 1) {
        GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, 0);
    }

    // Translucent draw priority
    mpModel->SetPriorityXlu(8);
}

/**
 * @brief Copies the pose between the joints of the model and the pieces
 * @details The state gives the direction: from the joints to the pieces in
 * EState_Init, and from the pieces to the joints in EState_Move.
 *
 * @param pModel Model that is being updated
 */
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

// MATCH: This stays a call in RPTnsTarget::LoadResource only while its size for
// the inliner is over 512. It is 513, most of it from RPTnsTargetModel::Load.
// Keep LoadColorAnm, both model getters and the locals in Load.
void RPTnsTargetBoard::LoadResource() {
    GetModel(EModel_Whole)->Load("tns_mato_a");
    GetModel(EModel_BreakCenter)->Load("tns_mato_b");
    GetModel(EModel_BreakEdge)->Load("tns_mato_c");
}

/**
 * @brief Makes the target whole again, at the origin
 */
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

    // EModel_Whole
    mpModel = mpModels;
}

inline void RPTnsTargetBoard::SetPos(const nw4r::math::VEC3& rPos) {
    mPos.x = rPos.x;
    mPos.y = rPos.y;
    mPos.z = rPos.z;
    mpModel->SetTransform(mPos, RPUtlDirMath::DIR_IDENTITY);
}

/**
 * @brief Fades the pieces of a broken target out, then frees the target
 * @details It frees the board that the pool's iterator is on, so only call it
 * while RPTnsTarget::Calc iterates over the pool.
 */
inline void RPTnsTargetBoard::CalcState() {
    switch (mState) {
    case EState_Break: {
        if (--mTimer <= 0) {
            mAlpha -= 0.08f;

            if (mAlpha < 0.0f) {
                mAlpha = 0.0f;
                mpOwner->mpPool->FreeCurrent();
            }

            mpModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0,
                                             1.0f - mAlpha);
        }
        break;
    }

    case EState_Idle:
    case EState_Active: {
        break;
    }
    }
}

/**
 * @brief Updates the state and the model, once per frame
 */
inline void RPTnsTargetBoard::Calc() {
    CalcState();
    mpModel->Calc();
}

/**
 * @brief Bounces a ball off the front of the target, which breaks it
 * @details The edge does not bounce the ball. A ball that hits the target is
 * marked, so that the wall behind ignores it in the same step.
 *
 * @param pBall Ball
 * @param isReal Whether this is not a prediction. A prediction does not break
 * the target
 */
void RPTnsTargetBoard::CollideBall(RPTnsBall* pBall, BOOL isReal) {
    if (!IsHittable()) {
        return;
    }

    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mSize.radius;
    f32 front = TARGET_FRONT + mPos.z;

    if (pBall->GetPos().z >= front + radius) {
        return;
    }

    nw4r::math::VEC3 diff;
    diff.x = pBall->GetPos().x - mPos.x;
    diff.y = pBall->GetPos().y - mPos.y;
    f32 depth;
    nw4r::math::VEC3 normal;
    f32 dist = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);

    if (dist >= TARGET_RADIUS + radius) {
        return;
    }

    // Both are relative to the front face: how far the ball's center is outside
    // the rim, and how far it is in front
    f32 edge = dist - TARGET_RADIUS;
    f32 height = pBall->GetPos().z - front;

    // The center is over the face, and not deeper behind it than it is far from
    // the rim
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
        pBall->AddHit(RPTnsBall::EHit_Target);

        if (isReal) {
            Break(pBall);
            RPTnsMain::GetInstance()
                ->GetSequenceManager()
                ->mpRuleKabeuchi->NotifyBallEvent(
                    pBall, RPTnsRuleBase::EEvent_Target);
        }
    }
}

/**
 * @brief Breaks the target: plays the sounds and effects, and shows the pieces
 * @details The model of the pieces depends on how close to the center the ball
 * hit.
 *
 * @param pBall Ball that hit the target
 */
void RPTnsTargetBoard::Break(RPTnsBall* pBall) {
    static_cast<RPTnsSound*>(pBall->mpSoundObject)
        ->startSound(static_cast<unsigned int>(SE_TR_TARGET_CRUSH), 0);
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(SE_TR_KANSEI_TARGET_CRUSH);

    mState = EState_Break;
    mTimer = 20;
    // The reason for this small step towards the wall is unknown
    mPos.z -= 0.01f;

    nw4r::math::VEC3 diff;
    diff.x = pBall->GetPos().x - mPos.x;
    diff.y = pBall->GetPos().y - mPos.y;
    diff.z = 0.0f;
    f32 dist = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);

    // Turn the X axis of the model towards the ball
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

    if (dist <= BREAK_CENTER_RADIUS) {
        mpModel = GetModel(EModel_BreakCenter);
    } else {
        mpModel = GetModel(EModel_BreakEdge);
    }

    mpModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0, 0.0f);
    mpModel->SetTransform(mPos, dir);

    mpModel->Break(pBall);

    nw4r::math::VEC3 pos = pBall->GetPos();
    pos.z = 2.0f;

    RPSysEffect hitEffect("Tns_mato_hit", 0, 0);
    hitEffect.create();
    hitEffect.setPos(pos);
    hitEffect.update();

    RPSysEffect breakEffect("Tns_mato_break", 0, 0);
    breakEffect.create();
    breakEffect.setPos(mPos);
    breakEffect.update();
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

/**
 * @brief Loads the models of every board
 */
void RPTnsTarget::LoadResource() {
    int i = cBoardNum - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Removes every target and places the first one in the middle
 */
void RPTnsTarget::OnReset() {
    mpPool->FreeAll();

    int i = cBoardNum - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);

    RPTnsTargetBoard* pBoard = mpPool->Alloc();
    if (pBoard != NULL) {
        nw4r::math::VEC3 pos(0.0f, TARGET_MIN_Y, TARGET_POS_Z);
        pBoard->Reset();
        pBoard->SetPos(pos);
        mPos.x = pos.x;
        mPos.y = pos.y;
        mPos.z = pos.z;
        mRange = 0.0f;
    }
}

/**
 * @brief Moves the pieces of the broken targets, in each ball step
 */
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

/**
 * @brief Updates the active targets, once per frame
 */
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

/**
 * @brief Places the next target at a random position, after a hit
 * @details The targets spread out: each one can be 3 units further from the
 * middle of the wall than the one before.
 */
void RPTnsTarget::PlaceNext() {
    RPTnsTargetBoard* pBoard = mpPool->Alloc();
    if (pBoard == NULL) {
        return;
    }

    mRange += 3.0f;
    if (mRange > RANGE_MAX) {
        mRange = RANGE_MAX;
    }

    // Look for a position that does not overlap the last target (two radii).
    // While the range is small there is none, and the last try is used.
    nw4r::math::VEC3 pos;
    f32 minDistSq = 34.0f;
    minDistSq *= minDistSq;

    int i = 100;
    do {
        pos.x = mRange * RPUtlRand::RandSignedF();
        pos.y = 11.0f * RPUtlRand::RandF() + TARGET_MIN_Y;
        pos.z = TARGET_POS_Z;

        nw4r::math::VEC3 diff;
        diff.x = pos.x - mPos.x;
        diff.y = pos.y - mPos.y;

        if (diff.x * diff.x + diff.y * diff.y >= minDistSq) {
            break;
        }
    } while (--i >= 0);

    pBoard->Reset();
    pBoard->SetPos(pos);
    mPos.x = pos.x;
    mPos.y = pos.y;
    mPos.z = pos.z;
}

/**
 * @brief Halves the range of the next targets, after a miss
 */
void RPTnsTarget::ReduceRange() {
    mRange = 0.5f * mRange;
}
