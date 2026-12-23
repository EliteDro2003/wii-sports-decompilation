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

//! Speed of the slowest and the fastest pitch, per type
static f32 sSpeeds[RPBsbPitchParam::EType_Max][2] = {
    {3.0f, 4.3428f}, {3.0f, 4.0f}, {2.8f, 4.0f}, {2.8f, 4.0f}};
//! Horizontal angle in radians, per type and course
static f32
    sAngles[RPBsbPitchParam::EType_Max][RPBsbPitchParam::ECourse_Max] = {
        {-0.028f, 0.0f, 0.028f},
        {-0.026f, 0.0f, 0.026f},
        {-0.095f, -0.07f, -0.045f},
        {0.04f, 0.065f, 0.09f}};
//! Vertical direction of the slowest and the fastest pitch
static f32 sDirY[RPBsbPitchParam::EType_Max][2] = {
    {0.01f, -0.04f}, {0.01f, 0.005f}, {0.055f, -0.02f}, {0.02f, -0.02f}};
//! When the pitch changes, or -1 for never
static f32 sChangeTimes[RPBsbPitchParam::EType_Max][2] = {
    {-1.0f, -1.0f}, {40.0f, 27.0f}, {-1.0f, -1.0f}, {-1.0f, -1.0f}};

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

//! Timing errors of the CPU
static f32 sAimMin = -0.7f;
static f32 sAimMax = 1.0f;
static f32 sAimScaleEarly = -0.7f;
static f32 sAimScaleLate = 1.0f;
static f32 sSplitterError = 2.2f;
static f32 sAimRandom = 0.1f;
static f32 sMissScale = 1.0f;
static f32 sHomerunErrorMin = -0.6f;
static f32 sHomerunErrorMax = -0.3f;
//! Speed of the pitches of the training
static f32 sGuideSpeed = 2.3f;
static f32 sGuideSpeedStep = 0.1f;
static f32 sGuideDrop = 0.001f;
static f32 sGuideAngle = 0.008f;
static f32 sTypeSpeed = 1.4f;
static f32 sCurveScale = 0.005f;
//! Random part of the direction
static f32 sRandomX = 0.02f;
static f32 sRandomY = 0.01f;
static f32 sRandomZ = 0.02f;
//! Number of pitches until the CPU gets tired
static f32 sTiredSkill = 20.0f;
static f32 sTiredStart = 15.0f;
static f32 sBallDistance = 140.0f;
static f32 sSwingTime = 10.0f;
static f32 sSwingRandom = 1.5f;
//! Distances of the ball from the bat that give a timing error
static f32 sOffsetMax = 7.0f;
static f32 sOffsetMin = 4.5f;
static f32 sPlayerErrorMin = 0.2f;
static f32 sPlayerErrorMax = 0.8f;
static f32 sCpuErrorMin = 0.6f;
static f32 sCpuErrorMax = 1.5f;
static f32 sWeakSwing = 0.5f;
//! Acceleration that starts the pitch
static f32 sPitchAcc = 2.5f;
static f32 sPitchTime = 15.0f;
static f32 sPowerMin = 0.4f;
static f32 sPowerMax = 0.9f;
//! Power of the swing for each speed
static f32 sPitchPower1 = 0.7f;
static f32 sPitchPower2 = 0.9f;
static f32 sPitchPower3 = 1.1f;
static f32 sPitchPower4 = 1.2f;
static int sPredictStepNum = 80;
static f32 sPredictStep = 1.0f;
static f32 sPredictEnd = -5.0f;
static f32 sRenzokuRandomX = 0.01f;
static f32 sRenzokuRandomY = 0.01f;
static f32 sRenzokuRandomZ = 0.01f;

//! Offset of the last swing, only for debugging
static f32 sSwingOffset;

static RPUtlVec3 sUnused0(-1.0f, -0.025f, -0.945f);
static RPUtlVec3 sUnused1(-1.0f, 0.042f, -0.89f);
static RPUtlVec3 sUnused2(2.0f, 0.0f, -2.0f);
static RPUtlVec3 sUnused3(0.0f, 0.0f, 0.0f);
static RPUtlVec3 sUnused4(0.0f, 0.0f, 0.0f);
static RPUtlVec3 sUnused5(0.0f, 0.0f, 0.0f);
//! Direction of an overhand throw
static RPUtlVec3 sDir(-1.0f, -0.025f, -0.947f);
//! Direction of a side throw
static RPUtlVec3 sSideDir(-1.0f, 0.042f, -0.887f);
static RPUtlVec3 sUnused6(3.2f, 11.3f, 4.0f);
static RPUtlVec3 sGuideSpin(2.7f, 0.0f, -2.7f);
static RPUtlVec3 sUnused7(1.0f, -0.2f, 1.0f);
//! Velocity change of a splitter
static RPUtlVec3 sSplitterVel[2] = {RPUtlVec3(1.0f, 0.0f, 1.0f),
                                    RPUtlVec3(1.0f, -0.2f, 1.0f)};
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

static inline f32 RandCentered(const f32& range) {
    return RPUtlMath::RandF(range) - 0.5f * range;
}

static inline f32 RandRange(f32 min, f32 max) {
    min += RPUtlMath::RandF(max - min);
    return min;
}

inline f32 RPBsbCpuCtrl::GetSkill() const {
    return Clamp(mpConfig->mSkill, 0.0f, 1.0f);
}

inline f32 RPBsbCpuCtrl::GetConcentration() const {
    return Clamp(1.0f - mSwingNum / (20.0f + 40.0f * GetSkill()), 0.0f, 1.0f);
}

inline f32 RPBsbCpuCtrl::GetTiredness() const {
    f32 skill = GetSkill();
    int start = static_cast<int>(skill * sTiredSkill + sTiredStart);
    return Clamp(static_cast<f32>(mPitchNum - start) / start, 0.0f, 1.0f);
}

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
 * @brief Turns a pitch direction and spin around for a left-handed pitcher
 */
static inline void MirrorPitch(RPUtlVec3* pDir, RPUtlVec3* pSpin) {
    pSpin->y *= -1.0f;
    f32 x = pDir->x;
    pDir->x = pDir->z;
    pDir->z = x;
}

static inline f32 CalcOffsetError(f32 offset, f32 aim, f32 min, f32 max) {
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

void RPBsbCtrl::Reset() {
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.speed = 0.0f;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = 0;
    unk30 = 0;
    mIsPitch = 0;
    mIsReleased = false;
    mIsMistake = false;
}

void RPBsbCtrl::VF_0x20() {
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.speed = 0.0f;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = 1;
    mIsReleased = false;
    mIsMistake = false;
}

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
    mState = 0;
}

RPBsbPitch RPBsbCtrl::CreatePitch(const RPBsbPitchParam& rParam) {
    f32 t = rParam.speed;
    int type = rParam.type;
    int course = rParam.course;
    u8 isLeftHanded = rParam.isLeftHanded;

    f32 speed = Lerp(sSpeeds[type], t);

    RPUtlVec3 dir;
    dir = sDir;
    RPUtlVec3 side(0.0f, 0.0f, 0.0f);
    dir.y = Lerp(sDirY[type], t);
    if (rParam.isSideThrow) {
        side = sSideDir - sDir;
    }
    dir += side;
    PSVECNormalize(dir, dir);

    if (isLeftHanded) {
        if (course == RPBsbPitchParam::ECourse_Right) {
            course = RPBsbPitchParam::ECourse_Left;
        } else if (course == RPBsbPitchParam::ECourse_Left) {
            course = RPBsbPitchParam::ECourse_Right;
        }
    }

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

void RPBsbPlayerCtrl::Calc(f32 step) {
    RPBsbBall* pBall = mpBall;
    RPBsbPitch pitch;

    if (mIsPitch == 1 && pBall != NULL) {
        switch (mState) {
        case 0: {
            break;
        }

        case 1: {
            SelectPitch();

            RPUtlVec3 acc;
            acc = mpRemote->GetAcc(0);
            if (PSVECMag(acc) > sPitchAcc && VF_0x54()) {
                mIsReleased = true;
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

        case 2: {
            if (mTimer > sPitchTime) {
                CalcPitchSpeed(&mPitch);
                TryMistake(&mPitch);
                pitch = CreatePitch(mPitch);
                pBall->SetPitch(pitch);
                mpBall = NULL;
                mState = 0;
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
    mState = 1;
    mIsReleased = false;
    mIsMistake = false;
}

RPUtlVec3 RPBsbPlayerCtrl::VF_0x2C(int idx) {
    return mpRemote->GetAcc(idx);
}

RPUtlVec3 RPBsbPlayerCtrl::VF_0x30(f32 time) {
    int num = mpRemote->mReadLength;
    int idx = num - static_cast<int>(num * time) - 1;
    if (idx < 0) {
        idx = 0;
    } else if (idx > num - 1) {
        idx = num - 1;
    }
    return VF_0x2C(idx);
}

f32 RPBsbPlayerCtrl::VF_0x34(f32 limit) {
    f32 last = 0.0f;
    f32 result = 99.9f;
    int num = mpRemote->mReadLength;

    for (int i = 0; i < num; i++) {
        f32 z = VF_0x2C(num - 1 - i).z;
        if (z > limit && VF_0x54()) {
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

void RPBsbPlayerCtrl::VF_0x28(const RPUtlVec3& rAcc) {
    mpRemote->mpAccAnalyzer->StartUntilBack(rAcc);
}

f32 RPBsbPlayerCtrl::GetPower() {
    f32 power = mpRemote->mpAccAnalyzer->GetPower();
    return Clamp((power - sPowerMin) / (sPowerMax - sPowerMin), 0.0f, 1.0f);
}

f32 RPBsbPlayerCtrl::VF_0x3C() {
    return mpRemote->mpAccAnalyzer->GetAverageY();
}

int RPBsbPlayerCtrl::SelectPitch() {
    RPBsbRemote* pRemote = mpRemote;
    int course = -1;
    u32 trigger = pRemote->GetTrigger();
    u32 hold = pRemote->GetHold();
    BOOL isVs = mpConfig->mCpuTeam == 0;
    BOOL isChanged = FALSE;

    if (trigger & EGG::cCORE_BUTTON_UP) {
        course = RPBsbPitchParam::ECourse_Center;
        isChanged = TRUE;
    }
    if (trigger & EGG::cCORE_BUTTON_RIGHT) {
        course = RPBsbPitchParam::ECourse_Right;
        if (isVs) {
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
        if (isVs) {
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
 * @brief Gets a random timing error of the player. The values in the middle
 * are rarer.
 */
static inline f32 RandPlayerAim() {
    int idx = RPUtlMath::RandI(21);
    if (idx >= 6 && idx < 14) {
        if (idx >= 10) {
            idx -= 4;
        }
    } else if (idx >= 14) {
        idx -= 4;
    }
    f32 aim = 0.1f * idx + sAimMin + RPUtlMath::RandF(0.1f);
    return Clamp(aim, sAimMin, sAimMax);
}

f32 RPBsbPlayerCtrl::VF_0x40(f32 offset) {
    f32 result = 0.0f;

    switch (mpConfig->mGameType) {
    case RPBsbConfig::EGameType_Vs: {
        f32 aim = RandPlayerAim();
        result = aim + CalcOffsetError(offset, aim, sPlayerErrorMin,
                                       sPlayerErrorMax);
        if (mpRival->mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter) {
            if (result < 0.0f) {
                result *= -1.0f;
            }
            result += sSplitterError;
        }
        break;
    }

    case RPBsbConfig::EGameType_Renzoku: {
        result = RandPlayerAim();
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

f32 RPBsbPlayerCtrl::VF_0x44(f32 a, f32 b) {
    f32 x = a * b;
    if (x < 0.5f) {
        return 0.0f;
    }
    return 0.8f * (x - 0.5f) / 0.5f;
}

f32 RPBsbPlayerCtrl::VF_0x48() {
    return 1.0f;
}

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

bool RPBsbPlayerCtrl::VF_0x54() {
    return true;
}

RPBsbCpuCtrl::RPBsbCpuCtrl()
    : mpJudge(NULL), mpPredictBall(NULL), mSwingStart(0.0f), unk80(0.0f) {
    mpPredictBall = new RPBsbBall();
}

RPBsbCpuCtrl::~RPBsbCpuCtrl() {}

void RPBsbCpuCtrl::Calc(f32 step) {
    if (mIsPitch == 0) {
        CalcBatting(step);
    } else {
        CalcPitching(step);
    }
}

void RPBsbCpuCtrl::CalcPitch(f32 /* step */) {}

void RPBsbCpuCtrl::Reset() {
    RPBsbCtrl::Reset();
    mPitchNum = 0;
    mSwingNum = 0;
    mAim = 0.0f;

    for (int i = 0; i < ECount_Max; i++) {
        mCounts[i] = 0;
    }
}

void RPBsbCpuCtrl::VF_0x20() {
    mPitch.speed = 0.0f;
    mPitch.type = RPBsbPitchParam::EType_Fastball;
    mPitch.course = RPBsbPitchParam::ECourse_Center;
    mTimer = 0.0f;
    mState = 1;
    mIsReleased = false;
    mIsMistake = false;
    mSwingStart = 99.9f;
    unk80 = 0.0f;
}

void RPBsbCpuCtrl::StartGuidePitch() {
    mTimer = 0.0f;
    unk30 = 1;
    mIsReleased = false;
    mIsMistake = false;
}

RPUtlVec3 RPBsbCpuCtrl::VF_0x2C(int /* idx */) {
    RPUtlVec3 acc;
    acc.x = acc.y = acc.z = 0.0f;
    return acc;
}

RPUtlVec3 RPBsbCpuCtrl::VF_0x30(f32 /* time */) {
    RPUtlVec3 acc;
    acc.x = acc.y = acc.z = 0.0f;
    return acc;
}

f32 RPBsbCpuCtrl::VF_0x34(f32 /* limit */) {
    return mSwingStart;
}

void RPBsbCpuCtrl::VF_0x28(const RPUtlVec3& /* rAcc */) {}

f32 RPBsbCpuCtrl::GetPower() {
    f32 skill = GetSkill();
    f32 concentration = GetConcentration();
    f32 power =
        Clamp(0.01f * (120.0f * (concentration * skill)), 0.8f, 1.2f);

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

f32 RPBsbCpuCtrl::VF_0x3C() {
    return 0.0f;
}

f32 RPBsbCpuCtrl::VF_0x40(f32 offset) {
    f32 result =
        mAim + CalcOffsetError(offset, mAim, sCpuErrorMin, sCpuErrorMax);
    if (mpRival->mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter &&
        result < 0.0f) {
        result *= -1.0f;
    }
    return result;
}

f32 RPBsbCpuCtrl::VF_0x44(f32, f32) {
    return 0.01f * (1.0f + 9.0f * (1.0f - GetSkill()));
}

f32 RPBsbCpuCtrl::VF_0x48() {
    return 0.9f + 0.2f * GetSkill();
}

f32 RPBsbCpuCtrl::GetSweat() {
    return GetTiredness();
}

void RPBsbCpuCtrl::StartRumble(int /* time */) {}

/**
 * @brief Throws the ball
 */
static inline void ThrowBall(RPBsbBall* pBall, RPBsbPitcher* pPitcher,
                             const RPBsbPitch& rPitch, bool isSideThrow) {
    pBall->Show();
    pBall->SetRandomRotation();
    pBall->SetPitch(rPitch);
    pPitcher->mpBall = pBall;
    pPitcher->StartPitch(isSideThrow);
}

void RPBsbCpuCtrl::SelectPitch(u8 isLeftHanded, int level) {
    RPBsbPitch pitch;
    mPitch.isBatterLeftHanded = isLeftHanded;
    mPitch.speed = level;
    pitch = CreateGuidePitch(mPitch);

    RPBsbBall* pBall = mpBall;
    pBall->Show();
    pBall->SetRandomRotation();
    pBall->SetPitch(pitch);
    RPBsbPitcher* pPitcher = mpPitcher;
    pPitcher->mpBall = pBall;
    pPitcher->StartPitch(mPitch.isSideThrow);
}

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

bool RPBsbCpuCtrl::VF_0x54() {
    return true;
}

/**
 * @brief Gets a value of the CPU's pitching that depends on its skill
 *
 * @param row 0-3: curve of a pitch type in percent, 4-7: chance of a type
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

void RPBsbCpuCtrl::ChooseCurve(RPBsbPitchParam* pParam) {
    f32 skill = GetSkill();

    int row;
    if (pParam->type == RPBsbPitchParam::EType_Curveball) {
        row = 0;
    } else if (pParam->type == RPBsbPitchParam::EType_Screwball) {
        row = 1;
    } else if (pParam->type == RPBsbPitchParam::EType_Splitter) {
        row = 2;
    } else {
        pParam->curve = 0.0f;
        return;
    }

    pParam->curve = RPUtlMath::RandF(GetPitchValue(row, skill));
}

void RPBsbCpuCtrl::ChooseType(RPBsbPitchParam* pParam) {
    f32 skill = GetSkill();

    f32 chances[RPBsbPitchParam::EType_Max];
    for (int i = 0; i < RPBsbPitchParam::EType_Max; i++) {
        chances[i] = GetPitchValue(4 + i, skill);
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

void RPBsbCpuCtrl::ChooseCourse(RPBsbPitchParam* pParam) {
    RPBsbScore* pScore = mpJudge->mpScore;
    f32 skill = GetSkill();
    int balls = pScore->unk8;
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

BOOL RPBsbCpuCtrl::IsTake(BOOL isStrike, const RPBsbPitchParam& rParam) {
    BOOL isSplitter = rParam.type == RPBsbPitchParam::EType_Splitter;
    f32 concentration = GetConcentration();
    f32 skill = GetSkill();

    f32 chance;
    if (isSplitter) {
        int center = mCounts[ECount_CourseCenter];
        int num = mCounts[ECount_CourseRight] +
                  (mCounts[ECount_CourseLeft] + center);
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

void RPBsbCpuCtrl::CalcAim(BOOL isMiss) {
    f32 skill = GetSkill();
    f32 concentration = GetConcentration();

    int lead = GetLead();
    const f32 errors[] = {0.0f, 0.0f, 0.1f, 0.25f, 0.5f};
    f32 aim = errors[lead];
    aim += RPUtlMath::RandF(sAimRandom);
    aim = Clamp(aim, 0.0f, 1.0f);

    if (isMiss) {
        aim += 1.0f - skill * concentration;
        aim = Clamp(aim, 0.0f, 1.0f);
    }

    f32 result;
    if (RPUtlMath::RandI(2) == 0) {
        result = sAimScaleLate * aim;
    } else {
        result = sAimScaleEarly * aim;
    }

    if (IsOutsidePitch()) {
        result *= 0.5f;
    }
    mAim = result;
}

BOOL RPBsbCpuCtrl::IsOutsidePitch() {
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
 * @brief Gets the counter of a pitch speed
 */
static inline int GetSpeedCount(f32 speed) {
    if (speed < 0.3f) {
        return 3;
    } else if (speed < 0.7f) {
        return 4;
    } else {
        return 5;
    }
}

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

RPBsbPitchParam RPBsbCpuCtrl::PredictPitch() {
    RPBsbPitchParam param;

    switch (ChooseCount(ECount_CourseLeft, 3)) {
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

    switch (ChooseCount(ECount_Fastball, 4)) {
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
        // The original reads the counters from the start, not from first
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

void RPBsbCpuCtrl::CalcBatting(f32 step) {
    RPBsbPitcher* pRival = mpRival;
    RPBsbBall* pBall = mpBall;

    switch (mState) {
    case 0: {
        mSwingStart = 99.9f;
        break;
    }

    case 1: {
        mSwingStart = 99.9f;
        if (!pRival->mIsReleased) {
            break;
        }

        const RPBsbPitchParam& rParam = pRival->mpCtrl->mPitch;
        mpPredictBall->Copy(*pBall);

        if (IsTake(PredictStrike(), rParam)) {
            mState = 0;
        } else {
            f32 speed = PSVECMag(pBall->mpPhysics->GetVel());
            mTimer = sBallDistance / speed - sSwingTime;
            f32 random =
                RPUtlMath::RandF(2.0f * sSwingRandom) - sSwingRandom - 1.0f;
            mTimer += random;

            RPBsbPitchParam predicted;
            predicted = PredictPitch();

            int hits = 0;
            if (rParam.course == predicted.course) {
                hits = 1;
            }
            if (rParam.type == predicted.type) {
                hits++;
            }
            if (GetSpeedCount(rParam.speed) == GetSpeedCount(predicted.speed)) {
                hits++;
            }

            f32 skill = GetSkill();
            f32 concentration = GetConcentration();
            f32 ratio = hits / 3.0f;
            f32 chance = (0.5f + 0.5f * ratio) *
                         (40.0f + 60.0f * (concentration * skill));
            chance = Clamp(chance, 0.0f, 100.0f);

            if (!(RPUtlMath::RandF(100.0f) <= chance)) {
                f32 skill = GetSkill();
                f32 concentration = GetConcentration();
                f32 offset =
                    1.0f + sMissScale * (1.0f - concentration * skill);
                if (RPUtlMath::RandF(1.0f) < 0.5f) {
                    offset = offset;
                } else {
                    offset = -1.0f * offset;
                }
                if (IsOutsidePitch()) {
                    offset *= 0.5f;
                }
                mTimer += offset;
                sSwingOffset = offset;
                CalcAim(TRUE);
            } else {
                CalcAim(FALSE);
                sSwingOffset = 0.0f;
            }
            mState++;
        }

        CountPitch(rParam);
        break;
    }

    case 2: {
        mState++;
        break;
    }

    case 3: {
        mSwingStart = 99.9f;
        mTimer -= step;
        if (mTimer < 0.0f) {
            mSwingStart = Clamp(-1.0f * mTimer, 0.0f, 0.9f);
            mSwingNum++;
            mState++;
        }
        break;
    }

    case 4: {
        mState = 0;
        break;
    }
    }
}

/**
 * @brief Gets the factor for the speed of a pitch type
 */
static inline f32 GetTypeSpeed(int type, f32 skill) {
    f32 scale = 1.0f;
    switch (type) {
    case RPBsbPitchParam::EType_Splitter: {
        scale = 1.0f + 0.01f * GetPitchValue(3, skill);
        break;
    }

    default: {
        break;
    }
    }
    return scale;
}

// NOTE: Only registers differ. The original keeps the sum of RandRange in f4,
// not in f30. About 100 forms of RandRange, GetTypeSpeed and the locals were
// tried.
void RPBsbCpuCtrl::CalcPitching(f32 /* step */) {
    RPBsbBall* pBall = mpBall;
    RPBsbPitch pitch;

    if (pBall == NULL) {
        return;
    }

    switch (mState) {
    case 1: {
        if (!TryMistake(&mPitch)) {
            ChooseType(&mPitch);
            f32 skill = GetSkill();
            f32 max = skill * sTypeSpeed;
            f32 speed = RandRange(0.0f, max);
            speed *= GetTypeSpeed(mPitch.type, skill);
            mPitch.speed = speed;
            ChooseCourse(&mPitch);
            ChooseCurve(&mPitch);
        }

        pitch = CreatePitch(mPitch);
        mIsReleased = true;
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
        mState = 0;
        break;
    }

    case 0:
    default: {
        break;
    }
    }
}

RPBsbPitch RPBsbCpuCtrl::CreateGuidePitch(const RPBsbPitchParam& rParam) {
    f32 speed = sGuideSpeed + sGuideSpeedStep * rParam.speed;
    u8 isBatterLeftHanded = rParam.isBatterLeftHanded;
    u8 isLeftHanded = rParam.isLeftHanded;
    bool isSideThrow = rParam.isSideThrow;

    RPUtlVec3 dir;
    dir.x = (isSideThrow ? sSideDir : sDir).x;
    dir.y = (isSideThrow ? sSideDir : sDir).y;
    dir.z = (isSideThrow ? sSideDir : sDir).z;
    dir.y -= sGuideDrop * rParam.speed;

    RPUtlVec3 spin;
    spin = sGuideSpin;
    if (isLeftHanded) {
        MirrorPitch(&dir, &spin);
    }

    nw4r::math::MTX34 mtx;
    RPUtlMath::Identity(&mtx);
    if (isBatterLeftHanded) {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, -sGuideAngle, 0.0f);
    } else {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, sGuideAngle, 0.0f);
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

void RPBsbCpuCtrl::VF_0x18() {}
