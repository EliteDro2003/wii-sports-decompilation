#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>

#include <Pack/RPSports/RPBsbScene/RPBsbAccAnalyzer.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPUtility/RPUtlMath.h>

// NOTE: The names of the static variables are guesses.
//
// Pairs of values belong to RPBsbPitchParam::speed 0 and 1. The ball flies from
// the pitcher to the home base, towards -X and -Z. A positive angle turns it to
// the left of the pitcher.

//! Speed of a pitch per frame, per type
static f32 sSpeeds[RPBsbPitchParam::EType_Max][2] = {
    {3.0f, 4.3428f}, {3.0f, 4.0f}, {2.8f, 4.0f}, {2.8f, 4.0f}};
//! Horizontal angle in radians, per type and course. A curveball or a
//! screwball starts too far to one side, and the spin brings it back.
static f32
    sAngles[RPBsbPitchParam::EType_Max][RPBsbPitchParam::ECourse_Max] = {
        {-0.028f, 0.0f, 0.028f},
        {-0.026f, 0.0f, 0.026f},
        {-0.095f, -0.07f, -0.045f},
        {0.04f, 0.065f, 0.09f}};
//! Y of the direction of a pitch, per type
static f32 sDirY[RPBsbPitchParam::EType_Max][2] = {
    {0.01f, -0.04f}, {0.01f, 0.005f}, {0.055f, -0.02f}, {0.02f, -0.02f}};
//! Time from the release to the change of the pitch (frames), or -1 for none
static f32 sChangeTimes[RPBsbPitchParam::EType_Max][2] = {
    {-1.0f, -1.0f}, {40.0f, 27.0f}, {-1.0f, -1.0f}, {-1.0f, -1.0f}};

// The same for the batting practice (RPBsbConfig::EGameType_Renzoku)
static f32 sRenzokuSpeeds[RPBsbPitchParam::EType_Max][2] = {
    {3.0f, 4.4f}, {3.0f, 3.3f}, {2.8f, 4.0f}, {2.8f, 4.0f}};
static f32
    sRenzokuAngles[RPBsbPitchParam::EType_Max][RPBsbPitchParam::ECourse_Max] = {
        {-0.014f, 0.0f, 0.014f},
        {-0.015f, 0.0f, 0.015f},
        {-0.058f, -0.047f, -0.036f},
        {0.036f, 0.047f, 0.058f}};
static f32 sRenzokuDirY[RPBsbPitchParam::EType_Max][2] = {
    {0.01f, -0.04f}, {0.02f, 0.01f}, {0.02f, -0.01f}, {0.02f, -0.01f}};

// Height errors: how far the bat passes above (positive) or below the ball
//! Range of the random error of a player
static f32 sHeightErrorMin = -0.7f;
static f32 sHeightErrorMax = 1.0f;
//! Largest error of the CPU for a ball over the middle
static f32 sCpuErrorBelow = -0.7f;
static f32 sCpuErrorAbove = 1.0f;
//! Added when a player swings at a splitter in a match
static f32 sSplitterError = 2.2f;
//! Random part of the error of the CPU, before the scale
static f32 sCpuErrorRandom = 0.1f;
//! Timing error of the worst CPU, on top of 1 frame (frames)
static f32 sMissTime = 1.0f;
//! In the home run training the bat always passes below the ball
static f32 sHomerunErrorMin = -0.6f;
static f32 sHomerunErrorMax = -0.3f;
//! Scale of the direction of a home run pitch at level 0, and more for each
//! level. The direction is about 1.4 long, so the ball flies at 3.2 to 3.9 per
//! frame.
static f32 sHomerunSpeed = 2.3f;
static f32 sHomerunSpeedStep = 0.1f;
//! Y of the direction goes down by this for each level
static f32 sHomerunDrop = 0.001f;
//! Angle away from the batter (radians)
static f32 sHomerunAngle = 0.008f;
//! Highest RPBsbPitchParam::speed of the best CPU
static f32 sCpuSpeedMax = 1.4f;
//! Change of the spin per frame, for a spin of 1 and a curve of 1 percent
static f32 sCurveScale = 0.005f;
//! Size of the random part of the direction
static f32 sRandomX = 0.02f;
static f32 sRandomY = 0.01f;
static f32 sRandomZ = 0.02f;
//! Pitches until the CPU gets tired: added for skill 1, and for skill 0
static f32 sTiredStartSkill = 20.0f;
static f32 sTiredStart = 15.0f;
//! Way of the ball from the pitcher to the bat
static f32 sBallDistance = 140.0f;
//! The CPU swings this long before the ball arrives (frames)
static f32 sSwingTime = 10.0f;
//! Random change of that time: up to this in both directions, minus 1 (frames)
static f32 sSwingRandom = 1.5f;
//! A ball that passes this far to the side (Z minus X) is harder to hit. The
//! height error grows from sOffsetMin to sOffsetMax.
static f32 sOffsetMax = 7.0f;
static f32 sOffsetMin = 4.5f;
//! Height errors at these two distances
static f32 sPlayerSideErrorMin = 0.2f;
static f32 sPlayerSideErrorMax = 0.8f;
static f32 sCpuSideErrorMin = 0.6f;
static f32 sCpuSideErrorMax = 1.5f;
//! Scale of the power when the CPU swings weakly
static f32 sWeakSwing = 0.5f;
//! Length of the acceleration that starts the pitch
static f32 sPitchAcc = 2.5f;
//! Time to measure the throw of the player (frames)
static f32 sPitchTime = 15.0f;
//! Measured power of a swing that counts as 0 and as 1
static f32 sPowerMin = 0.4f;
static f32 sPowerMax = 0.9f;
//! Measured power of a throw that gives each higher speed
static f32 sPitchPower1 = 0.7f;
static f32 sPitchPower2 = 0.9f;
static f32 sPitchPower3 = 1.1f;
static f32 sPitchPower4 = 1.2f;
//! Longest prediction of a pitch, in steps
static int sPredictStepNum = 80;
//! Length of a step (frames)
static f32 sPredictStep = 1.0f;
//! X and Z of the point behind the home base where the prediction ends
static f32 sPredictEnd = -5.0f;
//! Size of the random part of the direction in the batting practice
static f32 sRenzokuRandomX = 0.01f;
static f32 sRenzokuRandomY = 0.01f;
static f32 sRenzokuRandomZ = 0.01f;

//! Timing error of the last swing of the CPU (frames), never read
static f32 sSwingOffset;

// The vectors with the name "Unused" are not used
static RPUtlVec3 sUnused0(-1.0f, -0.025f, -0.945f);
static RPUtlVec3 sUnused1(-1.0f, 0.042f, -0.89f);
static RPUtlVec3 sUnused2(2.0f, 0.0f, -2.0f);
static RPUtlVec3 sUnused3(0.0f, 0.0f, 0.0f);
static RPUtlVec3 sUnused4(0.0f, 0.0f, 0.0f);
static RPUtlVec3 sUnused5(0.0f, 0.0f, 0.0f);
//! Direction of an overhand throw, before it is aimed
static RPUtlVec3 sDir(-1.0f, -0.025f, -0.947f);
//! Direction of a side throw
static RPUtlVec3 sSideDir(-1.0f, 0.042f, -0.887f);
static RPUtlVec3 sUnused6(3.2f, 11.3f, 4.0f);
//! Spin of a home run pitch
static RPUtlVec3 sHomerunSpin(2.7f, 0.0f, -2.7f);
static RPUtlVec3 sUnused7(1.0f, -0.2f, 1.0f);
//! Added to the velocity of a splitter when it changes, slows it down
static RPUtlVec3 sSplitterVel[2] = {RPUtlVec3(1.0f, 0.0f, 1.0f),
                                    RPUtlVec3(1.0f, -0.2f, 1.0f)};
//! Spin of a pitch, per type. Y bends it to the side, X and Z bend it up.
static RPUtlVec3 sSpins[RPBsbPitchParam::EType_Max][2] = {
    {RPUtlVec3(1.0f, 0.0f, -1.0f), RPUtlVec3(2.0f, 0.0f, -2.0f)},
    {RPUtlVec3(0.1f, 0.0f, -0.1f), RPUtlVec3(0.1f, 0.0f, -0.1f)},
    {RPUtlVec3(0.0f, 1.0f, 0.0f), RPUtlVec3(1.0f, 2.0f, -1.0f)},
    {RPUtlVec3(1.0f, -1.0f, -1.0f), RPUtlVec3(1.0f, -2.0f, -1.0f)}};

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }
    return x;
}

static inline f32 Lerp(const f32* pRange, f32 t) {
    return pRange[0] + t * (pRange[1] - pRange[0]);
}

/**
 * @brief Gets a random number between -range / 2 and range / 2
 */
static inline f32 RandCentered(const f32& range) {
    return RPUtlMath::RandF(range) - 0.5f * range;
}

/**
 * @brief Gets the skill of the CPU, from 0 to 1
 */
inline f32 RPBsbCpuCtrl::GetSkill() const {
    return Clamp(mpConfig->mSkill, 0.0f, 1.0f);
}

/**
 * @brief Gets how well the CPU still bats, from 1 down to 0
 * @details It drops with every swing: to 0 after 20 swings, or 60 for skill 1.
 */
inline f32 RPBsbCpuCtrl::GetConcentration() const {
    return Clamp(1.0f - mSwingNum / (20.0f + 40.0f * GetSkill()), 0.0f, 1.0f);
}

/**
 * @brief Gets how tired the pitcher is, from 0 to 1
 * @details It gets tired after 15 pitches, or 35 for skill 1. After twice as
 * many it is 1.
 */
inline f32 RPBsbCpuCtrl::GetTiredness() const {
    f32 skill = GetSkill();
    int start = static_cast<int>(skill * sTiredStartSkill + sTiredStart);
    return Clamp(static_cast<f32>(mPitchNum - start) / start, 0.0f, 1.0f);
}

/**
 * @brief Gets how many runs the team is ahead, from 0 to 4
 */
inline int RPBsbCpuCtrl::GetLead() const {
    RPBsbScore* pScore = mpJudge->mpScore;
    int own = pScore->GetTotal(mTeam);
    int lead = own - pScore->GetTotal(mTeam ^ 1);
    if (lead < 0) {
        lead = 0;
    } else if (lead > 4) {
        lead = 4;
    }
    return lead;
}

/**
 * @brief Mirrors a direction and a spin for a left-handed pitcher
 */
static inline void MirrorPitch(RPUtlVec3* pDir, RPUtlVec3* pSpin) {
    pSpin->y *= -1.0f;
    f32 x = pDir->x;
    pDir->x = pDir->z;
    pDir->z = x;
}

/**
 * @brief Gets the part of the height error for a ball that passes to the side
 *
 * @param offset Z minus X of the ball at the bat
 * @param aim Other part of the error, only for the sign
 * @param min Error at sOffsetMin. A ball nearer than this has no error.
 * @param max Error at sOffsetMax and beyond
 */
static inline f32 CalcSideError(f32 offset, f32 aim, f32 min, f32 max) {
    f32 error = 0.0f;
    f32 distance = __fabsf(offset);
    if (distance > sOffsetMin) {
        f32 t = Clamp((distance - sOffsetMin) / (sOffsetMax - sOffsetMin),
                      0.0f, 1.0f);
        error = min + t * (max - min);
        if (aim < 0.0f) {
            error *= -1.0f;
        }
    }
    return error;
}

RPBsbCtrl::~RPBsbCtrl() {}

/**
 * @brief Clears the state and the last pitch for a new game
 */
void RPBsbCtrl::Reset() {
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.speed = 0.0f;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = EState_Idle;
    unk30 = 0;
    mIsPitch = 0;
    mIsPitchStarted = false;
    mIsMistake = false;
}

/**
 * @brief Gets ready for the next pitch
 * @details Both controllers get this call, also the one that bats.
 */
void RPBsbCtrl::PreparePitch() {
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.speed = 0.0f;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = EState_Ready;
    mIsPitchStarted = false;
    mIsMistake = false;
}

/**
 * @brief Sets the pitcher of this team, and the hand and the kind of its throw
 * @details A player pitches overhand until a button changes it.
 */
void RPBsbCtrl::SetPitcher(RPBsbPitcher* pPitcher) {
    mpPitcher = pPitcher;
    mPitch.isLeftHanded = pPitcher->mIsLeftHanded;

    if (pPitcher->mIsCpu == TRUE) {
        if (RPSportsBaseScene::GetInstance()
                ->GetCpuData()
                ->FindBsb(pPitcher->mCpuID)
                ->GetBsbPitchForm() == 0) {
            mPitch.isSideThrow = false;
        } else {
            mPitch.isSideThrow = true;
        }
    }
}

void RPBsbCtrl::SetRole(int isPitch) {
    mIsPitch = isPitch;
    mState = EState_Idle;
}

/**
 * @brief Calculates the velocity and the spin of a pitch
 * @details Everything is calculated for a right-handed pitcher and then
 * mirrored for a left-handed one. A small random change makes each pitch
 * different.
 *
 * @bug The extra curve of a curveball or a screwball has no effect. It goes
 * into nextSpinAcc, which the ball only uses after changeTime. For these two
 * types, changeTime is -1, which means never.
 */
RPBsbPitch RPBsbCtrl::CreatePitch(const RPBsbPitchParam& rParam) {
    f32 t = rParam.speed;
    int type = rParam.type;
    int course = rParam.course;
    u8 isLeftHanded = rParam.isLeftHanded;

    f32 speed = Lerp(sSpeeds[type], t);

    // The arm gives the basic direction
    RPUtlVec3 dir;
    dir = sDir;
    RPUtlVec3 side(0.0f, 0.0f, 0.0f);
    dir.y = Lerp(sDirY[type], t);
    if (rParam.isSideThrow) {
        side = sSideDir - sDir;
    }
    dir += side;
    PSVECNormalize(dir, dir);

    // The mirror below also swaps right and left, so swap them here
    if (isLeftHanded) {
        if (course == RPBsbPitchParam::ECourse_Right) {
            course = RPBsbPitchParam::ECourse_Left;
        } else if (course == RPBsbPitchParam::ECourse_Left) {
            course = RPBsbPitchParam::ECourse_Right;
        }
    }

    // Aim at the course
    f32 angle = sAngles[type][course];
    nw4r::math::MTX34 mtx;
    RPUtlMath::Identity(&mtx);
    RPUtlMath::RotXYZRad(&mtx, 0.0f, angle, 0.0f);
    dir = RPUtlMath::MultVec(mtx, dir);

    RPUtlVec3 spin;
    spin = RPBsbLerp(sSpins[type][0], sSpins[type][1], t);
    f32 changeTime = Lerp(sChangeTimes[type], t);

    if (isLeftHanded) {
        MirrorPitch(&dir, &spin);
    }

    RPUtlVec3 random(0.0f, 0.0f, 0.0f);
    random.x = RandCentered(sRandomX);
    random.y = RandCentered(sRandomY);
    random.z = RandCentered(sRandomZ);
    dir -= random;

    RPBsbPitch pitch;
    pitch.vel = dir * speed;
    pitch.spin = spin;
    pitch.changeTime = changeTime;

    // What happens during the flight
    f32 curve = rParam.curve;
    RPUtlVec3 spinAcc(0.0f, 0.0f, 0.0f);

    switch (type) {
    case RPBsbPitchParam::EType_Curveball:
    case RPBsbPitchParam::EType_Screwball: {
        spinAcc.y = sCurveScale * (spin.y * curve);
        pitch.nextSpinAcc = spinAcc;
        pitch.addVel.x = pitch.addVel.y = pitch.addVel.z = 0.0f;
        break;
    }

    case RPBsbPitchParam::EType_Splitter: {
        pitch.nextSpinAcc.x = pitch.nextSpinAcc.y = pitch.nextSpinAcc.z = 0.0f;
        RPUtlVec3 vel;
        vel = RPBsbLerp(sSplitterVel[0], sSplitterVel[1], t);
        pitch.addVel = vel * (1.0f + 0.01f * curve);
        break;
    }
    }

    return pitch;
}

RPBsbPlayerCtrl::RPBsbPlayerCtrl(RPBsbRemote* pRemote)
    : mpRemote(pRemote), unk48(0), mIsPro(false) {}

RPBsbPlayerCtrl::~RPBsbPlayerCtrl() {}

/**
 * @brief Lets the player pitch
 * @details A fast motion of the remote starts the pitcher. For sPitchTime
 * frames the motion is measured, then the ball gets its velocity. The pitcher
 * lets go of it later (RPBsbPitcher::CalcPitch). There is nothing to do for the
 * batting.
 */
void RPBsbPlayerCtrl::Calc(f32 step) {
    RPBsbBall* pBall = mpBall;
    RPBsbPitch pitch;

    if (mIsPitch == 1 && pBall != NULL) {
        switch (mState) {
        case EState_Idle: {
            break;
        }

        case EState_Ready: {
            SelectPitch();

            RPUtlVec3 acc;
            acc = mpRemote->GetAcc(0);
            if (PSVECMag(acc) > sPitchAcc && IsAccEnabled()) {
                mIsPitchStarted = true;
                pBall->Reset();
                pBall->Show();
                pBall->SetRandomRotation();
                RPBsbPitcher* pPitcher = mpPitcher;
                pPitcher->mpBall = pBall;
                pPitcher->StartPitch(mPitch.isSideThrow);
                mpRemote->mpAccAnalyzer->StartUntilStop(2.0f);
                mTimer = 0.0f;
                mState++;
            }
            break;
        }

        case EState_Throw: {
            if (mTimer > sPitchTime) {
                CalcPitchSpeed(&mPitch);
                TryMistake(&mPitch);
                pitch = CreatePitch(mPitch);
                pBall->SetPitch(pitch);
                mpBall = NULL;
                mState = EState_Idle;
            }
            mTimer += step;
            break;
        }
        }
    }
}

void RPBsbPlayerCtrl::CalcPitch(f32 /* step */) {}

void RPBsbPlayerCtrl::StartGuidePitch() {
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.speed = 0.0f;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = EState_Ready;
    mIsPitchStarted = false;
    mIsMistake = false;
}

RPUtlVec3 RPBsbPlayerCtrl::GetAcc(int age) {
    return mpRemote->GetAcc(age);
}

RPUtlVec3 RPBsbPlayerCtrl::GetAccAt(f32 time) {
    int num = mpRemote->mReadLength;
    int idx = num - static_cast<int>(num * time) - 1;
    if (idx < 0) {
        idx = 0;
    } else if (idx > num - 1) {
        idx = num - 1;
    }
    return GetAcc(idx);
}

/**
 * @brief Finds the first sample of this frame above the limit
 * @details Goes from the oldest sample to the newest. The exact time lies
 * between two samples.
 */
f32 RPBsbPlayerCtrl::GetSwingStart(f32 limit) {
    f32 last = 0.0f;
    f32 result = 99.9f;
    int num = mpRemote->mReadLength;

    for (int i = 0; i < num; i++) {
        f32 z = GetAcc(num - 1 - i).z;
        if (z > limit && IsAccEnabled()) {
            if (i == 0) {
                result = 0.0f;
            } else {
                f32 t;
                if (z - last == 0.0f) {
                    t = 0.5f;
                } else {
                    t = (limit - last) / (z - last);
                }
                t = Clamp(t, 0.0f, 1.0f);

                f32 length = 1.0f / (num - 1);
                result = length * (i - 1) + t * length;
            }
            break;
        }
        last = z;
    }

    return result;
}

void RPBsbPlayerCtrl::StartSwing(const RPUtlVec3& rLimit) {
    mpRemote->mpAccAnalyzer->StartUntilBack(rLimit);
}

f32 RPBsbPlayerCtrl::GetPower() {
    f32 power = mpRemote->mpAccAnalyzer->GetPower();
    return Clamp((power - sPowerMin) / (sPowerMax - sPowerMin), 0.0f, 1.0f);
}

f32 RPBsbPlayerCtrl::GetAverageAccY() {
    return mpRemote->mpAccAnalyzer->GetAverageY();
}

/**
 * @brief Reads the buttons that choose the next pitch
 * @details The arrows choose the course, A and B the type, 1 and 2 the kind of
 * throw. The type is the one of the buttons that are held when the throw
 * starts.
 *
 * @return Chosen course, or -1 without a press of an arrow
 */
int RPBsbPlayerCtrl::SelectPitch() {
    RPBsbRemote* pRemote = mpRemote;
    int course = -1;
    u32 trigger = pRemote->GetTrigger();
    u32 hold = pRemote->GetHold();
    // Two players share the view of the batter, so right and left are swapped
    BOOL isTwoPlayers = mpConfig->mCpuTeam == 0;
    BOOL isChanged = FALSE;

    if (trigger & EGG::cCORE_BUTTON_UP) {
        course = RPBsbPitchParam::ECourse_Center;
        isChanged = TRUE;
    }
    if (trigger & EGG::cCORE_BUTTON_RIGHT) {
        course = RPBsbPitchParam::ECourse_Right;
        if (isTwoPlayers) {
            course = RPBsbPitchParam::ECourse_Left;
        }
        isChanged = TRUE;
    }
    if (trigger & EGG::cCORE_BUTTON_DOWN) {
        course = RPBsbPitchParam::ECourse_Center;
        isChanged = TRUE;
    }
    if (trigger & EGG::cCORE_BUTTON_LEFT) {
        course = RPBsbPitchParam::ECourse_Left;
        if (isTwoPlayers) {
            course = RPBsbPitchParam::ECourse_Right;
        }
        isChanged = TRUE;
    }

    u32 holdA = hold & EGG::cCORE_BUTTON_A;
    int type = RPBsbPitchParam::EType_Fastball;
    if (holdA) {
        type = RPBsbPitchParam::EType_Screwball;
    }
    u32 holdB = hold & EGG::cCORE_BUTTON_B;
    if (holdB) {
        type = RPBsbPitchParam::EType_Curveball;
    }
    if (holdA && holdB) {
        type = RPBsbPitchParam::EType_Splitter;
    }
    mPitch.type = type;

    if (trigger & EGG::cCORE_BUTTON_1) {
        isChanged = TRUE;
        mPitch.isSideThrow = false;
    }
    if (trigger & EGG::cCORE_BUTTON_2) {
        isChanged = TRUE;
        mPitch.isSideThrow = true;
    }

    if (course > -1) {
        mPitch.course = course;
    }
    if (isChanged) {
        StartRumble(4);
    }

    return course;
}

/**
 * @brief Sets the speed of the pitch to one of five steps, from the motion
 */
void RPBsbPlayerCtrl::CalcPitchSpeed(RPBsbPitchParam* pParam) {
    f32 power = mpRemote->mpAccAnalyzer->GetPower();

    int rank;
    if (power > sPitchPower4) {
        rank = 4;
    } else if (power > sPitchPower3) {
        rank = 3;
    } else if (power > sPitchPower2) {
        rank = 2;
    } else {
        rank = power > sPitchPower1;
    }

    const f32 speeds[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
    pParam->speed = speeds[rank];
}

/**
 * @brief Gets a random height error for the swing of a player
 * @details It is between sHeightErrorMin and sHeightErrorMax. Each value in the
 * middle (-0.1 to 0.3) is twice as likely as the others.
 */
static inline f32 RandHeightError() {
    // Four of the 17 steps get two of the 21 numbers
    int idx = RPUtlMath::RandI(21);
    if (idx >= 6 && idx < 14) {
        if (idx >= 10) {
            idx -= 4;
        }
    } else if (idx >= 14) {
        idx -= 4;
    }
    f32 error = 0.1f * idx + sHeightErrorMin + RPUtlMath::RandF(0.1f);
    return Clamp(error, sHeightErrorMin, sHeightErrorMax);
}

/**
 * @details The player has no influence on it, only on the time and the power of
 * the swing. In a match, a splitter makes the bat pass far above the ball.
 */
f32 RPBsbPlayerCtrl::GetHeightError(f32 offset) {
    f32 result = 0.0f;

    switch (mpConfig->mGameType) {
    case RPBsbConfig::EGameType_Vs: {
        f32 error = RandHeightError();
        result = error + CalcSideError(offset, error, sPlayerSideErrorMin,
                                       sPlayerSideErrorMax);
        if (mpRival->mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter) {
            if (result < 0.0f) {
                result *= -1.0f;
            }
            result += sSplitterError;
        }
        break;
    }

    case RPBsbConfig::EGameType_Renzoku: {
        result = RandHeightError();
        if (mpRival->mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter) {
            if (result < 0.0f) {
                result *= -1.0f;
            }
        }
        break;
    }

    case RPBsbConfig::EGameType_Homerun: {
        f32 t = RPUtlMath::RandF(1.0f);
        result = sHomerunErrorMin + t * (sHomerunErrorMax - sHomerunErrorMin);
        break;
    }

    case RPBsbConfig::EGameType_Uchiwake: {
        result = 0.2f;
        break;
    }
    }

    return result;
}

f32 RPBsbPlayerCtrl::GetErrorChance(f32 speed, f32 dist) {
    f32 x = speed * dist;
    if (x < 0.5f) {
        return 0.0f;
    }
    return 0.8f * (x - 0.5f) / 0.5f;
}

f32 RPBsbPlayerCtrl::GetFielderSpeed() {
    return 1.0f;
}

/**
 * @details One splitter out of five becomes a slow straight ball in the middle.
 * Other pitches fail less often against another player (0.1) than against the
 * CPU (0.2). Then a curveball or a screwball that is aimed at the side where it
 * starts goes to the middle.
 *
 * @return Whether the pitch fails. It is also TRUE when nothing had to change.
 */
BOOL RPBsbPlayerCtrl::TryMistake(RPBsbPitchParam* pParam) {
    f32 random = RPUtlMath::RandF(1.0f);

    if (pParam->type == RPBsbPitchParam::EType_Splitter) {
        if (random <= 0.2f) {
            pParam->type = RPBsbPitchParam::EType_Fastball;
            pParam->course = RPBsbPitchParam::ECourse_Center;
            pParam->speed *= 0.4f;
            mIsMistake = true;
            return TRUE;
        }
    } else {
        u8 isLeftHanded = pParam->isLeftHanded;
        f32 limit;
        if (mpConfig->mCpuTeam == 0) {
            limit = 0.1f;
        } else {
            limit = 0.2f;
        }

        if (random <= limit) {
            if (isLeftHanded) {
                // A left-handed curveball starts on the left
                if (pParam->type == RPBsbPitchParam::EType_Curveball &&
                    pParam->course == RPBsbPitchParam::ECourse_Left) {
                    pParam->course = RPBsbPitchParam::ECourse_Center;
                }
                if (pParam->type == RPBsbPitchParam::EType_Screwball &&
                    pParam->course == RPBsbPitchParam::ECourse_Right) {
                    pParam->course = RPBsbPitchParam::ECourse_Center;
                }
            } else {
                if (pParam->type == RPBsbPitchParam::EType_Curveball &&
                    pParam->course == RPBsbPitchParam::ECourse_Right) {
                    pParam->course = RPBsbPitchParam::ECourse_Center;
                }
                if (pParam->type == RPBsbPitchParam::EType_Screwball &&
                    pParam->course == RPBsbPitchParam::ECourse_Left) {
                    pParam->course = RPBsbPitchParam::ECourse_Center;
                }
            }
            return TRUE;
        }
    }

    return FALSE;
}

void RPBsbPlayerCtrl::StartRumble(int time) {
    mpRemote->StartRumble(time);
}

bool RPBsbPlayerCtrl::IsAccEnabled() {
    return true;
}

RPBsbCpuCtrl::RPBsbCpuCtrl()
    : mpJudge(NULL), mpPredictBall(NULL), mSwingStart(0.0f), unk80(0.0f) {
    mpPredictBall = new RPBsbBall();
}

RPBsbCpuCtrl::~RPBsbCpuCtrl() {}

/**
 * @brief Bats or pitches, depending on the role
 */
void RPBsbCpuCtrl::Calc(f32 step) {
    if (mIsPitch == 0) {
        CalcBatting(step);
    } else {
        CalcPitching(step);
    }
}

void RPBsbCpuCtrl::CalcPitch(f32 /* step */) {}

/**
 * @brief Forgets the pitches and swings of the last game
 */
void RPBsbCpuCtrl::Reset() {
    RPBsbCtrl::Reset();
    mPitchNum = 0;
    mSwingNum = 0;
    mHeightError = 0.0f;

    for (int i = 0; i < ECount_Max; i++) {
        mCounts[i] = 0;
    }
}

/**
 * @brief Gets ready for the next pitch, without a swing
 */
void RPBsbCpuCtrl::PreparePitch() {
    mPitch.speed = 0.0f;
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = EState_Ready;
    mIsPitchStarted = false;
    mIsMistake = false;
    mSwingStart = 99.9f;
    unk80 = 0.0f;
}

void RPBsbCpuCtrl::StartGuidePitch() {
    mTimer = 0.0f;
    unk30 = 1;
    mIsPitchStarted = false;
    mIsMistake = false;
}

RPUtlVec3 RPBsbCpuCtrl::GetAcc(int /* age */) {
    RPUtlVec3 acc;
    acc.x = acc.y = acc.z = 0.0f;
    return acc;
}

RPUtlVec3 RPBsbCpuCtrl::GetAccAt(f32 /* time */) {
    RPUtlVec3 acc;
    acc.x = acc.y = acc.z = 0.0f;
    return acc;
}

f32 RPBsbCpuCtrl::GetSwingStart(f32 /* limit */) {
    return mSwingStart;
}

void RPBsbCpuCtrl::StartSwing(const RPUtlVec3& /* rLimit */) {}

/**
 * @brief Gets the power of the swing
 * @details From 0.8 to 1.2, by skill and concentration. When the team is ahead
 * by two runs or more, some swings are half as strong.
 */
f32 RPBsbCpuCtrl::GetPower() {
    f32 skill = GetSkill();
    f32 concentration = GetConcentration();
    f32 power =
        Clamp(0.01f * (120.0f * (concentration * skill)), 0.8f, 1.2f);

    // MATCH: This is GetLead. With a call of it, the order of the instructions
    // changes.
    RPBsbScore* pScore = mpJudge->mpScore;
    int own = pScore->GetTotal(mTeam);
    int lead = own - pScore->GetTotal(mTeam ^ 1);
    if (lead < 0) {
        lead = 0;
    } else if (lead > 4) {
        lead = 4;
    }
    const f32 chances[] = {0.0f, 0.0f, 0.1f, 0.25f, 0.5f};
    if (RPUtlMath::RandF(1.0f) < chances[lead]) {
        power *= sWeakSwing;
    }
    return power;
}

f32 RPBsbCpuCtrl::GetAverageAccY() {
    return 0.0f;
}

/**
 * @details CalcHeightError has chosen the random part when the CPU decided to
 * swing. The bat never passes below a splitter.
 */
f32 RPBsbCpuCtrl::GetHeightError(f32 offset) {
    f32 result = mHeightError + CalcSideError(offset, mHeightError,
                                              sCpuSideErrorMin,
                                              sCpuSideErrorMax);
    if (mpRival->mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter &&
        result < 0.0f) {
        result *= -1.0f;
    }
    return result;
}

f32 RPBsbCpuCtrl::GetErrorChance(f32 /* speed */, f32 /* dist */) {
    return 0.01f * (1.0f + 9.0f * (1.0f - GetSkill()));
}

f32 RPBsbCpuCtrl::GetFielderSpeed() {
    return 0.9f + 0.2f * GetSkill();
}

f32 RPBsbCpuCtrl::GetSweat() {
    return GetTiredness();
}

void RPBsbCpuCtrl::StartRumble(int /* time */) {}

/**
 * @brief Throws the ball
 * @details Never called. The functions below repeat its code.
 */
static inline void ThrowBall(RPBsbBall* pBall, RPBsbPitcher* pPitcher,
                             const RPBsbPitch& rPitch, bool isSideThrow) {
    pBall->Show();
    pBall->SetRandomRotation();
    pBall->SetPitch(rPitch);
    pPitcher->mpBall = pBall;
    pPitcher->StartPitch(isSideThrow);
}

/**
 * @brief Throws a pitch of the home run training
 *
 * @param isLeftHanded Whether the batter is left-handed
 * @param level From 0 to 5, higher is faster
 */
void RPBsbCpuCtrl::SelectPitchHomerun(u8 isLeftHanded, int level) {
    RPBsbPitch pitch;
    mPitch.isBatterLeftHanded = isLeftHanded;
    mPitch.speed = level;
    pitch = CreateHomerunPitch(mPitch);

    RPBsbBall* pBall = mpBall;
    pBall->Show();
    pBall->SetRandomRotation();
    pBall->SetPitch(pitch);
    RPBsbPitcher* pPitcher = mpPitcher;
    pPitcher->mpBall = pBall;
    pPitcher->StartPitch(mPitch.isSideThrow);
}

/**
 * @brief Chooses and throws a pitch of the batting practice
 * @details It gets harder in three steps: slow straight balls in the middle,
 * then every type but a splitter, then every type and higher speeds.
 *
 * @param progress Balls that the player has hit, from 0 to 1 (all)
 */
void RPBsbCpuCtrl::SelectPitchRenzoku(f32 progress) {
    RPBsbPitch pitch;

    if (progress <= 0.333f) {
        mPitch.speed = 0.0f;
        mPitch.type = RPBsbPitchParam::EType_Fastball;
        mPitch.course = RPBsbPitchParam::ECourse_Center;
    } else if (progress <= 0.666f) {
        mPitch.speed = RPUtlMath::RandF(0.2f);
        mPitch.type = RPUtlMath::RandI(RPBsbPitchParam::EType_Max);
        mPitch.course = RPUtlMath::RandI(RPBsbPitchParam::ECourse_Max);
        // Too early for a splitter
        if (mPitch.type == RPBsbPitchParam::EType_Splitter) {
            mPitch.type = RPBsbPitchParam::EType_Fastball;
        }
    } else {
        mPitch.speed = RPUtlMath::RandF(0.9f);
        mPitch.type = RPUtlMath::RandI(RPBsbPitchParam::EType_Max);
        mPitch.course = RPUtlMath::RandI(RPBsbPitchParam::ECourse_Max);
    }

    pitch = CreateRenzokuPitch(mPitch);

    RPBsbBall* pBall = mpBall;
    pBall->Show();
    pBall->SetRandomRotation();
    pBall->SetPitch(pitch);
    RPBsbPitcher* pPitcher = mpPitcher;
    pPitcher->mpBall = pBall;
    pPitcher->StartPitch(mPitch.isSideThrow);
}

/**
 * @brief Throws a pitch of the swing control training
 * @details All pitches are the same.
 */
void RPBsbCpuCtrl::SelectPitchUchiwake() {
    RPBsbPitch pitch;
    pitch = CreateUchiwakePitch(mPitch);

    RPBsbBall* pBall = mpBall;
    pBall->Show();
    pBall->SetRandomRotation();
    pBall->SetPitch(pitch);
    RPBsbPitcher* pPitcher = mpPitcher;
    pPitcher->mpBall = pBall;
    pPitcher->StartPitch(mPitch.isSideThrow);
}

bool RPBsbCpuCtrl::IsAccEnabled() {
    return true;
}

/**
 * @brief Rows of the table in GetPitchValue
 */
enum EPitchValue {
    // Largest RPBsbPitchParam::curve
    EPitchValue_CurveballCurve,
    EPitchValue_ScrewballCurve,
    EPitchValue_SplitterCurve,

    EPitchValue_SplitterSpeed, //!< Extra speed in percent, 0 for every skill
    EPitchValue_TypeChance,    //!< In percent, one row per type
};

/**
 * @brief Gets a value of the CPU's pitching that depends on its skill
 *
 * @param row Row of the table, see EPitchValue
 * @param skill From 0 to 1. The values lie between two columns.
 */
static inline f32 GetPitchValue(int row, f32 skill) {
    const f32 table[8][5] = {{0.0f, 0.0f, 10.0f, 20.0f, 50.0f},
                             {0.0f, 0.0f, 10.0f, 20.0f, 50.0f},
                             {0.0f, 0.0f, 0.0f, 10.0f, 20.0f},
                             {0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
                             {90.0f, 60.0f, 30.0f, 25.0f, 25.0f},
                             {0.0f, 0.0f, 10.0f, 25.0f, 25.0f},
                             {5.0f, 20.0f, 30.0f, 25.0f, 25.0f},
                             {5.0f, 20.0f, 30.0f, 25.0f, 25.0f}};

    f32 pos = 4.0f * skill;
    int idx = static_cast<int>(pos);
    int next = idx;
    f32 t = 0.0f;
    if (idx < 4) {
        next = idx + 1;
        t = pos - idx;
    }

    return table[row][idx] + t * (table[row][next] - table[row][idx]);
}

/**
 * @brief Chooses the extra curve of a breaking ball
 * @details Only the one of a splitter has an effect, see the bug in
 * CreatePitch.
 */
void RPBsbCpuCtrl::ChooseCurve(RPBsbPitchParam* pParam) {
    f32 skill = GetSkill();

    int row;
    if (pParam->type == RPBsbPitchParam::EType_Curveball) {
        row = EPitchValue_CurveballCurve;
    } else if (pParam->type == RPBsbPitchParam::EType_Screwball) {
        row = EPitchValue_ScrewballCurve;
    } else if (pParam->type == RPBsbPitchParam::EType_Splitter) {
        row = EPitchValue_SplitterCurve;
    } else {
        pParam->curve = 0.0f;
        return;
    }

    pParam->curve = RPUtlMath::RandF(GetPitchValue(row, skill));
}

/**
 * @brief Chooses the type of the pitch
 * @details A bad CPU throws nearly only fastballs. A good one throws all types
 * equally often.
 */
void RPBsbCpuCtrl::ChooseType(RPBsbPitchParam* pParam) {
    f32 skill = GetSkill();

    f32 chances[RPBsbPitchParam::EType_Max];
    for (int i = 0; i < RPBsbPitchParam::EType_Max; i++) {
        chances[i] = GetPitchValue(EPitchValue_TypeChance + i, skill);
    }

    f32 random = RPUtlMath::RandF(100.0f);
    f32 sum = 0.0f;
    int type;
    for (type = 0; type < RPBsbPitchParam::EType_Max; type++) {
        sum += chances[type];
        if (random <= sum) {
            break;
        }
    }
    if (type >= RPBsbPitchParam::EType_Max) {
        type = RPBsbPitchParam::EType_Fastball;
    }
    pParam->type = type;
}

/**
 * @brief Chooses the course of the pitch
 * @details The chance of the middle is 0.5 for a good CPU and 0.9 for a bad
 * one. With two balls it is 0.5, and with three balls 0.75 to avoid a walk.
 */
void RPBsbCpuCtrl::ChooseCourse(RPBsbPitchParam* pParam) {
    RPBsbScore* pScore = mpJudge->mpScore;
    f32 skill = GetSkill();
    int balls = pScore->mBallNum;
    f32 random = RPUtlMath::RandF(1.0f);

    f32 chance;
    if (balls == 0 || balls == 1) {
        chance = 0.5f + 0.4f * (1.0f - skill);
    } else {
        chance = balls / 4.0f;
    }

    if (random <= chance) {
        pParam->course = RPBsbPitchParam::ECourse_Center;
    } else if (RPUtlMath::RandI(2) == 0) {
        pParam->course = RPBsbPitchParam::ECourse_Right;
    } else {
        pParam->course = RPBsbPitchParam::ECourse_Left;
    }
}

/**
 * @details A tired pitcher throws an easy ball: slow, straight and in the
 * middle. The chance goes up to 0.9.
 *
 * @return Whether the pitch is such a ball
 */
BOOL RPBsbCpuCtrl::TryMistake(RPBsbPitchParam* pParam) {
    f32 chance = GetTiredness();
    chance *= 0.9f;
    if (RPUtlMath::RandF(1.0f) <= chance) {
        pParam->type = RPBsbPitchParam::EType_Fastball;
        pParam->speed = 0.3f;
        pParam->course = RPBsbPitchParam::ECourse_Center;
        mIsMistake = true;
        return TRUE;
    }
    return FALSE;
}

/**
 * @brief Decides whether to let the pitch pass
 * @details The better the CPU and the higher its concentration, the more often
 * it swings at strikes and lets balls pass. It lets a splitter pass more often
 * when the player has thrown to the middle a lot.
 *
 * @param isStrike Whether the pitch will be a strike
 * @param rParam Pitch of the other team
 */
BOOL RPBsbCpuCtrl::IsTake(BOOL isStrike, const RPBsbPitchParam& rParam) {
    BOOL isSplitter = rParam.type == RPBsbPitchParam::EType_Splitter;
    f32 concentration = GetConcentration();
    f32 skill = GetSkill();

    f32 chance;
    if (isSplitter) {
        int center = mCounts[ECount_CourseCenter];
        int num = mCounts[ECount_CourseRight] +
                  (mCounts[ECount_CourseLeft] + center);
        // Part of the pitches that went to the middle
        f32 ratio = 1.0f;
        if (num != 0) {
            ratio = static_cast<f32>(center) / num;
        }
        chance = concentration * (0.5f + skill);
        chance = 100.0f * (chance * ratio);
    } else if (isStrike) {
        chance = 50.0f * (1.0f - concentration * skill);
    } else {
        chance = 60.0f * (concentration * skill);
    }
    chance = Clamp(chance, 0.0f, 100.0f);

    f32 random = RPUtlMath::RandF(100.0f);
    BOOL isTake = FALSE;
    if (random < chance) {
        isTake = TRUE;
    }
    return isTake;
}

/**
 * @brief Tests whether the pitch will be a strike
 * @details Moves mpPredictBall ahead. The caller has made it a copy of the
 * ball.
 */
BOOL RPBsbCpuCtrl::PredictStrike() {
    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpPredictBall;
    RPBsbJudge* pJudge = mpJudge;
    pPhysics = pBall->mpPhysics;

    for (int i = 0; i < sPredictStepNum; i++) {
        pBall->Calc(sPredictStep);
        if (pJudge->IsStrike(pBall)) {
            return TRUE;
        }

        RPUtlVec3 pos;
        pos = pPhysics->GetPos();
        if (pos.x + pos.z < 2.0f * sPredictEnd) {
            return FALSE;
        }
    }

    return FALSE;
}

/**
 * @brief Chooses the random part of the height error for the next swing
 * @details It is larger when the team is ahead by two runs or more.
 *
 * @param isMiss Whether it is a bad swing. Then the skill and the concentration
 * count too.
 */
void RPBsbCpuCtrl::CalcHeightError(BOOL isMiss) {
    f32 skill = GetSkill();
    f32 concentration = GetConcentration();

    int lead = GetLead();
    const f32 errors[] = {0.0f, 0.0f, 0.1f, 0.25f, 0.5f};
    f32 ratio = errors[lead];
    ratio += RPUtlMath::RandF(sCpuErrorRandom);
    ratio = Clamp(ratio, 0.0f, 1.0f);

    if (isMiss) {
        ratio += 1.0f - skill * concentration;
        ratio = Clamp(ratio, 0.0f, 1.0f);
    }

    f32 result;
    if (RPUtlMath::RandI(2) == 0) {
        result = sCpuErrorAbove * ratio;
    } else {
        result = sCpuErrorBelow * ratio;
    }

    if (IsInsideBreakingPitch()) {
        result *= 0.5f;
    }
    mHeightError = result;
}

/**
 * @brief Tests for a breaking ball on the side of the batter
 * @details It starts towards the batter and curves back to the near side of the
 * home plate. The CPU hits these better: its errors are only half as large.
 */
BOOL RPBsbCpuCtrl::IsInsideBreakingPitch() {
    RPBsbPitcher* pRival = mpRival;
    u8 isBatterLeft = mpBatter->mIsLeftHanded;
    u8 isPitcherLeft = pRival->mIsLeftHanded;
    int type = pRival->mpCtrl->mPitch.type;
    int course = pRival->mpCtrl->mPitch.course;

    if (isBatterLeft) {
        if (isPitcherLeft) {
            if (course == RPBsbPitchParam::ECourse_Left &&
                type == RPBsbPitchParam::EType_Curveball) {
                return TRUE;
            }
        } else {
            if (course == RPBsbPitchParam::ECourse_Left &&
                type == RPBsbPitchParam::EType_Screwball) {
                return TRUE;
            }
        }
    } else {
        if (isPitcherLeft) {
            if (course == RPBsbPitchParam::ECourse_Right &&
                type == RPBsbPitchParam::EType_Screwball) {
                return TRUE;
            }
        } else {
            if (course == RPBsbPitchParam::ECourse_Right &&
                type == RPBsbPitchParam::EType_Curveball) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/**
 * @brief Gets the counter of a pitch speed, see RPBsbCpuCtrl::ECount
 */
static inline int GetSpeedCount(f32 speed) {
    if (speed < 0.3f) {
        return RPBsbCpuCtrl::ECount_SpeedSlow;
    } else if (speed < 0.7f) {
        return RPBsbCpuCtrl::ECount_SpeedNormal;
    } else {
        return RPBsbCpuCtrl::ECount_SpeedFast;
    }
}

/**
 * @brief Remembers the course, the speed and the type of a pitch
 */
void RPBsbCpuCtrl::CountPitch(const RPBsbPitchParam& rParam) {
    switch (rParam.course) {
    case RPBsbPitchParam::ECourse_Left: {
        mCounts[ECount_CourseLeft]++;
        break;
    }

    case RPBsbPitchParam::ECourse_Center: {
        mCounts[ECount_CourseCenter]++;
        break;
    }

    case RPBsbPitchParam::ECourse_Right: {
        mCounts[ECount_CourseRight]++;
        break;
    }
    }

    mCounts[GetSpeedCount(rParam.speed)]++;

    switch (rParam.type) {
    case RPBsbPitchParam::EType_Fastball: {
        mCounts[ECount_Fastball]++;
        break;
    }

    case RPBsbPitchParam::EType_Splitter: {
        mCounts[ECount_Splitter]++;
        break;
    }

    case RPBsbPitchParam::EType_Curveball: {
        mCounts[ECount_Curveball]++;
        break;
    }

    case RPBsbPitchParam::EType_Screwball: {
        mCounts[ECount_Screwball]++;
        break;
    }
    }
}

/**
 * @brief Guesses the next pitch from the pitches so far
 */
RPBsbPitchParam RPBsbCpuCtrl::PredictPitch() {
    RPBsbPitchParam param;

    switch (ChooseCount(ECount_CourseLeft, RPBsbPitchParam::ECourse_Max)) {
    case ECount_CourseLeft: {
        param.course = RPBsbPitchParam::ECourse_Left;
        break;
    }

    case ECount_CourseCenter: {
        param.course = RPBsbPitchParam::ECourse_Center;
        break;
    }

    case ECount_CourseRight: {
        param.course = RPBsbPitchParam::ECourse_Right;
        break;
    }
    }

    switch (ChooseCount(ECount_SpeedSlow, 3)) {
    case ECount_SpeedSlow: {
        param.speed = 0.0f;
        break;
    }

    case ECount_SpeedNormal: {
        param.speed = 0.5f;
        break;
    }

    case ECount_SpeedFast: {
        param.speed = 1.0f;
        break;
    }
    }

    switch (ChooseCount(ECount_Fastball, RPBsbPitchParam::EType_Max)) {
    case ECount_Fastball: {
        param.type = RPBsbPitchParam::EType_Fastball;
        break;
    }

    case ECount_Splitter: {
        param.type = RPBsbPitchParam::EType_Splitter;
        break;
    }

    case ECount_Curveball: {
        param.type = RPBsbPitchParam::EType_Curveball;
        break;
    }

    case ECount_Screwball: {
        param.type = RPBsbPitchParam::EType_Screwball;
        break;
    }
    }

    return param;
}

/**
 * @brief Chooses one of several counters at random
 * @details The chance of a counter should be its part of the sum. Without any
 * pitch, all have the same chance.
 *
 * @bug The chances come from the first counters of mCounts, not from the ones
 * after first. Only the guess of the course is right. The speed and the type
 * are guessed by how often the player used each course, and a screwball is
 * nearly never guessed.
 *
 * @param first First counter to choose from
 * @param num Number of counters
 * @return Counter (ECount)
 */
int RPBsbCpuCtrl::ChooseCount(int first, int num) {
    int sum = 0;
    for (int i = first; i < first + num; i++) {
        sum += mCounts[i];
    }

    f32 chances[6];
    if (sum == 0) {
        for (int i = 0; i < num; i++) {
            chances[i] = 1.0f / num;
        }
    } else {
        for (int i = 0; i < num; i++) {
            chances[i] = static_cast<f32>(mCounts[i]) / sum;
        }
    }

    f32 random = RPUtlMath::RandF(1.0f);
    f32 total = 0.0f;
    for (int i = 0; i < num - 1; i++) {
        total += chances[i];
        if (random < total) {
            break;
        }
        first++;
    }
    return first;
}

/**
 * @brief Decides whether and when to swing
 * @details When the ball leaves the pitcher's hand, the CPU decides on the
 * whole swing. Then it waits until the ball is near. The batter gets the
 * time by GetSwingStart.
 */
void RPBsbCpuCtrl::CalcBatting(f32 step) {
    RPBsbPitcher* pRival = mpRival;
    RPBsbBall* pBall = mpBall;

    switch (mState) {
    case EState_Idle: {
        mSwingStart = 99.9f;
        break;
    }

    case EState_Ready: {
        mSwingStart = 99.9f;
        if (!pRival->mIsReleased) {
            break;
        }

        const RPBsbPitchParam& rParam = pRival->mpCtrl->mPitch;
        mpPredictBall->Copy(*pBall);

        if (IsTake(PredictStrike(), rParam)) {
            mState = EState_Idle;
        } else {
            // Time until the swing, with a random change of -2.5 to 0.5 frames
            f32 speed = PSVECMag(pBall->mpPhysics->GetVel());
            mTimer = sBallDistance / speed - sSwingTime;
            f32 random =
                RPUtlMath::RandF(2.0f * sSwingRandom) - sSwingRandom - 1.0f;
            mTimer += random;

            // How much of the pitch did the CPU guess?
            RPBsbPitchParam predicted;
            predicted = PredictPitch();

            int rightNum = 0;
            if (rParam.course == predicted.course) {
                rightNum = 1;
            }
            if (rParam.type == predicted.type) {
                rightNum++;
            }
            if (GetSpeedCount(rParam.speed) == GetSpeedCount(predicted.speed)) {
                rightNum++;
            }

            // Chance of a good swing in percent
            f32 skill = GetSkill();
            f32 concentration = GetConcentration();
            f32 ratio = rightNum / 3.0f;
            f32 chance = (0.5f + 0.5f * ratio) *
                         (40.0f + 60.0f * (concentration * skill));
            chance = Clamp(chance, 0.0f, 100.0f);

            if (!(RPUtlMath::RandF(100.0f) <= chance)) {
                // Bad swing: 1 to 2 frames too early or too late
                f32 skill = GetSkill();
                f32 concentration = GetConcentration();
                f32 offset =
                    1.0f + sMissTime * (1.0f - concentration * skill);
                // MATCH: Without the first branch, the code changes
                if (RPUtlMath::RandF(1.0f) < 0.5f) {
                    offset = offset;
                } else {
                    offset = -1.0f * offset;
                }
                if (IsInsideBreakingPitch()) {
                    offset *= 0.5f;
                }
                mTimer += offset;
                sSwingOffset = offset;
                CalcHeightError(TRUE);
            } else {
                CalcHeightError(FALSE);
                sSwingOffset = 0.0f;
            }
            mState++;
        }

        CountPitch(rParam);
        break;
    }

    case EState_Decided: {
        mState++;
        break;
    }

    case EState_SwingWait: {
        mSwingStart = 99.9f;
        mTimer -= step;
        if (mTimer < 0.0f) {
            // The time below 0 is used as the time within the frame
            mSwingStart = Clamp(-1.0f * mTimer, 0.0f, 0.9f);
            mSwingNum++;
            mState++;
        }
        break;
    }

    case EState_SwingEnd: {
        mState = EState_Idle;
        break;
    }
    }
}

/**
 * @brief Gets the factor for the speed of a pitch type
 * @details It is always 1, because the row of the splitter is 0.
 */
static inline f32 GetTypeSpeed(int type, f32 skill) {
    f32 scale = 1.0f;
    switch (type) {
    case RPBsbPitchParam::EType_Splitter: {
        scale = 1.0f + 0.01f * GetPitchValue(EPitchValue_SplitterSpeed, skill);
        break;
    }

    default: {
        break;
    }
    }
    return scale;
}

/**
 * @brief Chooses the speed, from 0 to a limit that grows with the skill
 */
inline void RPBsbCpuCtrl::ChooseSpeed(RPBsbPitchParam* pParam) {
    f32 skill = GetSkill();
    f32 max = skill * sCpuSpeedMax;
    f32 min = 0.0f;
    f32 speed = min + RPUtlMath::RandF(max - min);
    speed *= GetTypeSpeed(pParam->type, skill);
    pParam->speed = speed;
}

/**
 * @brief Chooses a pitch and throws it
 * @details It does not wait: the pitcher starts in the first frame that has a
 * ball.
 */
void RPBsbCpuCtrl::CalcPitching(f32 /* step */) {
    RPBsbBall* pBall = mpBall;
    RPBsbPitch pitch;

    if (pBall == NULL) {
        return;
    }

    switch (mState) {
    case EState_Ready: {
        if (!TryMistake(&mPitch)) {
            ChooseType(&mPitch);
            ChooseSpeed(&mPitch);
            ChooseCourse(&mPitch);
            ChooseCurve(&mPitch);
        }

        pitch = CreatePitch(mPitch);
        mIsPitchStarted = true;
        pBall->Reset();
        pBall->Show();
        pBall->SetRandomRotation();
        pBall->SetPitch(pitch);
        RPBsbPitcher* pPitcher = mpPitcher;
        pPitcher->mpBall = pBall;
        pPitcher->StartPitch(mPitch.isSideThrow);
        mpBall = NULL;
        mTimer = 0.0f;
        mPitchNum++;
        mState = EState_Idle;
        break;
    }

    case EState_Idle:
    default: {
        break;
    }
    }
}

/**
 * @brief Calculates a pitch of the home run training
 * @details It goes a little away from the batter. The type, the course and the
 * curve have no effect.
 */
RPBsbPitch RPBsbCpuCtrl::CreateHomerunPitch(const RPBsbPitchParam& rParam) {
    f32 speed = sHomerunSpeed + sHomerunSpeedStep * rParam.speed;
    u8 isBatterLeftHanded = rParam.isBatterLeftHanded;
    u8 isLeftHanded = rParam.isLeftHanded;
    bool isSideThrow = rParam.isSideThrow;

    RPUtlVec3 dir;
    dir.x = (isSideThrow ? sSideDir : sDir).x;
    dir.y = (isSideThrow ? sSideDir : sDir).y;
    dir.z = (isSideThrow ? sSideDir : sDir).z;
    dir.y -= sHomerunDrop * rParam.speed;

    RPUtlVec3 spin;
    spin = sHomerunSpin;
    if (isLeftHanded) {
        MirrorPitch(&dir, &spin);
    }

    nw4r::math::MTX34 mtx;
    RPUtlMath::Identity(&mtx);
    if (isBatterLeftHanded) {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, -sHomerunAngle, 0.0f);
    } else {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, sHomerunAngle, 0.0f);
    }
    dir = RPUtlMath::MultVec(mtx, dir);

    RPUtlVec3 random(0.0f, 0.0f, 0.0f);
    random.x = RandCentered(sRandomX);
    random.y = RandCentered(sRandomY);
    random.z = RandCentered(sRandomZ);
    dir -= random;

    RPBsbPitch pitch;
    pitch.vel = dir * speed;
    pitch.spin = spin;
    return pitch;
}

// Not in the final game (stripped by the linker), but its static vectors are
// still in .bss. The name, the values and the number of vectors per array are
// guesses.
RPUtlVec3 RPBsbCtrlStripped(int idx) {
    static RPUtlVec3 vectors[5] = {
        RPUtlVec3(1.0f, 0.0f, -1.0f), RPUtlVec3(1.0f, 0.0f, -1.0f),
        RPUtlVec3(1.0f, 0.0f, -1.0f), RPUtlVec3(1.0f, 0.0f, -1.0f),
        RPUtlVec3(1.0f, 0.0f, -1.0f)};
    return vectors[idx];
}

/**
 * @brief Calculates a pitch of the batting practice
 * @details Like CreatePitch with its own tables. A splitter does not change on
 * the way.
 */
RPBsbPitch RPBsbCpuCtrl::CreateRenzokuPitch(const RPBsbPitchParam& rParam) {
    f32 t = rParam.speed;
    int type = rParam.type;
    int course = rParam.course;
    u8 isLeftHanded = rParam.isLeftHanded;
    bool isSideThrow = rParam.isSideThrow;

    static RPUtlVec3 spins[RPBsbPitchParam::EType_Max][2] = {
        {RPUtlVec3(1.0f, 0.0f, -1.0f), RPUtlVec3(2.0f, 0.0f, -2.0f)},
        {RPUtlVec3(-0.1f, 0.0f, 0.1f), RPUtlVec3(-0.1f, 0.0f, 0.1f)},
        {RPUtlVec3(1.0f, 0.8f, -1.0f), RPUtlVec3(1.0f, 1.0f, -1.0f)},
        {RPUtlVec3(1.0f, -0.8f, -1.0f), RPUtlVec3(1.0f, -1.0f, -1.0f)}};

    f32 speed = Lerp(sRenzokuSpeeds[type], t);

    RPUtlVec3 dir;
    dir = sDir;
    RPUtlVec3 side(0.0f, 0.0f, 0.0f);
    dir.y = Lerp(sRenzokuDirY[type], t);
    if (isSideThrow) {
        side = sSideDir - sDir;
    }
    dir += side;
    PSVECNormalize(dir, dir);

    // The mirror below also swaps right and left, so swap them here
    if (isLeftHanded) {
        if (course == RPBsbPitchParam::ECourse_Right) {
            course = RPBsbPitchParam::ECourse_Left;
        } else if (course == RPBsbPitchParam::ECourse_Left) {
            course = RPBsbPitchParam::ECourse_Right;
        }
    }

    f32 angle = sRenzokuAngles[type][course];
    nw4r::math::MTX34 mtx;
    RPUtlMath::Identity(&mtx);
    RPUtlMath::RotXYZRad(&mtx, 0.0f, angle, 0.0f);
    dir = RPUtlMath::MultVec(mtx, dir);

    RPUtlVec3 spin;
    spin = RPBsbLerp(spins[type][0], spins[type][1], t);
    if (isLeftHanded) {
        MirrorPitch(&dir, &spin);
    }

    RPUtlVec3 random(0.0f, 0.0f, 0.0f);
    random.x = RandCentered(sRenzokuRandomX);
    random.y = RandCentered(sRenzokuRandomY);
    random.z = RandCentered(sRenzokuRandomZ);
    dir -= random;

    RPBsbPitch pitch;
    pitch.vel = dir * speed;
    pitch.spin = spin;
    return pitch;
}

/**
 * @brief Calculates a pitch of the swing control training
 * @details A straight ball to the middle, without a random part.
 */
RPBsbPitch RPBsbCpuCtrl::CreateUchiwakePitch(const RPBsbPitchParam& rParam) {
    f32 speed = 3.28f;
    u8 isLeftHanded = rParam.isLeftHanded;

    RPUtlVec3 side(0.0f, 0.0f, 0.0f);
    RPUtlVec3 dir;
    dir = sDir;
    dir.y = 0.0f;
    if (rParam.isSideThrow) {
        side = sSideDir - sDir;
    }
    dir += side;
    PSVECNormalize(dir, dir);

    RPUtlVec3 spin(1.2f, 0.0f, -1.2f);
    if (isLeftHanded) {
        MirrorPitch(&dir, &spin);
    }

    RPBsbPitch pitch;
    pitch.vel = dir * speed;
    pitch.spin = spin;
    return pitch;
}

/**
 * @brief Does nothing, and nothing calls it
 */
void RPBsbCpuCtrl::VF_0x18() {}
