#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallPredict.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>

#include <nw4r/math.h>

//! The part in reach starts when the ball is lower than this
static const f32 START_HEIGHT = 15.0f;
//! After the bounce, the part in reach ends when the ball falls below this
static const f32 LOW_HEIGHT = 6.25f;
//! At this distance from the net, the part in reach ends if the ball is lower
//! than END_HEIGHT
static const f32 END_DISTANCE = 160.0f;
static const f32 END_HEIGHT = 20.0f;

/**
 * @brief Destructor
 */
RPTnsBallPredict::~RPTnsBallPredict() {}

/**
 * @brief Constructor
 */
RPTnsBallPredict::RPTnsBallPredict() {}

/**
 * @brief Forgets the path
 */
void RPTnsBallPredict::Reset() {
    mpPoint = &mPoints[0];
    mpStart = NULL;
    mpEnd = NULL;
}

/**
 * @brief Finds the path of a ball, and the part of it that is in reach
 * @details The path ends at the second bounce on the receiver's side.
 *
 * @bug The steps of the points count from this call, but the receivers compare
 * them with RPTnsBall::mStep, which counts from the hit. That only fits when
 * this is called at the hit. RPTnsPlayer::UpdateBallPath also calls it for a
 * ball in flight, when a human's swing ends after the hit and sets the spin.
 * The receivers then expect the ball too early, by the steps since the hit.
 * This happens in normal play.
 *
 * @param pBall Ball. It is back in its old state at the end
 * @param isFarEnd Whether the receiver is at the far end of the court. With the
 * training wall it is always the near end
 */
void RPTnsBallPredict::Calc(RPTnsBall* pBall, BOOL isFarEnd) {
    pBall->Save(NULL);

    int step = 0;
    mpPoint = &mPoints[0];
    int boundNum = 0;
    Point* pRise = NULL;
    BOOL isInCourt = TRUE;
    mpStart = NULL;
    mpEnd = NULL;

    BOOL isWall = RPTnsMain::GetInstance()->GetObjManager()->IsEnable(
        RPTnsObjManager::EObj_Wall);
    if (isWall) {
        isFarEnd = FALSE;
    }
    // The ball must come back from the wall first, if there is one
    BOOL isBack = !isWall;

    do {
        step++;

        // Whether the ball is still on the side that it comes from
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

        // Move the ball, and look for a bounce and the wall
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
            // The part in reach starts
            if (mpStart == NULL && pBall->mPos.y < START_HEIGHT) {
                mpStart = mpPoint;
            }

            // Remember when the ball rises to LOW_HEIGHT after the bounce
            if (pRise == NULL && boundNum == 1 && pBall->mPos.y > LOW_HEIGHT &&
                pBall->mVelocity.y > 0.0f) {
                pRise = mpPoint;
                if (mpStart == NULL) {
                    mpStart = pRise;
                }
            }

            // The part in reach ends
            if (isInCourt && mpEnd == NULL) {
                if (pBall->mPos.z > END_DISTANCE ||
                    pBall->mPos.z < -END_DISTANCE) {
                    if (pBall->mPos.y < END_HEIGHT) {
                        mpEnd = mpPoint;
                        if (mpStart == NULL) {
                            mpStart = mpPoint;
                        }
                    } else {
                        isInCourt = FALSE;
                    }
                } else if (boundNum == 1 && pBall->mPos.y < LOW_HEIGHT &&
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

    // Without a start, use the last point. Without an end, use the point where
    // the ball rises after the bounce, or the last point.
    if (mpStart == NULL) {
        mpStart = mpPoint - 1;
        if (mpStart < &mPoints[0]) {
            mpStart = &mPoints[0];
        }
    }

    if (mpEnd == NULL) {
        if (pRise != NULL) {
            mpEnd = pRise;
        } else {
            mpEnd = mpPoint - 1;
            if (mpEnd < &mPoints[0]) {
                mpEnd = &mPoints[0];
            }
        }
    }

    pBall->Load(NULL);
}

/**
 * @brief Gets a point on the part of the path that is in reach
 * @details It mixes the two points next to t.
 * @bug The weights are the wrong way around. Between two points, the result
 * goes back from the later one to the earlier one while t grows. The error is
 * at most one step of the ball.
 *
 * @param t Ratio, 0 for the start and 1 for the end
 * @param[out] pPos Position
 * @param[out] pStep Number of steps until the ball is there
 */
void RPTnsBallPredict::GetPoint(f32 t, nw4r::math::VEC3* pPos,
                                f32* pStep) {
    int num = mpEnd - mpStart;
    if (num < 0) {
        num = 0;
    }

    f32 idx = num * t;
    int i = idx;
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
