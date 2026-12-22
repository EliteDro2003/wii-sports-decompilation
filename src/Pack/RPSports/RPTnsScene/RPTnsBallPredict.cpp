#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallPredict.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>

#include <nw4r/math.h>

/**
 * @brief Destructor
 */
RPTnsBallPredict::~RPTnsBallPredict() {}

/**
 * @brief Constructor
 */
RPTnsBallPredict::RPTnsBallPredict() {}

void RPTnsBallPredict::Reset() {
    mpPoint = &mPoints[0];
    mpStart = NULL;
    mpEnd = NULL;
}

void RPTnsBallPredict::Calc(RPTnsBall* pBall, BOOL isFarEnd) {
    pBall->Save(NULL);

    int step = 0;
    mpPoint = &mPoints[0];
    int boundNum = 0;
    Point* pPeak = NULL;
    BOOL isInCourt = TRUE;
    mpStart = NULL;
    mpEnd = NULL;

    BOOL isWall = RPTnsMain::GetInstance()->GetObjManager()->IsEnable(
        RPTnsObjManager::EObj_Wall);
    if (isWall) {
        isFarEnd = FALSE;
    }
    BOOL isBack = !isWall;

    do {
        step++;

        BOOL isOtherSide = FALSE;
        if (isFarEnd) {
            if (pBall->mPos.z > 0.0f) {
                isOtherSide = TRUE;
            }
        } else {
            if (pBall->mPos.z < 0.0f) {
                isOtherSide = TRUE;
            }
        }

        pBall->Step(FALSE);

        if ((pBall->mHitFlags & RPTnsBall::EHit_Ground) && !isOtherSide) {
            if (++boundNum == 2) {
                break;
            }
        }

        if (pBall->mHitFlags & RPTnsBall::EHit_Stop) {
            isBack = TRUE;
        }

        if (!isOtherSide && isBack) {
            if (mpStart == NULL && pBall->mPos.y < 15.0f) {
                mpStart = mpPoint;
            }

            if (pPeak == NULL && boundNum == 1 && pBall->mPos.y > 6.25f &&
                pBall->mVelocity.y > 0.0f) {
                pPeak = mpPoint;
                if (mpStart == NULL) {
                    mpStart = pPeak;
                }
            }

            if (isInCourt && mpEnd == NULL) {
                if (pBall->mPos.z > 160.0f || pBall->mPos.z < -160.0f) {
                    if (pBall->mPos.y < 20.0f) {
                        mpEnd = mpPoint;
                        if (mpStart == NULL) {
                            mpStart = mpPoint;
                        }
                    } else {
                        isInCourt = FALSE;
                    }
                } else if (boundNum == 1 && pBall->mPos.y < 6.25f &&
                           pBall->mVelocity.y < 0.0f) {
                    mpEnd = mpPoint;
                }
            }
        }

        nw4r::math::VEC3& rPos = mpPoint->pos;
        rPos.x = pBall->mPos.x;
        rPos.y = pBall->mPos.y;
        rPos.z = pBall->mPos.z;
        mpPoint->step = step;
        mpPoint++;
    } while (mpPoint <= &mPoints[cPointNum - 1]);

    if (mpStart == NULL) {
        mpStart = mpPoint - 1;
        if (mpStart < &mPoints[0]) {
            mpStart = &mPoints[0];
        }
    }

    if (mpEnd == NULL) {
        if (pPeak != NULL) {
            mpEnd = pPeak;
        } else {
            mpEnd = mpPoint - 1;
            if (mpEnd < &mPoints[0]) {
                mpEnd = &mPoints[0];
            }
        }
    }

    pBall->Load(NULL);
}

void RPTnsBallPredict::GetPoint(f32 t, nw4r::math::VEC3* pPos,
                                f32* pStep) {
    int num = mpEnd - mpStart;
    if (num < 0) {
        num = 0;
    }

    f32 idx = num * t;
    int i = idx;
    // NOTE: The game uses these two weights the wrong way around
    f32 r0;
    f32 r1 = idx - i;
    r0 = 1.0f - r1;

    Point* p0 = mpStart + i;
    Point* p1 = p0 + 1;
    if (p1 > mpEnd) {
        p1 = mpEnd;
    }

    pPos->x = p0->pos.x * r1 + p1->pos.x * r0;
    pPos->y = p0->pos.y * r1 + p1->pos.y * r0;
    pPos->z = p0->pos.z * r1 + p1->pos.z * r0;
    *pStep = p0->step * r1 + p1->step * r0;
}
