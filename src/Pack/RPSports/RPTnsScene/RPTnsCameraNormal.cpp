#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraNormal.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPUtility/RPUtlViewClipper.h>

RPTnsCameraNormal::RPTnsCameraNormal() : mFlags(0) {
    mpViewClipper = new RPUtlViewClipper();
}

void RPTnsCameraNormal::OnReset() {
    mFlags = EFlag_FollowBall | EFlag_UpdateBall;
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mBlendType = EBlend_Direct;
    if (mpManager->mId == 1) {
        mDir.x.x = -1.0f;
        mDir.z.z = -1.0f;
    }
    mServeRate = 0.0f;
    mBallPos = RPUtlDirMath::VEC3_ZERO;
    mBallVelocityZ = 0.0f;
    mBallRate = 0.0f;
}

void RPTnsCameraNormal::OnEnter() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    if (mpManager->mId == 1) {
        mDir.x.x = -1.0f;
        mDir.z.z = -1.0f;
    }
    mBlend = 0.0f;
    mBlendSpeed = 0.0f;
    mBlendTarget = 0.0f;
    mBallPos = RPUtlDirMath::VEC3_ZERO;
    mBallVelocityZ = 0.0f;
    mBallRate = 0.0f;
    CalcGoal(&mPos, &mDir);

    f32 slope = nw4r::math::FAbs(mDir.z.y);
    f32 dist = 100.0f;
    if (slope > 0.0f) {
        dist = mPos.y / slope;
    }
    mLookPos.x = mPos.x - mDir.z.x * dist;
    mLookPos.y = mPos.y - mDir.z.y * dist;
    mLookPos.z = mPos.z - mDir.z.z * dist;
}

void RPTnsCameraNormal::Calc() {}

void RPTnsCameraNormal::OnCalcView() {
    RPTnsBall* pBall =
        RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
    if (pBall != NULL) {
        if (0.0f == pBall->mVelocity.z && 0.0f == mBallVelocityZ) {
            mBallRate = 1.0f;
        } else if (mBallVelocityZ * pBall->mVelocity.z <= 0.0f) {
            mBallRate = 0.0f;
        } else {
            mBallRate += 0.02f;
            if (mBallRate > 1.0f) {
                mBallRate = 1.0f;
            }
        }
        mBallVelocityZ = pBall->mVelocity.z;
    } else {
        mBallRate = 0.0f;
    }

    nw4r::math::VEC3 pos;
    RPUtlDir dir;
    CalcGoal(&pos, &dir);
    RPUtlDirMath::Lerp(&mDir, mDir, dir, 0.1f);

    f32 rate;
    if (mFlags & EFlag_FollowBall) {
        f32 speedRate;
        if (pBall == NULL) {
            speedRate = mBallSpeedRate = 0.0f;
        } else {
            speedRate = mBallSpeedRate +=
                0.05f * (pBall->mSpeedRate - mBallSpeedRate);
        }
        rate = 0.05f + (0.15f - 0.05f) * speedRate;
    } else {
        rate = 0.05f;
    }

    mPos.x += rate * (pos.x - mPos.x);
    mPos.y += rate * (pos.y - mPos.y);
    mPos.z += rate * (pos.z - mPos.z);
}

void RPTnsCameraNormal::CalcGoal(nw4r::math::VEC3* pPos, RPUtlDir* pDir) {
    f32 pitch = 0.0f;
    int side = mpManager->mId;

    if (!RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit) {
        RPTnsRuleBase* pRule =
            RPTnsMain::GetInstance()->GetSequenceManager()->GetRule();
        RPTnsPlayerManager* pManager =
            RPTnsMain::GetInstance()->GetPlayerManager();
        RPTnsPlayer* pPlayer1 = pManager->GetPlayer(pRule->mPlayers[1]);
        RPTnsPlayer* pPlayer3 = pManager->GetPlayer(pRule->mPlayers[3]);
        int kind1 = pPlayer1->mCtrlKind;
        int kind3 = pPlayer3->mCtrlKind;
        if (kind1 == 1 || kind3 == 1) {
            side = 1;
        }
    }

    f32 wide;
    f32 narrow;
    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD) {
        wide = 0.9f;
        narrow = 0.8f;
    } else {
        wide = 0.95f;
        narrow = 0.85f;
    }

    f32 left;
    f32 right;
    if (side == 0) {
        left = narrow;
        right = wide;
    } else {
        left = wide;
        right = narrow;
    }

    const RPGrpScreen* pScreen = mpManager->mpView->GetScreen();
    mpViewClipper->SetFrustum(pScreen->GetWidth(),
                              pScreen->GetHeight(), mFovy,
                              pScreen->GetNearZ(), pScreen->GetFarZ(), left,
                              right, 0.75f, 0.75f);

    RPTnsRuleBase* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->GetRule();
    int back;
    int front;
    if (side == 0) {
        back = pRule->mPlayers[2];
        front = pRule->mPlayers[0];
    } else {
        back = pRule->mPlayers[3];
        front = pRule->mPlayers[1];
    }

    RPTnsPlayerManager* pManager = RPTnsMain::GetInstance()->GetPlayerManager();
    if (!pManager->GetPlayer(back)->mIsActive) {
        back = front;
    }
    if (!pManager->GetPlayer(front)->mIsActive) {
        front = back;
    }
    RPTnsPlayer* pBack = pManager->mpPlayers[back];
    RPTnsPlayer* pFront = pManager->mpPlayers[front];

    nw4r::math::VEC3 target;
    RPTnsBall* pBall = pFront->GetBall();
    if (pBall == NULL) {
        target = RPUtlDirMath::VEC3_ZERO;
    } else {
        f32 speedRate = pBall->mSpeedRate;
        pBall->Predict(static_cast<int>(30.0f * mBallRate * speedRate),
                       &target, NULL);
    }

    if (mFlags & EFlag_UpdateBall) {
        mBallPos.x += mBallRate * (target.x - mBallPos.x);
        mBallPos.y += mBallRate * (target.y - mBallPos.y);
        mBallPos.z += mBallRate * (target.z - mBallPos.z);
    }
    target = mBallPos;

    // Start close to the front player
    if (side == 0) {
        pPos->z = 100.0f + pFront->mPos.z;
    } else {
        pPos->z = pFront->mPos.z - 100.0f;
    }
    pPos->y = 62.5f;
    pPos->x = pFront->mPos.x;

    nw4r::math::MTX34 rot;
    nw4r::math::VEC3 dir;
    if (side == 0) {
        dir.y = 0.0f;
        dir.x = 0.0f;
        dir.z = 1.0f;
        nw4r::math::MTX34RotXYZDeg(&rot, -20.0f, 0.0f, 0.0f);
    } else {
        dir.y = 0.0f;
        dir.x = 0.0f;
        dir.z = -1.0f;
        nw4r::math::MTX34RotXYZDeg(&rot, 20.0f, 0.0f, 0.0f);
    }
    nw4r::math::VEC3Transform(&pDir->z, &rot, &dir);
    pDir->y.z = 0.0f;
    pDir->y.x = 0.0f;
    pDir->y.y = 1.0f;
    nw4r::math::VEC3Cross(&pDir->x, &pDir->y, &pDir->z);
    nw4r::math::VEC3Normalize(&pDir->x, &pDir->x);
    nw4r::math::VEC3Cross(&pDir->y, &pDir->z, &pDir->x);

    // Move until the players and the ball are in the view
    int lastSide = -1;
    int count = 0;
    while (TRUE) {
        count++;
        if (count > 700) {
            break;
        }

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34 viewMtx;
        nw4r::math::VEC3 normal;
        RPUtlDirMath::MakeMtx(&mtx, *pPos, *pDir);
        RPUtlDirMath::InverseRigid(&viewMtx, mtx);

        mpViewClipper->SetSphere(viewMtx, target, -1.25f);
        BOOL isBallOut = FALSE;
        int ballSide = -1;
        BOOL isAbove = FALSE;
        BOOL isBelow = FALSE;
        int result;
        while ((mFlags & EFlag_FollowBall) &&
               (result = mpViewClipper->Test(&normal, NULL)) !=
                   RPUtlViewClipper::RESULT_INSIDE) {
            switch (result) {
            case RPUtlViewClipper::RESULT_PLANE_1: {
                isAbove = TRUE;
                break;
            }
            case RPUtlViewClipper::RESULT_PLANE_3: {
                isBelow = TRUE;
                break;
            }
            case RPUtlViewClipper::RESULT_PLANE_2: {
                isBallOut = TRUE;
                ballSide = 1;
                break;
            }
            case RPUtlViewClipper::RESULT_PLANE_0: {
                isBallOut = TRUE;
                ballSide = 0;
                break;
            }
            }
        }

        nw4r::math::VEC3 pos;
        pos = pFront->mPos;
        pos.y += 6.5f;
        BOOL isFrontOut = FALSE;
        int frontSide = -1;
        mpViewClipper->SetSphere(viewMtx, pos, -6.5f);
        while ((result = mpViewClipper->Test(&normal, NULL)) !=
               RPUtlViewClipper::RESULT_INSIDE) {
            switch (result) {
            case RPUtlViewClipper::RESULT_PLANE_2: {
                isFrontOut = TRUE;
                frontSide = 1;
                break;
            }
            case RPUtlViewClipper::RESULT_PLANE_0: {
                isFrontOut = TRUE;
                frontSide = 0;
                break;
            }
            }
        }

        pos = pBack->mPos;
        pos.y += 6.5f;
        BOOL isBackOut = FALSE;
        int backSide = -1;
        mpViewClipper->SetSphere(viewMtx, pos, -6.5f);
        while ((result = mpViewClipper->Test(&normal, NULL)) !=
               RPUtlViewClipper::RESULT_INSIDE) {
            switch (result) {
            case RPUtlViewClipper::RESULT_PLANE_2: {
                isBackOut = TRUE;
                backSide = 1;
                break;
            }
            case RPUtlViewClipper::RESULT_PLANE_0: {
                isBackOut = TRUE;
                backSide = 0;
                break;
            }
            }
        }

        if (isAbove) {
            pitch += 0.02f;
            nw4r::math::MTX34RotXYZDeg(&rot, pitch, 0.0f, 0.0f);
            RPUtlDirMath::MultLocal(pDir, *pDir, rot);
            if (!isBelow && !isBallOut && !isFrontOut && !isBackOut) {
                continue;
            }
        } else if (!isBelow && !isBallOut && !isFrontOut && !isBackOut) {
            break;
        }

        int moveSide;
        // Move back if the targets are out on both sides
        if (isBelow) {
            goto back;
        }
        if (isBallOut) {
            int other = ballSide ^ 1;
            if (isFrontOut && frontSide == other) {
                goto back;
            }
            if (isBackOut && backSide == other) {
                goto back;
            }
            moveSide = ballSide;
        } else if (isFrontOut) {
            int other = frontSide ^ 1;
            if (isBackOut && backSide == other) {
                goto back;
            }
            moveSide = frontSide;
        } else {
            moveSide = backSide;
        }
        if ((moveSide ^ 1) == lastSide) {
            goto back;
        }

        lastSide = moveSide;
        if ((moveSide ^ side) == 0) {
            pPos->x -= 0.5f;
        } else {
            pPos->x += 0.5f;
        }
        continue;

    back:
        pPos->x += 0.15f * pDir->z.x;
        pPos->y += 0.15f * pDir->z.y;
        pPos->z += 0.15f * pDir->z.z;
    }

    if (mFlags & EFlag_ServeView) {
        if (RPTnsMain::GetInstance()->GetSequenceManager()->GetRule()->mState ==
            1) {
            mServeRate = 1.0f;
        } else {
            mServeRate -= 0.005f;
            if (mServeRate < 0.0f) {
                mServeRate = 0.0f;
            }
        }

        f32 dist;
        f32 angle;
        if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD &&
            RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit) {
            dist = 0.0f;
            angle = 3.2f;
        } else {
            dist = 21.0f;
            angle = 5.0f;
        }

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotXYZDeg(&mtx, angle * mServeRate, 0.0f, 0.0f);
        RPUtlDirMath::MultLocal(pDir, *pDir, mtx);

        dist = mServeRate * dist;
        pPos->z += pDir->z.z >= 0.0f ? dist : -dist;
    }
}

inline void RPTnsCameraNormal::GetViewLinear(nw4r::math::VEC3* pPos,
                                             RPUtlDir* pDir, f32* pFovy) {
    const RPTnsCameraBase* pPrevious = mpManager->mpPrevious;
    const nw4r::math::VEC3& rPrevPos = pPrevious->mPos;
    const RPUtlDir& rPrevDir = pPrevious->mDir;
    f32 prevFovy = pPrevious->mFovy;
    const nw4r::math::VEC3& rPos = mPos;
    const RPUtlDir& rDir = mDir;
    f32 fovy = mFovy;
    if (mBlendTarget < 1.0f) {
        mBlendTarget += 0.04f;
        if (mBlendTarget > 1.0f) {
            mBlendTarget = 1.0f;
        }
    }
    mBlend += 0.1f * (mBlendTarget - mBlend);

    nw4r::math::VEC3Lerp(pPos, &rPrevPos, &rPos, mBlend);
    RPUtlDirMath::Lerp(pDir, rPrevDir, rDir, mBlend);
    *pFovy = prevFovy + mBlend * (fovy - prevFovy);
}

void RPTnsCameraNormal::GetView(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                                f32* pFovy) {
    switch (mBlendType) {
    case EBlend_None: {
        RPTnsCameraBase::GetView(pPos, pDir, pFovy);
        break;
    }

    case EBlend_Linear: {
        GetViewLinear(pPos, pDir, pFovy);
        break;
    }

    case EBlend_Direct: {
        GetViewDirect(pPos, pDir, pFovy);
        break;
    }

    case EBlend_Target: {
        GetViewTarget(pPos, pDir, pFovy);
        break;
    }
    }
}

void RPTnsCameraNormal::GetViewDirect(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                                      f32* pFovy) {
    const nw4r::math::VEC3* pPrevPos;
    const RPTnsCameraBase* pPrevious = mpManager->mpPrevious;
    pPrevPos = &pPrevious->mPos;
    const RPUtlDir& rPrevDir = pPrevious->mDir;
    f32 prevFovy = pPrevious->mFovy;
    const nw4r::math::VEC3& rPos = mPos;
    const RPUtlDir& rDir = mDir;
    f32 fovy = mFovy;

    mBlendSpeed += 0.005f;
    if (mBlendSpeed > 0.02f) {
        mBlendSpeed = 0.02f;
    }
    mBlendTarget += mBlendSpeed;
    if (mBlendTarget > 1.0f) {
        mBlendTarget = 1.0f;
    }
    mBlend += 0.15f * (mBlendTarget - mBlend);

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &rPos, pPrevPos);
    f32 sign = nw4r::math::VEC3Dot(&rPrevDir.x, &diff) >= 0.0f ? 1.0f : -1.0f;
    f32 prevLength = -500.0f;
    f32 length = 100.0f * sign;

    nw4r::math::VEC3 prevTangent;
    nw4r::math::VEC3 tangent;
    nw4r::math::VEC3Scale(&prevTangent, &rPrevDir.y, prevLength);
    nw4r::math::VEC3Scale(&tangent, &rDir.x, length);
    RPUtlDirMath::Hermite(pPos, *pPrevPos, rPos, prevTangent, tangent, mBlend);

    nw4r::math::VEC3 prevTarget;
    prevTarget.x = pPrevPos->x - 350.0f * rPrevDir.z.x;
    prevTarget.y = pPrevPos->y - 350.0f * rPrevDir.z.y;
    prevTarget.z = pPrevPos->z - 350.0f * rPrevDir.z.z;
    nw4r::math::VEC3 ownTarget;
    ownTarget.x = rPos.x - 350.0f * rDir.z.x;
    ownTarget.y = rPos.y - 350.0f * rDir.z.y;
    ownTarget.z = rPos.z - 350.0f * rDir.z.z;
    nw4r::math::VEC3 target;
    target.x = prevTarget.x + mBlend * (ownTarget.x - prevTarget.x);
    target.y = prevTarget.y + mBlend * (ownTarget.y - prevTarget.y);
    target.z = prevTarget.z + mBlend * (ownTarget.z - prevTarget.z);

    pDir->z.x = pPos->x - target.x;
    pDir->z.y = pPos->y - target.y;
    pDir->z.z = pPos->z - target.z;
    if (!RPUtlDirMath::Normalize(&pDir->z, pDir->z)) {
        pDir->z = RPUtlDirMath::VEC3_Z;
    }

    // Lean to the side at first
    nw4r::math::VEC3 up;
    up.x = 0.5f + mBlend;
    if (up.x > 1.0f) {
        up.x = 1.0f;
    }
    f32 square = up.x * up.x;
    up.x = 0.1f * (square - 1.0f);
    up.y = 1.0f;
    up.z = 0.0f;
    nw4r::math::VEC3Normalize(&pDir->y, &up);
    nw4r::math::VEC3Cross(&pDir->x, &pDir->y, &pDir->z);
    if (!RPUtlDirMath::Normalize(&pDir->x, pDir->x)) {
        pDir->x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&pDir->y, &pDir->z, &pDir->x);

    f32 rate = 2.0f * mBlend;
    if (rate > 1.0f) {
        rate = 1.0f;
    }
    *pFovy = prevFovy + rate * (fovy - prevFovy);
}

void RPTnsCameraNormal::GetViewTarget(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                                      f32* pFovy) {
    const RPTnsCameraBase* pPrevious = mpManager->mpPrevious;
    const nw4r::math::VEC3& rPrevPos = pPrevious->mPos;
    const RPUtlDir& rPrevDir = pPrevious->mDir;
    f32 prevFovy = pPrevious->mFovy;
    const nw4r::math::VEC3& rPos = mPos;
    const RPUtlDir& rDir = mDir;
    f32 fovy = mFovy;

    mBlendSpeed += 0.0005f;
    if (mBlendSpeed > 1.0f) {
        mBlendSpeed = 1.0f;
    }
    mBlendTarget += mBlendSpeed;
    if (mBlendTarget > 1.0f) {
        mBlendTarget = 1.0f;
    }
    mBlend += 0.15f * (mBlendTarget - mBlend);
    if (mBlend > 0.999f) {
        mBlendType = EBlend_Direct;
    }

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &rPos, &rPrevPos);
    f32 sign = nw4r::math::VEC3Dot(&rPrevDir.x, &diff) >= 0.0f ? 1.0f : -1.0f;
    f32 prevLength = -150.0f;
    f32 length = 150.0f * sign;

    nw4r::math::VEC3 prevTangent;
    nw4r::math::VEC3 tangent;
    nw4r::math::VEC3Scale(&prevTangent, &rPrevDir.x, prevLength);
    nw4r::math::VEC3Scale(&tangent, &rDir.x, length);
    RPUtlDirMath::Hermite(pPos, rPrevPos, rPos, prevTangent, tangent, mBlend);

    nw4r::math::VEC3 target;
    target.x = pPrevious->mLookPos.x +
               mBlend * (mLookPos.x - pPrevious->mLookPos.x);
    target.y = pPrevious->mLookPos.y +
               mBlend * (mLookPos.y - pPrevious->mLookPos.y);
    target.z = pPrevious->mLookPos.z +
               mBlend * (mLookPos.z - pPrevious->mLookPos.z);
    pDir->z.x = pPos->x - target.x;
    pDir->z.y = pPos->y - target.y;
    pDir->z.z = pPos->z - target.z;
    if (!RPUtlDirMath::Normalize(&pDir->z, pDir->z)) {
        pDir->z = RPUtlDirMath::VEC3_Z;
    }
    pDir->y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&pDir->x, &pDir->y, &pDir->z);
    if (!RPUtlDirMath::Normalize(&pDir->x, pDir->x)) {
        pDir->x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&pDir->y, &pDir->z, &pDir->x);

    f32 rate = 2.0f * mBlend;
    if (rate > 1.0f) {
        rate = 1.0f;
    }
    *pFovy = prevFovy + rate * (fovy - prevFovy);
}
