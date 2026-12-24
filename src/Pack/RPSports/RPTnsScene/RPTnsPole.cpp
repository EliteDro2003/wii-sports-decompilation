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

/**
 * @brief Flags for RPTnsBall::AddHit
 */
enum {
    HIT_POLE = 1 << 5,
    HIT_GOAL = 1 << 7,
};

/**
 * @brief Events for RPTnsRuleBase::NotifyBallEvent
 */
enum {
    EVENT_GOAL_HIT = 11,
    EVENT_GOAL_PASS = 12,
};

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

void RPTnsPole::OnReset() {
    mPosX = 0.0f;
    mWidth = 100.0f;
    mColor = sColor;
    mSpeed = 0.2f;
    mTimer = 0;
    mFlash = 0.0f;
    SetState(EState_Stop);
    mpMarks->FreeAll();
}

void RPTnsPole::Widen() {
    mGrowWidth = mWidth + 0.5f * (100.0f - mWidth);
    SetState(EState_Grow);
}

void RPTnsPole::Calc() {
    mFlash -= 0.05f;
    if (mFlash < 0.0f) {
        mFlash = 0.0f;
    }
    BlendColor(&mColor, sColor, sFlashColor, mFlash);

    (this->*sStateFuncs[mState])();

    nw4r::math::VEC3& rPos0 = mpModels[0]->mPos;
    rPos0.x = mPosX + 0.5f * mWidth;
    rPos0.y = 0.0f;
    rPos0.z = -117.0f;
    RPUtlDir& rDir = mpModels[0]->mDir;
    rDir = RPUtlDirMath::DIR_IDENTITY;
    rDir.x.x = rDir.z.z = -1.0f;

    nw4r::math::VEC3& rPos1 = mpModels[1]->mPos;
    rPos1.x = mPosX - 0.5f * mWidth;
    rPos1.y = 0.0f;
    rPos1.z = -117.0f;
    mpModels[1]->mDir = RPUtlDirMath::DIR_IDENTITY;

    mpModels[0]->Calc();
    mpModels[1]->Calc();

    nw4r::math::VEC3 soundPos(mPosX, 12.5f, -117.0f);
    mpSound->set3DPosition(soundPos);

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

void RPTnsPole::SetState(int state) {
    mState = state;

    switch (state) {
    case EState_Wait: {
        mTimer = 300;
        break;
    }

    case EState_Shrink: {
        mTimer = 60;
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

void RPTnsPole::StateShrink() {
    mWidth -= 0.1f;
    if (mWidth < 10.0f) {
        mWidth = 10.0f;
    }

    // Stay at the side of the wall
    if (mSpeed >= 0.0f) {
        mPosX = 60.0f - 0.5f * mWidth;
    } else {
        mPosX = -60.0f + 0.5f * mWidth;
    }

    if (--mTimer <= 0) {
        mSpeed *= -1.0f;
        SetState(EState_Move);
    }
}

void RPTnsPole::StateMove() {
    mPosX += mSpeed;
    f32 half = 0.5f * mWidth;

    if (mPosX > 60.0f - half) {
        mPosX = 60.0f - half;
        SetState(EState_Wait);
    } else if (mPosX < -60.0f + half) {
        mPosX = -60.0f + half;
        SetState(EState_Wait);
    }
}

void RPTnsPole::StateGrow() {
    mWidth += 0.5f;
    if (mWidth > mGrowWidth) {
        mWidth = mGrowWidth;
        SetState(EState_Move);
    }

    f32 half = 0.5f * mWidth;
    if (mPosX > 60.0f - half) {
        mPosX = 60.0f - half;
    } else if (mPosX < -60.0f + half) {
        mPosX = -60.0f + half;
    }
}

void RPTnsPole::DrawAfterBall() {
    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 pos(mPosX, 12.5f, -117.0f);
    nw4r::math::VEC3 scale(mWidth, 25.0f, 2.0f);
    RPUtlDirMath::MakeMtx(&mtx, pos, RPUtlDirMath::DIR_IDENTITY, scale);

    EGG::DrawGX::BeginDrawCube();
    EGG::DrawGX::SetZMode(EGG::DrawGX::ZMODE_XLU);
    EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_CUBE, mtx, mColor);
}

// Not const: with const, a load moves above the stack frame.
int RPTnsPole::CheckGoal(const nw4r::math::VEC3* pPos, f32 radius) {
    nw4r::math::VEC3 pos;
    pos.x = pPos->x - mPosX;
    pos.y = pPos->y;
    pos.z = pPos->z - -117.0f;

    if (pos.z >= 0.0f) {
        return EGoal_None;
    }
    if (pos.z <= -1.0f - radius - 1.0f) {
        return EGoal_Pass;
    }

    f32 half = 0.5f * mWidth - 1.0f;
    if (pos.x >= half) {
        return EGoal_None;
    }
    if (pos.x <= -half) {
        return EGoal_None;
    }

    return !IsGreaterEqual(pos.y, 25.0f + radius);
}

BOOL RPTnsPole::IsBehindWall(const nw4r::math::VEC3* pPos) const {
    return !IsGreaterEqual(pPos->z, -117.0f);
}

BOOL RPTnsPole::CollidePole(const nw4r::math::VEC3* pPolePos,
                            const nw4r::math::VEC3* pBallPos, f32 radius,
                            nw4r::math::VEC3* pNormal, f32* pDepth) const {
    nw4r::math::VEC3 dist;
    dist.x = pBallPos->x - pPolePos->x;
    dist.y = pBallPos->y - pPolePos->y;
    dist.z = pBallPos->z - pPolePos->z;

    if (dist.y >= 12.5f + radius) {
        return FALSE;
    }

    f32 length = nw4r::math::FSqrt(dist.x * dist.x + dist.z * dist.z);
    if (length >= 1.0f + radius) {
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

    *pDepth = 1.0f + radius - length;
    return TRUE;
}

void RPTnsPole::BlendColor(GXColor* pOut, const GXColor& rA, const GXColor& rB,
                           f32 t) {
    f32 s = 1.0f;
    s -= t;
    pOut->r = static_cast<u8>(s * rA.r + t * rB.r);
    pOut->g = static_cast<u8>(s * rA.g + t * rB.g);
    pOut->b = static_cast<u8>(s * rA.b + t * rB.b);
    pOut->a = static_cast<u8>(s * rA.a + t * rB.a);
}

// TODO: pMark is in r29, the original has it in r27 (26 lines, registers only).
// The original seems to pick the register of pMark after those of pRule and
// rBallPos. Tried without effect: helpers for the poles, the goal, the spark and
// the mark, getters for the rule, the ball and the pool, const pointers, and other
// forms of RPTnsObjPool::Alloc and RPTnsList::PopFront.
// On 2026-12-23: 85 mixes of forms for rBallPos, pRule, isHit and pMark, and two
// match.py permute searches (25,000 forms) with Alloc, PopFront, PushFront, FreeNode
// and Mark::Start as helpers. pMark stayed in r29 in all of the best ones.
// Then about 10,000 combinations of plain forms, none better: inline members
// for the pole tests, the hit pole, the goal, the spark, the mark and the whole
// body, each with other bodies of Alloc, PopFront, PushFront and Start, and with the
// rule, the radius and the ball position as locals, getters or read at each use.
// The callees are not the cause: every mix of the integer and float parameters of
// CollidePole, RPTnsBall::Collide and CheckGoal, with other return types, gives the
// same code.
void RPTnsPole::CollideBall(RPTnsBall* pBall, int isReal) {
    if (!isReal) {
        return;
    }

    RPTnsRuleNeraiuchi* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->mpRuleNeraiuchi;
    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mRadius;

    const nw4r::math::VEC3& rBallPos = pBall->mPos;
    nw4r::math::VEC3 normal;
    f32 depth;
    nw4r::math::VEC3 polePos;
    polePos.y = 12.5f;
    polePos.z = -117.0f;

    polePos.x = mPosX + 0.5f * mWidth;
    BOOL isHit = CollidePole(&polePos, &rBallPos, radius, &normal, &depth);
    polePos.x = mPosX - 0.5f * mWidth;
    isHit |= CollidePole(&polePos, &rBallPos, radius, &normal, &depth);

    if (isHit && pBall->Collide(&normal, depth, 0.0f, 1.0f)) {
        if (pBall->mState != RPTnsBall::EState_Practice) {
            static_cast<RPTnsSound*>(pBall->mpSoundObject)->startSound(32u, 0);
            pRule->StartTimer();
        }
        pBall->AddHit(HIT_POLE);
    }

    if (pBall->mState != RPTnsBall::EState_Practice &&
        !(pBall->mHitHistory & HIT_GOAL)) {
        int goal = CheckGoal(&rBallPos, radius);

        if (goal == EGoal_Hit) {
            pBall->AddHit(HIT_GOAL);
            mFlash = 1.0f;
            pRule->NotifyBallEvent(pBall, EVENT_GOAL_HIT);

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
            pRule->NotifyBallEvent(pBall, EVENT_GOAL_PASS);
        }
    }
}

void RPTnsPole::Mark::Start(const nw4r::math::VEC3& rPos) {
    pEffect->create();
    pos.x = rPos.x;
    pos.y = rPos.y;
    pos.z = rPos.z;
    alpha = 1.0f;
}

void RPTnsPole::Start() {
    SetState(EState_Move);

    // Start towards the side of the player's hand
    if (RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0)->mpData
            ->mHand != 0) {
        mSpeed = -0.2f;
    } else {
        mSpeed = 0.2f;
    }
}
