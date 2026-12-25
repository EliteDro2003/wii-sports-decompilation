#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPole.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleNeraiuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlModel.h>

#include <egg/gfxe.h>

//! Z of the goal, on the court
static const f32 GOAL_Z = -117.0f;
//! Height of the goal and the poles
static const f32 GOAL_HEIGHT = 25.0f;
//! Y of the middle of the goal and the poles
static const f32 GOAL_CENTER_Y = 12.5f;
static const f32 POLE_RADIUS = 1.0f;
//! Width at the start, and the limits
static const f32 WIDTH_MAX = 100.0f;
static const f32 WIDTH_MIN = 10.0f;
//! X that no side of the goal goes past
static const f32 SIDE_LIMIT = 60.0f;
//! Units per frame
static const f32 MOVE_SPEED = 0.2f;
//! Frames in EState_Wait and in EState_Shrink
static const int WAIT_TIME = 300;
static const int SHRINK_TIME = 60;

static const GXColor sColor = {253, 149, 70, 128};
static const GXColor sFlashColor = {0, 64, 255, 128};

RPTnsPole::StateFunc RPTnsPole::sStateFuncs[EState_Max] = {
    &RPTnsPole::StateStop, &RPTnsPole::StateWait, &RPTnsPole::StateShrink,
    &RPTnsPole::StateMove, &RPTnsPole::StateGrow};

static inline bool IsGreaterEqual(f32 a, f32 b) {
    return a >= b;
}

RPTnsPole::RPTnsPole() {
    mpSound = new RPTnsSound();
    mpModels[0] = new RPUtlModel();
    mpModels[1] = new RPUtlModel();
}

/**
 * @brief Loads the effects of the marks and the models of the poles
 */
void RPTnsPole::LoadResource() {
    mpMarks = new RPTnsObjPool<Mark>(cMarkNum);

    int i = mpMarks->GetNum() - 1;
    do {
        Mark* pMark = mpMarks->Get(i);
        pMark->pEffect = new RPSysEffect("Tns_ball_mark", 0, 0);
        pMark->pos.x = RPUtlDirMath::VEC3_ZERO.x;
        pMark->pos.y = RPUtlDirMath::VEC3_ZERO.y;
        pMark->pos.z = RPUtlDirMath::VEC3_ZERO.z;
    } while (--i >= 0);

    void* pFile = RPUtlGameResourceMgr::instance()->GetFile(
        "G3D/tns_pole.brres", RPUtlGameResourceMgr::EArchive_GameCommon);
    u16 handle = RPGrpModelResManager::GetCurrent()->CreateData(
        RPGrpModelResManager::Type_ResFile, pFile);

    i = cPoleNum - 1;
    do {
        RPUtlModel* pModel = mpModels[i];
        pModel->Construct(handle, "tns_pole", 2, -1, 0, 0);

        RPGrpModelAnm* pAnm = pModel->GetModel()->GetModelAnm();
        pAnm->CreateBuffer(RPGrpModelAnm::Anm_Chr, 1);
        pAnm->RegistFromResFile(RPGrpModelAnm::Anm_Chr, 0, handle, "tns_pole");
    } while (--i >= 0);
}

/**
 * @brief Puts the goal in the middle, at its full width
 */
void RPTnsPole::OnReset() {
    mPosX = 0.0f;
    mWidth = WIDTH_MAX;
    mColor = sColor;
    mSpeed = MOVE_SPEED;
    mTimer = 0;
    mFlash = 0.0f;
    SetState(EState_Stop);
    mpMarks->FreeAll();
}

/**
 * @brief Gives the goal back half of the width that it lost
 */
void RPTnsPole::Widen() {
    mGrowWidth = mWidth + 0.5f * (WIDTH_MAX - mWidth);
    SetState(EState_Grow);
}

/**
 * @brief Moves the goal and its poles, and fades the flash and the marks
 */
void RPTnsPole::Calc() {
    // The flash takes 20 frames
    mFlash -= 0.05f;
    if (mFlash < 0.0f) {
        mFlash = 0.0f;
    }
    BlendColor(&mColor, sColor, sFlashColor, mFlash);

    (this->*sStateFuncs[mState])();

    // Poles at both sides. The first one is turned around
    nw4r::math::VEC3& rPos0 = mpModels[0]->mPos;
    rPos0.x = mPosX + 0.5f * mWidth;
    rPos0.y = 0.0f;
    rPos0.z = GOAL_Z;
    RPUtlDir& rDir = mpModels[0]->mDir;
    rDir = RPUtlDirMath::DIR_IDENTITY;
    rDir.x.x = rDir.z.z = -1.0f;

    nw4r::math::VEC3& rPos1 = mpModels[1]->mPos;
    rPos1.x = mPosX - 0.5f * mWidth;
    rPos1.y = 0.0f;
    rPos1.z = GOAL_Z;
    mpModels[1]->mDir = RPUtlDirMath::DIR_IDENTITY;

    mpModels[0]->Calc();
    mpModels[1]->Calc();

    nw4r::math::VEC3 soundPos(mPosX, GOAL_CENTER_Y, GOAL_Z);
    mpSound->set3DPosition(soundPos);

    // A mark goes away after 100 frames, or when the goal gets too narrow
    mpMarks->Rewind();
    Mark* pMark;
    while ((pMark = mpMarks->Next()) != NULL) {
        nw4r::math::VEC3 pos = pMark->pos;
        pMark->alpha += -0.01f;

        if (pMark->alpha <= 0.0f || pos.x > 0.5f * mWidth ||
            pos.x < 0.5f * -mWidth) {
            pMark->alpha = 0.0f;
            pMark->pEffect->forceKill();
            mpMarks->FreeCurrent();
        } else {
            pos.x += mPosX;
            pMark->pEffect->setPos(pos);
            pMark->pEffect->setColor(255, 255, 255,
                                     static_cast<u8>(255.0f * pMark->alpha));
            pMark->pEffect->update();
        }
    }
}

void RPTnsPole::CalcModel() {
    mpModels[0]->Entry();
    mpModels[1]->Entry();
}

/**
 * @brief Changes the state and starts its timer or animation
 *
 * @param state New state, see EState
 */
void RPTnsPole::SetState(int state) {
    mState = state;

    switch (state) {
    case EState_Wait: {
        mTimer = WAIT_TIME;
        break;
    }

    case EState_Shrink: {
        mTimer = SHRINK_TIME;
        int i = cPoleNum - 1;
        do {
            mpModels[i]->GetModel()->GetModelAnm()->Start(
                RPGrpModelAnm::Anm_Chr, 0);
        } while (--i >= 0);
        break;
    }

    case EState_Move: {
        int i = cPoleNum - 1;
        do {
            mpModels[i]->GetModel()->GetModelAnm()->Cancel(
                RPGrpModelAnm::Anm_Chr, 0);
        } while (--i >= 0);
        break;
    }
    }
}

void RPTnsPole::StateStop() {}

void RPTnsPole::StateWait() {
    if (--mTimer <= 0) {
        SetState(EState_Shrink);
    }
}

/**
 * @brief Makes the goal narrower at its side, then turns it around
 */
void RPTnsPole::StateShrink() {
    mWidth -= 0.1f;
    if (mWidth < WIDTH_MIN) {
        mWidth = WIDTH_MIN;
    }

    // The outer pole stays where it is
    if (mSpeed >= 0.0f) {
        mPosX = SIDE_LIMIT - 0.5f * mWidth;
    } else {
        mPosX = -SIDE_LIMIT + 0.5f * mWidth;
    }

    if (--mTimer <= 0) {
        mSpeed *= -1.0f;
        SetState(EState_Move);
    }
}

/**
 * @brief Moves the goal until it gets to a side
 */
void RPTnsPole::StateMove() {
    mPosX += mSpeed;
    f32 half = 0.5f * mWidth;

    if (mPosX > SIDE_LIMIT - half) {
        mPosX = SIDE_LIMIT - half;
        SetState(EState_Wait);
    } else if (mPosX < -SIDE_LIMIT + half) {
        mPosX = -SIDE_LIMIT + half;
        SetState(EState_Wait);
    }
}

/**
 * @brief Makes the goal wider, up to mGrowWidth
 */
void RPTnsPole::StateGrow() {
    mWidth += 0.5f;
    if (mWidth > mGrowWidth) {
        mWidth = mGrowWidth;
        SetState(EState_Move);
    }

    f32 half = 0.5f * mWidth;
    if (mPosX > SIDE_LIMIT - half) {
        mPosX = SIDE_LIMIT - half;
    } else if (mPosX < -SIDE_LIMIT + half) {
        mPosX = -SIDE_LIMIT + half;
    }
}

/**
 * @brief Draws the goal. The models of the poles are drawn by themselves
 */
void RPTnsPole::DrawAfterBall() {
    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 pos(mPosX, GOAL_CENTER_Y, GOAL_Z);
    nw4r::math::VEC3 scale(mWidth, GOAL_HEIGHT, 2.0f);
    RPUtlDirMath::MakeMtx(&mtx, pos, RPUtlDirMath::DIR_IDENTITY, scale);

    EGG::DrawGX::BeginDrawCube();
    EGG::DrawGX::SetZMode(EGG::DrawGX::ZMODE_XLU);
    EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_CUBE, mtx, mColor);
}

/**
 * @brief Tests a ball against the goal
 *
 * @details MATCH: this function can't be const.
 *
 * @param pPos Position of the ball
 * @param radius Radius of the ball
 * @return Result, see EGoal
 */
int RPTnsPole::CheckGoal(const nw4r::math::VEC3* pPos, f32 radius) {
    nw4r::math::VEC3 pos;
    pos.x = pPos->x - mPosX;
    pos.y = pPos->y;
    pos.z = pPos->z - GOAL_Z;

    if (pos.z >= 0.0f) {
        return EGoal_None;
    }
    if (pos.z <= -1.0f - radius - 1.0f) {
        return EGoal_Pass;
    }

    // Between the poles
    f32 half = 0.5f * mWidth - POLE_RADIUS;
    if (pos.x >= half) {
        return EGoal_None;
    }
    if (pos.x <= -half) {
        return EGoal_None;
    }

    // EGoal_Hit, or EGoal_None when the ball is above the goal
    return !IsGreaterEqual(pos.y, GOAL_HEIGHT + radius);
}

/**
 * @brief Tests whether a position is further away than the goal
 */
BOOL RPTnsPole::IsBehindGoal(const nw4r::math::VEC3* pPos) const {
    return !IsGreaterEqual(pPos->z, GOAL_Z);
}

/**
 * @brief Tests a ball against one of the poles
 *
 * @param pPolePos Center of the pole
 * @param pBallPos Position of the ball
 * @param radius Radius of the ball
 * @param[out] pNormal Direction from the pole to the ball, without a height
 * @param[out] pDepth How deep the ball is in the pole
 * @return Whether they touch. If not, the outputs do not change
 */
BOOL RPTnsPole::CollidePole(const nw4r::math::VEC3* pPolePos,
                            const nw4r::math::VEC3* pBallPos, f32 radius,
                            nw4r::math::VEC3* pNormal, f32* pDepth) const {
    nw4r::math::VEC3 dist;
    dist.x = pBallPos->x - pPolePos->x;
    dist.y = pBallPos->y - pPolePos->y;
    dist.z = pBallPos->z - pPolePos->z;

    if (dist.y >= GOAL_CENTER_Y + radius) {
        return FALSE;
    }

    f32 length = nw4r::math::FSqrt(dist.x * dist.x + dist.z * dist.z);
    if (length >= POLE_RADIUS + radius) {
        return FALSE;
    }

    pNormal->x = dist.x;
    pNormal->y = 0.0f;
    pNormal->z = dist.z;
    if (!RPUtlDirMath::Normalize(pNormal, *pNormal)) {
        pNormal->x = RPUtlDirMath::VEC3_Z.x;
        pNormal->y = RPUtlDirMath::VEC3_Z.y;
        pNormal->z = RPUtlDirMath::VEC3_Z.z;
    }

    *pDepth = POLE_RADIUS + radius - length;
    return TRUE;
}

/**
 * @brief Blends two colors
 *
 * @param[out] pOut Result
 * @param rA Color when t is 0
 * @param rB Color when t is 1
 * @param t Ratio
 */
void RPTnsPole::BlendColor(GXColor* pOut, const GXColor& rA, const GXColor& rB,
                           f32 t) {
    f32 s = 1.0f;
    s -= t;
    pOut->r = static_cast<u8>(s * rA.r + t * rB.r);
    pOut->g = static_cast<u8>(s * rA.g + t * rB.g);
    pOut->b = static_cast<u8>(s * rA.b + t * rB.b);
    pOut->a = static_cast<u8>(s * rA.a + t * rB.a);
}

// MATCH: CollideBall needs these two getters, with the named local in each.
// They may have been members with an assert.
static inline RPTnsRuleNeraiuchi* GetRule() {
    RPTnsRuleNeraiuchi* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->mpRuleNeraiuchi;
    return pRule;
}

static inline const nw4r::math::VEC3& GetBallPos(const RPTnsBall* pBall) {
    const nw4r::math::VEC3& rPos = pBall->mPos;
    return rPos;
}

/**
 * @brief Tests a ball against the poles and the goal
 *
 * @param pBall Ball
 * @param isReal Whether this is not a prediction of the ball's path
 */
void RPTnsPole::CollideBall(RPTnsBall* pBall, int isReal) {
    if (!isReal) {
        return;
    }

    RPTnsRuleNeraiuchi* pRule = GetRule();
    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mSize.radius;

    const nw4r::math::VEC3& rBallPos = GetBallPos(pBall);
    nw4r::math::VEC3 normal;
    f32 depth;
    nw4r::math::VEC3 polePos;
    polePos.y = GOAL_CENTER_Y;
    polePos.z = GOAL_Z;

    polePos.x = mPosX + 0.5f * mWidth;
    BOOL isHit = CollidePole(&polePos, &rBallPos, radius, &normal, &depth);
    polePos.x = mPosX - 0.5f * mWidth;
    isHit |= CollidePole(&polePos, &rBallPos, radius, &normal, &depth);

    // The ball bounces off a pole
    if (isHit && pBall->Collide(&normal, depth, 0.0f, 1.0f)) {
        if (pBall->mState != RPTnsBall::EState_Dead) {
            static_cast<RPTnsSound*>(pBall->mpSoundObject)
                ->startSound(static_cast<unsigned int>(SE_TR_Hit_OK_Area_Pole),
                             0);
            pRule->StartTimer();
        }
        pBall->AddHit(RPTnsBall::EHit_Pole);
    }

    // A ball counts only once in the goal
    if (pBall->mState != RPTnsBall::EState_Dead &&
        !(pBall->mHitHistory & RPTnsBall::EHit_Goal)) {
        int goal = CheckGoal(&rBallPos, radius);

        if (goal == EGoal_Hit) {
            pBall->AddHit(RPTnsBall::EHit_Goal);
            mFlash = 1.0f;
            pRule->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_Target);

            // Sparks and a mark on the front of the goal
            nw4r::math::VEC3 pos = pBall->mPos;
            pos.z = -116.0f;

            RPSysEffect effect("Tns_ball_spark", 0, 0);
            effect.create();
            effect.setPos(pos);
            effect.update();

            pos.x -= mPosX;
            Mark* pMark = mpMarks->Alloc();
            if (pMark != NULL) {
                pMark->Start(pos);
            }
        } else if (goal == EGoal_Pass) {
            pRule->NotifyBallEvent(pBall, RPTnsRuleBase::EEvent_MissTarget);
        }
    }
}

/**
 * @brief Shows the mark
 *
 * @param rPos Position, with X relative to the goal
 */
void RPTnsPole::Mark::Start(const nw4r::math::VEC3& rPos) {
    pEffect->create();
    pos.x = rPos.x;
    pos.y = rPos.y;
    pos.z = rPos.z;
    alpha = 1.0f;
}

/**
 * @brief Starts to move the goal, to the side of the player's racket hand
 */
void RPTnsPole::Start() {
    SetState(EState_Move);

    if (RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0)->mpData
            ->mHand != 0) {
        mSpeed = -MOVE_SPEED;
    } else {
        mSpeed = MOVE_SPEED;
    }
}
