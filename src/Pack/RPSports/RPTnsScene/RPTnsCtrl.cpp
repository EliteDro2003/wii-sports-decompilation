#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <nw4r/math.h>

RPTnsCtrl::ServeParam RPTnsCtrl::sServeParams[] = {{15.0f, 2.0f, TRUE},
                                                   {0.0f, 0.0f, FALSE}};
RPTnsCtrl::ServeParam* RPTnsCtrl::spServeParam = &sServeParams[EServe_Normal];

// By the distance of the ball from the net, the height of the shot, the power
// and the height of the ball. The three entries of each are for 0, 0.5 and 1
static RPTnsCtrl::ShotSpeed sShotSpeeds[3][3][3][3] = {
    {
        {
            {{0.2f, 0.3f}, {0.4f, 0.1f}, {0.4f, -0.1f}},
            {{0.3f, 0.4f}, {0.65f, 0.075f}, {0.75f, -0.05f}},
            {{0.35f, 0.45f}, {0.8f, 0.1f}, {0.95f, -0.1f}},
        },
        {
            {{0.2f, 0.35f}, {0.3f, 0.15f}, {0.4f, -0.05f}},
            {{0.3f, 0.4f}, {0.65f, 0.1f}, {0.7f, -0.05f}},
            {{0.35f, 0.45f}, {0.7f, 0.15f}, {0.9f, -0.05f}},
        },
        {
            {{0.2f, 0.45f}, {0.2f, 0.4f}, {0.15f, 0.3f}},
            {{0.25f, 0.5f}, {0.25f, 0.4f}, {0.26f, 0.35f}},
            {{0.4f, 0.5f}, {0.45f, 0.4f}, {0.4f, 0.35f}},
        },
    },
    {
        {
            {{0.6f, 0.24f}, {0.93f, 0.1f}, {0.65f, 0.05f}},
            {{0.75f, 0.22f}, {0.925f, 0.115f}, {0.94f, 0.02f}},
            {{0.98f, 0.22f}, {1.0f, 0.1f}, {1.0f, -0.025f}},
        },
        {
            {{0.5f, 0.3f}, {0.55f, 0.175f}, {0.6f, 0.075f}},
            {{0.68f, 0.27f}, {0.775f, 0.19f}, {0.8f, 0.08f}},
            {{0.81f, 0.29f}, {0.9f, 0.2f}, {0.93f, 0.13f}},
        },
        {
            {{0.325f, 0.525f}, {0.35f, 0.45f}, {0.35f, 0.35f}},
            {{0.42f, 0.55f}, {0.45f, 0.5f}, {0.5f, 0.375f}},
            {{0.55f, 0.525f}, {0.575f, 0.45f}, {0.55f, 0.4f}},
        },
    },
    {
        {
            {{0.9f, 0.26f}, {0.91f, 0.19f}, {0.9f, 0.12f}},
            {{1.18f, 0.23f}, {1.15f, 0.16f}, {1.22f, 0.08f}},
            {{1.3f, 0.22f}, {1.4f, 0.15f}, {1.4f, 0.08f}},
        },
        {
            {{0.7f, 0.35f}, {0.75f, 0.25f}, {0.75f, 0.2f}},
            {{0.87f, 0.32f}, {0.9f, 0.27f}, {0.92f, 0.2f}},
            {{0.9f, 0.37f}, {0.93f, 0.31f}, {0.95f, 0.27f}},
        },
        {
            {{0.45f, 0.6f}, {0.5f, 0.5f}, {0.5f, 0.4f}},
            {{0.58f, 0.6f}, {0.6f, 0.5f}, {0.65f, 0.45f}},
            {{0.7f, 0.55f}, {0.7f, 0.5f}, {0.7f, 0.45f}},
        },
    },
};

/**
 * @brief Constructor
 */
RPTnsCtrl::RPTnsCtrl() : mpPlayer(NULL), mPower(0.0f) {}

/**
 * @brief Serves the tossed ball
 *
 * @details A ball that is hit higher flies faster and flatter. A hit at the top
 * of the highest toss makes a fast serve, which leaves a smoke trail.
 */
void RPTnsCtrl::OnServe(RPTnsBall* pBall) {
    f32 height = pBall->mPos.y / 30.0f;
    if (height > 1.0f) {
        height = 1.0f;
    } else if (height < 0.0f) {
        height = 0.0f;
    }

    f32 rnd = RPUtlRand::RandSignedF();
    f32 deg = spServeParam->angleRange * rnd + spServeParam->angle;
    f32 angle = deg * RPUtlDirMath::DEG_TO_RAD;

    // The rule tells the half that the server stands in: 0 for the right one.
    // The serve goes to the other side
    nw4r::math::VEC3 velocity;
    if (RPTnsMain::GetInstance()
            ->GetSequenceManager()
            ->GetRule()
            ->mServeSide == 0) {
        velocity.x = -nw4r::math::SinRad(angle);
    } else {
        velocity.x = nw4r::math::SinRad(angle);
    }
    velocity.z = -nw4r::math::CosRad(angle);

    f32 speedY;
    f32 speed;
    if (spServeParam->isRocketEnable && height > 0.98f) {
        pBall->mFlags |= RPTnsBall::EFlag_FastServe | RPTnsBall::EFlag_Smoke;
        speedY = -0.185f;
        speed = 1.95f;
    } else {
        speedY = -0.38f * height + 0.4f;
        speed = 0.5f * height + 0.6f;
    }

    velocity.x *= speed;
    velocity.y = speedY;
    velocity.z *= speed;

    mpPlayer->Mirror(&velocity, &velocity);
    pBall->Serve(&velocity, mpPlayer);
}

/**
 * @brief Gets the direction of a shot
 *
 * @details The ball leaves at a right angle to the racket, so an early hit goes
 * to one side and a late one to the other. The direction is then pulled to the
 * front.
 *
 * @param[out] pOut Direction, without height
 * @param swingAngle Angle of the racket at the hit, in radians
 * @param pitch Pitch of the racket at the hit, in radians. It is beyond
 * 90 or -90 degrees when the ball is on the other side of the body
 * @param side Side of the swing, RPTnsPlayer::ESide
 * @param pBallPos Position of the ball
 */
void RPTnsCtrl::CalcShotDir(nw4r::math::VEC3* pOut, f32 swingAngle,
                            f32 pitch, int side,
                            const nw4r::math::VEC3* pBallPos) {
    BOOL isOtherSide = FALSE;
    pOut->y = 0.0f;

    if (pitch < -NW4R_MATH_PI / 2 || NW4R_MATH_PI / 2 < pitch) {
        isOtherSide = TRUE;
    }

    if (side == RPTnsPlayer::ESide_Right) {
        pOut->x = -nw4r::math::CosRad(swingAngle);
        pOut->z = -nw4r::math::SinRad(swingAngle);
    } else {
        pOut->x = nw4r::math::CosRad(swingAngle);
        pOut->z = nw4r::math::SinRad(swingAngle);
        pitch = -pitch;
    }

    if (isOtherSide) {
        pOut->x = -pOut->x;
    }

    // Balls far from the net and balls above the player go straighter
    f32 t = nw4r::math::FAbs(pBallPos->z) / 60.0f;
    if (pitch > 0.0f) {
        t += 0.1f * (1.0f - nw4r::math::CosRad(pitch));
    }

    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }

    pOut->z -= 1.4f * t + 0.1f;

    if (!RPUtlDirMath::Normalize(pOut, *pOut)) {
        pOut->x = pOut->y = 0.0f;
        pOut->z = -1.0f;
    }
}

/**
 * @brief Shoots a ball at a speed that suits its position
 *
 * @param pBall Ball
 * @param pDir Direction in the player's own half
 * @param power Power (0-1)
 * @param height Height of the shot (0-1), where 1 is a lob
 */
void RPTnsCtrl::Shot(RPTnsBall* pBall, const nw4r::math::VEC3* pDir,
                     f32 power, f32 height) {
    const RPTnsPlayer::Ability& rAbility = mpPlayer->mAbility;

    // Fit both into the range that the player is able to do
    power = power * (rAbility.powerMax - rAbility.powerMin) + rAbility.powerMin;
    height =
        height * (rAbility.heightMax - rAbility.heightMin) + rAbility.heightMin;

    // From 0 at 10 units from the net to 1 a little behind the baseline
    f32 ballZ = (nw4r::math::FAbs(pBall->mPos.z) - 10.0f) / 115.0f;
    if (ballZ < 0.0f) {
        ballZ = 0.0f;
    } else if (ballZ > 1.15f) {
        ballZ = 1.15f;
    }

    f32 ballY = pBall->mPos.y / 20.0f;
    if (ballY < 0.0f) {
        ballY = 0.0f;
    } else if (ballY > 1.0f) {
        ballY = 1.0f;
    }

    ShotSpeed speed = CalcShotSpeed(ballZ, height, power, ballY);

    nw4r::math::VEC3 velocity;
    velocity.x = pDir->x * speed.horizontal;
    velocity.y = speed.vertical;
    velocity.z = pDir->z * speed.horizontal;

    mpPlayer->Mirror(&velocity, &velocity);
    pBall->Shoot(&velocity, mpPlayer);
}

/**
 * @brief Interpolates the table of shot speeds
 *
 * @param ballZ Distance of the ball from the net (0-1.15). Above 1, the table
 * is extrapolated
 * @param height Height of the shot (0-1)
 * @param power Power (0-1)
 * @param ballY Height of the ball (0-1)
 * @return Horizontal and vertical speed
 */
RPTnsCtrl::ShotSpeed RPTnsCtrl::CalcShotSpeed(f32 ballZ, f32 height, f32 power,
                                              f32 ballY) {
    f32 values[4];
    f32 ratios[4];
    int indices[4][2];
    ShotSpeed speeds[2][2][2][2];

    values[0] = ballZ;
    values[1] = height;
    values[2] = power;
    values[3] = ballY;

    // Find the two table entries around each value
    int i = 3;
    do {
        if (values[i] > 0.5f) {
            indices[i][0] = 1;
            indices[i][1] = 2;
            ratios[i] = 2.0f * (values[i] - 0.5f);
        } else {
            indices[i][0] = 0;
            indices[i][1] = 1;
            ratios[i] = 2.0f * values[i];
        }
    } while (--i >= 0);

    int j, k, l;

    // Copy the 16 corners
    l = 1;
    do {
        k = 1;
        do {
            j = 1;
            do {
                i = 1;
                do {
                    ShotSpeed& rDst = speeds[i][j][k][l];
                    const ShotSpeed& rSrc =
                        sShotSpeeds[indices[0][i]][indices[1][j]]
                                   [indices[2][k]][indices[3][l]];
                    rDst.horizontal = rSrc.horizontal;
                    rDst.vertical = rSrc.vertical;
                } while (--i >= 0);
            } while (--j >= 0);
        } while (--k >= 0);
    } while (--l >= 0);

    // Interpolate one value at a time. First the height of the ball
    k = 1;
    do {
        j = 1;
        do {
            i = 1;
            do {
                ShotSpeed& r0 = speeds[i][j][k][0];
                ShotSpeed& r1 = speeds[i][j][k][1];
                r0.horizontal =
                    ratios[3] * (r1.horizontal - r0.horizontal) + r0.horizontal;
                r0.vertical =
                    ratios[3] * (r1.vertical - r0.vertical) + r0.vertical;
            } while (--i >= 0);
        } while (--j >= 0);
    } while (--k >= 0);

    // The power
    j = 1;
    do {
        i = 1;
        do {
            ShotSpeed& r0 = speeds[i][j][0][0];
            ShotSpeed& r1 = speeds[i][j][1][0];
            r0.horizontal =
                ratios[2] * (r1.horizontal - r0.horizontal) + r0.horizontal;
            r0.vertical = ratios[2] * (r1.vertical - r0.vertical) + r0.vertical;
        } while (--i >= 0);
    } while (--j >= 0);

    // The height of the shot
    i = 1;
    do {
        ShotSpeed& r0 = speeds[i][0][0][0];
        ShotSpeed& r1 = speeds[i][1][0][0];
        r0.horizontal =
            ratios[1] * (r1.horizontal - r0.horizontal) + r0.horizontal;
        r0.vertical = ratios[1] * (r1.vertical - r0.vertical) + r0.vertical;
    } while (--i >= 0);

    // The distance of the ball from the net
    ShotSpeed& r0 = speeds[0][0][0][0];
    ShotSpeed& r1 = speeds[1][0][0][0];
    r0.horizontal = ratios[0] * (r1.horizontal - r0.horizontal) + r0.horizontal;
    r0.vertical = ratios[0] * (r1.vertical - r0.vertical) + r0.vertical;

    return speeds[0][0][0][0];
}
