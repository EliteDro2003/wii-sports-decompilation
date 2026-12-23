#include <Pack/RPSports/RPGolScene/RPGolBall.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSound.h>
// NOTE: The order of these two sets the order of the vtables
#include <Pack/RPSports/RPGolScene/RPGolRumble.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx2.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <egg/gfxe.h>
#include <nw4r/ut.h>
#include <revolution/GX.h>

// TODO: These belong to other units that have no header yet.
extern "C" {
// RPGolFieldManager
const RPGolVec3& fn_80292294(RPGolFieldManager* pManager); // cup position
const RPGolVec3& fn_802922EC(RPGolFieldManager* pManager); // tee position
void fn_80290B44(RPGolFieldManager* pManager, f32 power);
void fn_80291044(RPGolFieldManager* pManager, int target, const RPGolVec3& rVec,
                 const RPGolVec3& rPos);
const RPGolVec3& fn_80291060(RPGolFieldManager* pManager,
                             const RPGolVec3& rPos);
BOOL fn_80291118(RPGolFieldManager* pManager, const RPGolVec3& rPos,
                 RPGolVec3* pNormal, f32* pDepth, int* pPart, int* pTarget,
                 RPGolVec3* pVec, f32 radius); // target collision
BOOL fn_802911C0(RPGolFieldManager* pManager, const RPGolVec3& rPos,
                 RPGolVec3* pNormal, f32* pDepth, f32 radius); // cup collision
BOOL fn_802911C8(RPGolFieldManager* pManager, const RPGolVec3& rPos,
                 RPGolVec3* pNormal, f32* pDepth, f32 radius); // pin collision
int fn_802911D0(RPGolFieldManager* pManager, const RPGolVec3& rPos,
                RPGolVec3* pNormal, f32* pDepth, f32 radius); // tree collision
void fn_8029128C(RPGolFieldManager* pManager, RPGolVec3* pWind, f32 height);

// RPGolKColManager
void fn_802AA6B0();
u16 fn_802AA614(RPGolKColManager* pManager, const RPGolVec3& rPos, u16 attr);
void fn_802A599C(RPGolKColManager* pManager, const RPGolVec3& rPos, f32 radius);
BOOL fn_802A58A8(RPGolKColManager* pManager, f32* pDepth, RPGolVec3* pNormal,
                 u16* pAttr, BOOL unk);
BOOL fn_802A3DE4(RPGolKColManager* pManager, const RPGolVec2& rPos,
                 RPGolVec3* pPos, RPGolVec3* pNormal, u16* pAttr, u32* pFlags);
extern const u32 lbl_804C4454; // attributes on which a ball can rest
extern const u32 lbl_804C4458; // attributes on which a ball bounces

// Others
void fn_80295B24(RPGolDir* pDir);              // RPGolUtlMtx, normalizes
f32 fn_8029683C(f32 x, f32 min, f32 max);      // clamp
void fn_802A0164(RPGolPlayer* pPlayer, BOOL enable);
void fn_802A01A0(RPGolPlayer* pPlayer, BOOL enable);
void fn_802AC1C4(const RPGolVec3& rPos, int part, int target);
f32 fn_802B2A40(RPGolSwing* pSwing, int unk);
extern RPGolDir lbl_804A893C; // RPGolUtlMtx, identity
}

// TODO: Use RPGolKColManager when its header is mapped.
struct RPGolKColManagerView {
    char unk0[0x1C];
    f32 minHeight; // at 0x1C, lowest point of the course
};

static const char* sBallResource = "G3D/glf_ball1.brres";
static const char* sBallModel = "glf_ball1";
static const char* sMarkerResource = "G3D/glf_marker.brres";
static const char* sMarkerModel = "glf_marker";

f32 RPGolBall::sFriction[17];
f32 RPGolBall::sBounce[17];

RPGolBall* RPGolBall::spSimBall;
RPGolBall* RPGolBall::spSwingBall;
RPGolRing<RPGolVec3>* RPGolBall::spPosRing;
RPGolRing<bool>* RPGolBall::spFlagRing;
RPGolRing<u16>* RPGolBall::spAttrRing;

/**
 * @brief Splits a vector into the parts along a normal and along the surface
 *
 * @return Speed along the normal
 */
static inline f32 Dot(const RPGolVec3& rA, const RPGolVec3& rB) {
    return nw4r::math::VEC3Dot(&rA, &rB);
}

static inline f32 LenSq(const RPGolVec3& rVec) {
    return nw4r::math::VEC3LenSq(&rVec);
}

static inline f32 Split(const RPGolVec3& rVec, const RPGolVec3& rNormal,
                        RPGolVec3* pAlong, RPGolVec3* pAcross) {
    f32 dot = Dot(rVec, rNormal);
    nw4r::math::VEC3Scale(pAlong, &rNormal, dot);
    nw4r::math::VEC3Sub(pAcross, &rVec, pAlong);
    return dot;
}

static inline BOOL IsInCupImpl(u16 attr, f32 y) {
    if ((attr == 10 || attr == 11) &&
        y < fn_80292294(RPGolFieldManager::GetInstance()).y) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsGreenAttr(u16 attr) {
    return attr == 6 || attr == 10 || attr == 11;
}

/**
 * @brief Tests whether the mode is one of the normal games
 */
static inline BOOL IsStrokeMode() {
    int mode = RPGolConfig::GetInstance()->GetMode();
    return mode == RPGolConfig::EMode_NineHoles ||
           mode == RPGolConfig::EMode_Beginner ||
           mode == RPGolConfig::EMode_Intermediate ||
           mode == RPGolConfig::EMode_Expert;
}

/**
 * @brief Moves a point along a direction on the ground
 */
static inline void AddXZ(RPGolVec3* pPos, const RPGolVec2& rDir, f32 dist) {
    pPos->x += rDir.x * dist;
    pPos->z += rDir.y * dist;
}

static inline f32 DistSqXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq();
}

static inline f32 Lerp(f32 t, f32 start, f32 end) {
    return start + (end - start) * t;
}

/**
 * @brief Stops the ball, unless a swing is still active
 *
 * @param last Whether to stop the tail of a simulated ball too
 */
inline void RPGolBall::StopImpl(BOOL last) {
    const RPGolBall* pBall =
        RPGolBallManager::GetInstance()->GetCurrentBall();
    if (!pBall->mIsReady && pBall->mpSwing != NULL) {
        return;
    }

    mVelocity.x = 0.0f;
    mVelocity.y = 0.0f;
    mVelocity.z = 0.0f;
    mRollAxis.x = 0.0f;
    mRollAxis.y = 0.0f;
    mRollAxis.z = 0.0f;
    mIsMoving = false;
    if (!mIsSimulated || last) {
        mpTail->fade();
    }
    if (mAttr == 14) {
        unkB8 = true;
    }
}

void RPGolBall::InitTables() {
    sFriction[0] = 0.3f;
    sFriction[1] = 0.4f;
    sFriction[2] = 0.5f;
    sFriction[3] = 1.0f;
    sFriction[4] = 0.7f;
    sFriction[5] = 1.0f;
    sFriction[6] = 0.15f;
    sFriction[7] = 1.0f;
    sFriction[8] = 1.0f;
    sFriction[9] = 0.3f;
    sFriction[10] = 0.001f;
    sFriction[11] = 0.3f;
    sFriction[12] = 0.3f;
    sFriction[13] = 1.0f;
    sFriction[14] = 0.1f;
    sFriction[15] = 0.4f;
    sFriction[16] = 1.0f;
    fn_802AA6B0();

    sBounce[0] = 0.5f;
    sBounce[1] = 0.5f;
    sBounce[2] = 0.4f;
    sBounce[3] = 0.001f;
    sBounce[4] = 0.3f;
    sBounce[5] = 0.001f;
    sBounce[6] = 0.5f;
    sBounce[7] = 0.001f;
    sBounce[8] = 0.001f;
    sBounce[9] = 0.5f;
    sBounce[10] = 0.13f;
    sBounce[11] = 0.5f;
    sBounce[12] = 0.5f;
    sBounce[13] = 0.001f;
    sBounce[14] = 0.5f;
    sBounce[15] = 0.5f;
    sBounce[16] = 0.001f;
    fn_802AA6B0();
}

RPGolBall::Contact::Contact() : attr(0), normal(RPGolUtlVec::Y) {}

RPGolBall::RPGolBall(bool simulated) : mContacts(4) {
    mIsSimulated = simulated;
    mpTail = simulated ? NULL : new RPSysEffect("Gol_balltail", 0, 0);
    mpTeeSet = simulated ? NULL : new RPSysEffect("Gol_tee_set", 0, 0);
    mpSound = simulated ? NULL : new RPGolSound();
}

void RPGolBall::LoadResource(int player) {
    RPGrpHandle ball = RPGolResourceManager::createModel(
        sBallResource, RPGolResourceManager::EArchive_GameCommon);
    Construct(ball, sBallModel, 1, 0, 1, 0, 0, 1);

    mpRumble = new RPGolRumble();
    mpRumble->Setup("**--***-------------------------", 20,
                    RPGolBallManager::GetInstance(), "カップイン振動", 1);

    RPGrpHandle marker = RPGolResourceManager::createModel(
        sMarkerResource, RPGolResourceManager::EArchive_GameCommon);
    mMarker.Construct(marker, sMarkerModel, 1, 0, 1, 3, 0, 1);
    mMarker.RegistAnim(marker, RPGrpModelAnm::Anm_TexPat, sMarkerModel, false);
    mMarker.GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_TexPat, 0,
                                                player);

    mpSound->setRemoteFlag(
        1 << RPGolPlayerManager::GetInstance()->GetPlayer(player).mChannel);
}

void RPGolBall::Reset() {
    const RPGolVec3& rTee = fn_802922EC(RPGolFieldManager::GetInstance());
    *mpPos = rTee;

    mpDir->SetIdentity();

    mStep = 0;
    mFrame = 0;
    mIsMoving = false;
    mIsReady = true;
    mPrevPos = *mpPos;
    mNormal.x = 0.0f;
    mNormal.y = 1.0f;
    mNormal.z = 0.0f;
    mVelocity.x = 0.0f;
    mVelocity.y = 0.0f;
    mVelocity.z = 0.0f;
    mRollAxis.x = 0.0f;
    mRollAxis.y = 0.0f;
    mRollAxis.z = 0.0f;
    mSpeed = 0.0f;
    mSpin = 0.0f;
    mSideSpin = 0.0f;
    mAttr = 15;
    mGroundAttr = 15;
    mRestCount = 0;
    mStateCount = 0;
    unkB8 = false;
    mIsHitPin = false;
    mContacts.Fill(Contact(0, RPGolUtlVec::Y));
}

void RPGolBall::SetupShot() {
    mIsReady = true;
    mSimPos = *mpPos;
    mLandPos.x = 0.0f;
    mLandPos.y = 0.0f;
    mLandPos.z = 0.0f;
    mEndPos.x = 0.0f;
    mEndPos.y = 0.0f;
    mEndPos.z = 0.0f;
    mNearestPos = *mpPos;
    mHighestPos = *mpPos;
    unk12C.x = 0.0f;
    unk12C.y = 0.0f;
    unk12C.z = 0.0f;
    mSimFrame = -1;
    mLandFrame = -1;
    mCupInFrame = -1;
    mEndFrame = -1;
    mNearestFrame = 0;
    mHighestFrame = 0;
    mEndAttr = 0;
    mEndState = EState_Normal;
    mIsSimHitPin = false;
    unk129 = false;
    mState = EState_Normal;
    unk148 = true;
    unk149 = false;
    unk14A = false;
    mContacts.Fill(Contact(mAttr, RPGolUtlVec::Y));

    if (!mIsSimulated && mAttr == 15) {
        mpTeeSet->create();
    }
}

void RPGolBall::CopyPrediction(const RPGolBall* pBall,
                               const RPGolBall* pFlags) {
    mIsSimulated = true;
    CopyState(pBall, FALSE);

    mLandPos = pBall->mLandPos;
    mEndPos = pBall->mEndPos;
    mNearestPos = pBall->mNearestPos;
    mHighestPos = pBall->mHighestPos;
    mLandFrame = pBall->mLandFrame;
    mCupInFrame = pBall->mCupInFrame;
    mEndFrame = pBall->mEndFrame;
    mNearestFrame = pBall->mNearestFrame;
    mHighestFrame = pBall->mHighestFrame;
    mEndAttr = pBall->mEndAttr;
    mEndState = pBall->mEndState;
    mIsSimHitPin = pBall->mIsSimHitPin;
    unk12C = pBall->unk12C;

    if (pFlags != NULL) {
        unk148 = pFlags->unk148;
        unk149 = pFlags->unk149;
        unk14A = pFlags->unk14A;
    }
}

void RPGolBall::CopyState(const RPGolBall* pBall, BOOL flags) {
    CopyTransform(*pBall);
    mStep = pBall->mStep;
    mFrame = pBall->mFrame;
    mIsMoving = pBall->mIsMoving;
    mIsReady = pBall->mIsReady;
    mPrevPos = pBall->mPrevPos;
    mNormal = pBall->mNormal;
    mVelocity = pBall->mVelocity;
    mRollAxis = pBall->mRollAxis;
    mSpeed = pBall->mSpeed;
    mSpin = pBall->mSpin;
    mSideSpin = pBall->mSideSpin;
    mAttr = pBall->mAttr;
    mGroundAttr = pBall->mGroundAttr;
    mRestCount = pBall->mRestCount;
    mState = pBall->mState;
    mStateCount = pBall->mStateCount;
    mContacts.Copy(pBall->mContacts);
    mGroundPos = pBall->mGroundPos;
    unkB8 = pBall->unkB8;
    unkBC = pBall->unkBC;
    unkC0 = pBall->unkC0;

    if (flags) {
        if (!pBall->unk148) {
            unk148 = pBall->unk148;
        }
        if (pBall->unk149) {
            unk149 = pBall->unk149;
        }
        if (pBall->unk14A) {
            unk14A = pBall->unk14A;
        }
    }

    unk14B = pBall->unk14B;
    mIsHitPin = pBall->mIsHitPin;
}

void RPGolBall::CalcModel(BOOL marker) {
    if (marker) {
        mMarker.Calc();
        return;
    }

    RPGolCameraBase* pCamera =
        RPGolCameraManager::GetInstance()->GetCurrent();
    f32 dist = nw4r::ut::Max(pCamera->VF_0xC(this), 1.0f);
    f32 scale = nw4r::ut::Max(dist / fn_80297924(), 1.0f);

    f32 depth = pCamera->GetDepth(*mpPos);
    if (!(depth <= 0.0f)) {
        f32 s = nw4r::ut::Max(
            RPGolUtlInline::Map(depth, 0.0f, dist, 1.0f, scale), 1.0f);
        mScale.x = s;
        mScale.y = s;
        mScale.z = s;
    }

    UpdateMtx();
    Calc();
}

void RPGolBall::Shoot(const RPGolVec3& rVel, RPGolSwing* pSwing, f32 spin,
                      f32 sideSpin) {
    StartMove(rVel, spin, sideSpin);
    mpSwing = pSwing;

    if (!mIsSimulated && RPGolClubManager::GetInstance()->GetClubType() !=
                             RPGolClubManager::EClub_PT) {
        {
            RPGolEffect effect("Gol_shot1", *mpPos);
        }
        mpTeeSet->forceKill();
        mpTail->create();
    }

    if (mpSwing == NULL) {
        PredictAll();
    } else {
        spSwingBall->CopyPrediction(this, NULL);
    }
}

void RPGolBall::ShootDirect(const RPGolVec3& rVel, f32 spin, f32 sideSpin) {
    StartMove(rVel, spin, sideSpin);
    mpSwing = NULL;
}

void RPGolBall::StartMove(const RPGolVec3& rVel, f32 spin, f32 sideSpin) {
    mStep = 0;
    mFrame = 0;
    mIsMoving = true;
    mIsReady = false;
    mVelocity = rVel;
    mSpin = spin;
    mSideSpin = sideSpin;
    mRestCount = 0;
    mState = EState_Normal;
    mStateCount = 0;
    unkB8 = false;
    unk148 = true;
    unk149 = false;
    unk14A = false;
    unk14B = false;
    mIsHitPin = false;

    if (!mIsSimulated) {
        mRollAxis.x = -mVelocity.z;
        mRollAxis.y = 0.0f;
        mRollAxis.z = mVelocity.x;
        RPGolUtlVec::Normalize(mRollAxis, &mRollAxis);
        nw4r::math::VEC3Scale(&mRollAxis, &mRollAxis, mVelocity.y);
        mRollAxis.y -= 2.0f * sideSpin;
    }
}

void RPGolBall::CreateSimBalls() {
    spSimBall = new RPGolBall();
    spSwingBall = new RPGolBall();
    spPosRing = new RPGolRing<RPGolVec3>(3);
    spFlagRing = new RPGolRing<bool>(3);
    spAttrRing = new RPGolRing<u16>(3);
}

void RPGolBall::Predict(int frame, BOOL copy) {
    while (spSimBall->IsMoving() && (frame < 0 || mSimFrame != frame)) {
        BOOL last = FALSE;
        if (copy && mSimFrame == frame - 1) {
            last = TRUE;
        }
        spSimBall->Step(last);

        mSimPos = *spSimBall->mpPos;
        mSimFrame = spSimBall->mFrame;
        mIsSimHitPin = spSimBall->mIsHitPin;

        if (spSimBall->mState != EState_Normal &&
            spSimBall->mStateCount / STEP_NUM > 120) {
            spSimBall->Stop();
        }

        if (!spSimBall->mIsMoving) {
            mEndPos = mSimPos;
            mEndFrame = mSimFrame;
            mEndAttr = spSimBall->mAttr;
            mEndState = spSimBall->mState;
            if (mLandFrame < 0) {
                mLandPos = mSimPos;
                mLandFrame = mSimFrame;
            }
            if (mCupInFrame < 0 && spSimBall->IsInCup()) {
                mCupInFrame = mSimFrame;
            }
            break;
        }

        if (mLandFrame < 0 && !spSimBall->IsFlying()) {
            mLandPos = mSimPos;
            mLandFrame = mSimFrame;
        }
        if (mCupInFrame < 0 && spSimBall->mAttr == 11) {
            mCupInFrame = mSimFrame;
        }

        const RPGolVec3& rCup = fn_80292294(RPGolFieldManager::GetInstance());
        if (DistSqXZ(mSimPos, rCup) < DistSqXZ(mNearestPos, rCup)) {
            mNearestPos = mSimPos;
            mNearestFrame = mSimFrame;
        }

        if (mLandFrame < 0 && mSimPos.y > mHighestPos.y) {
            mHighestPos = mSimPos;
            mHighestFrame = mSimFrame;
        }
    }

    if (copy) {
        CopyState(spSimBall, TRUE);
    }

    if (RPGolConfig::GetInstance()->IsTarget()) {
        unk12C = fn_80291060(RPGolFieldManager::GetInstance(), mLandPos);
    }
}

void RPGolBall::PredictAll() {
    spSimBall->CopyPrediction(this, NULL);
    unk129 = true;
    Predict(-1, FALSE);
}

void RPGolBall::CalcPredict() {
    if (!IsPredicted()) {
        Predict(mSimFrame + 60, FALSE);
    }
}

void RPGolBall::CalcSwing() {
    f32 power = fn_802B2A40(mpSwing, 0);

    RPGolVec3 vel;
    f32 spin;
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
    RPGolClubManager::GetInstance()->GetClub()->Shoot(
        power, pPlayer->mShotDir, pPlayer->mGroundAttr, &vel, &spin);
    spSwingBall->StartMove(vel, spin, 0.0f);

    spSimBall->CopyPrediction(spSwingBall, this);
    unk129 = true;
    Predict(mFrame + 1, TRUE);

    if (mpSwing->mPhase == 3) {
        f32 value = mpSwing->unk1A8;
        if (mpSwing->unk1BC != 1) {
            value *= -1.0f;
        }
        RPGolClubManager::GetInstance()->GetClub()->VF_0x10(value, &mSideSpin);
        spSimBall->CopyPrediction(this, NULL);
        mpSwing = NULL;
    }
}

static inline f32 GetMinHeight(const RPGolKColManager* pKCol) {
    return reinterpret_cast<const RPGolKColManagerView*>(pKCol)->minHeight;
}

static inline void StartSplash(const RPGolVec3& rPos) {
    RPGolEffect effect("Gol_ikepocha", rPos);
}

/**
 * @brief Smallest and largest components of a set of vectors
 */
struct VecRange {
    VecRange() : min(0.0f, 0.0f, 0.0f), max(0.0f, 0.0f, 0.0f) {}

    void Add(const RPGolVec3& rVec) {
        nw4r::math::VEC3Maximize(&max, &rVec, &max);
        nw4r::math::VEC3Minimize(&min, &rVec, &min);
    }

    RPGolVec3 min;
    RPGolVec3 max;
};

/**
 * @brief Smallest and largest of a set of values
 */
struct FloatRange {
    FloatRange() {
        max = 0.0f;
        min = 0.0f;
    }

    f32 GetSum() const {
        return min + max;
    }

    void Add(f32 value) {
        if (value < min) {
            min = value;
        } else if (value > max) {
            max = value;
        }
    }

    f32 min;
    f32 max;
};

inline BOOL RPGolBall::HitTarget(BOOL last) {
    RPGolVec3 normal;
    int part;
    f32 depth;
    if (fn_80291118(RPGolFieldManager::GetInstance(), *mpPos, &normal, &depth,
                    &part, &unkBC, &unkC0, 0.5f)) {
        fn_80298A44(normal, FALSE, depth, 0.5f, 0.6f);
        if (!mIsSimulated || last) {
            fn_802AC1C4(*mpPos, part, unkBC);
        }
        return TRUE;
    }
    return FALSE;
}

void RPGolBall::Step(BOOL last) {
    BOOL target = FALSE;

    fn_80298E70(last);
    fn_80298C98(last);

    if (!RPGolConfig::GetInstance()->IsTarget() &&
        !IsGreenAttr(RPGolPlayerManager::GetInstance()
                         ->GetCurrentPlayer()
                         ->mGroundAttr)) {
        if (fn_802985B8(last)) {
            mIsHitPin = true;
        }
        fn_802988E0(last);
    }

    if (RPGolConfig::GetInstance()->IsTarget()) {
        target = HitTarget(last);
    }

    fn_80297A00(target, last);
    fn_80299528();

    if (RPGolConfig::GetInstance()->IsTarget() && (!mIsSimulated || last) &&
        (!IsFlying() || mState != EState_Normal)) {
        fn_802AC1C4(*mpPos, 0, 0);
    }
}

void RPGolBall::fn_80299528() {
    mSpeed = nw4r::math::VEC3Len(&mVelocity);

    if (mIsMoving) {
        mAttr = 0;
        mNormal.x = 0.0f;
        mNormal.y = 0.0f;
        mNormal.z = 0.0f;
        for (int i = 0; i < 4; i++) {
            const Contact& rContact = mContacts[i];
            if (rContact.attr > mAttr) {
                mAttr = rContact.attr;
            }
            nw4r::math::VEC3Add(&mNormal, &mNormal, &rContact.normal);
        }
        if (RPGolUtlVec::Normalize(mNormal, &mNormal) == 0.0f) {
            mNormal = RPGolUtlVec::Y;
        }
    } else {
        if (!(1 << mAttr & lbl_804C4454)) {
            mAttr = 4;
        }
        if (!mIsSimulated) {
            mAttr = fn_802AA614(RPGolKColManager::GetInstance(), *mpPos, mAttr);
        }
        if (!mIsSimulated && mAttr == 6) {
            RPGolVec3 pos(*mpPos);
            RPGolVec3 normal(RPGolUtlVec::Y);
            RPGolDir dir(lbl_804A893C);
            RPGolVec2 xz;
            RPGolMath::GetXZ(&xz, pos);
            fn_802A3DE4(RPGolKColManager::GetInstance(), xz, &pos, &normal,
                        NULL, NULL);
            dir.y = normal;
            fn_80295B24(&dir);
            mMarker.GetPos() = pos;
            mMarker.GetDir() = dir;
            mMarker.SetScale(RPGolVec3(1.35f, 0.6f, 1.35f));
            mMarker.UpdateMtx();
        }
    }

    if (!IsFlying()) {
        mGroundAttr = mAttr;
    }
}

inline BOOL RPGolBall::IsFlyingImpl() const {
    return (mStep < 8 || mAttr == 0) && mState != EState_Water;
}

void RPGolBall::fn_80298E70(BOOL last) {
    mStep++;
    mFrame = mStep / STEP_NUM;

    // Lift
    RPGolVec3 up;
    RPGolUtlVec::MakeUp(mVelocity, &up);
    nw4r::math::VEC3Scale(&up, &up, mSpeed * (0.0012f * mSpin));
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &up);
    mSpin *= 0.9985f;

    // Curve
    RPGolVec3 side(mVelocity.z, 0.0f, -mVelocity.x);
    RPGolUtlVec::Normalize(side, &side);
    nw4r::math::VEC3Scale(&side, &side, mSpeed * (0.001f * mSideSpin));
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &side);
    mSideSpin *= 0.997f;

    if (IsFlying()) {
        RPGolVec3 dir(mVelocity.x, 0.0f, mVelocity.z);
        if (RPGolUtlVec::Normalize(dir, &dir) != 0.0f) {
            RPGolVec3 wind;
            fn_8029128C(RPGolFieldManager::GetInstance(), &wind, mpPos->y);
            RPGolVec3 along;
            RPGolVec3 across;
            Split(wind, dir, &along, &across);
            mVelocity.x += 0.00008f * (0.6f * along.x + across.x);
            mVelocity.z += 0.00008f * (0.6f * along.z + across.z);
        }
    }

    // Gravity
    RPGolVec3 gravity;
    nw4r::math::VEC3Scale(&gravity, &mNormal, 0.5f);
    gravity.y += 0.5f;
    if (RPGolUtlVec::SetLength(gravity, &gravity, -0.002f) == 0.0f) {
        nw4r::math::VEC3Scale(&gravity, &RPGolUtlVec::Y, -0.002f);
    }
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &gravity);
    nw4r::math::VEC3Add(mpPos, mpPos, &mVelocity);
    nw4r::math::VEC3Scale(&mVelocity, &mVelocity, 0.999f);

    if (!mIsSimulated || last) {
        // Roll
        RPGolVec3 work;
        nw4r::math::VEC3Cross(&work, &mRollAxis, &mpDir->x);
        nw4r::math::VEC3Add(&mpDir->x, &mpDir->x, &work);
        RPGolUtlVec::Normalize(mpDir->x, &mpDir->x);
        nw4r::math::VEC3Cross(&work, &mRollAxis, &mpDir->y);
        nw4r::math::VEC3Add(&mpDir->y, &mpDir->y, &work);
        nw4r::math::VEC3Scale(&work, &GetDir().x, Dot(mpDir->y, GetDir().x));
        nw4r::math::VEC3Sub(&work, &mpDir->y, &work);
        RPGolUtlVec::Normalize(work, &mpDir->y);
        nw4r::math::VEC3Cross(&mpDir->z, &mpDir->x, &mpDir->y);
        nw4r::math::VEC3Scale(&mRollAxis, &mRollAxis, 0.998f);
    }

    f32 limit = mAttr == 14 ? 0.05f : 0.0015f;
    if (!IsFlyingImpl() && LenSq(*mpPos - mPrevPos) < limit * limit) {
        mRestCount++;
    } else {
        mRestCount = 0;
    }

    if (mRestCount > 20) {
        if (1 << mAttr & lbl_804C4454) {
            StopImpl(last);
        } else {
            mRestCount = 0;
            mVelocity.Set(mNormal.x, 0.0f, mNormal.z);
            RPGolUtlVec::SetLength(mVelocity, &mVelocity, 0.02f);
        }
    }

    if (mStep > MAX_STEP) {
        StopImpl(last);
    }

    if ((!mIsSimulated || last) && mCupInFrame > 0 && mFrame == mCupInFrame - 5) {
        mpRumble->Start(RPGolPlayerManager::GetInstance()
                            ->GetCurrentPlayer()
                            ->GetController());
    }

    mPrevPos = *mpPos;
}

void RPGolBall::fn_80298C98(BOOL last) {
    RPGolVec3 normal;
    f32 depth;
    int hit = fn_802911D0(RPGolFieldManager::GetInstance(), *mpPos, &normal,
                          &depth, 0.5f);
    if (hit == 0) {
        return;
    }

    if (hit == 1) {
        if ((!mIsSimulated || last) && mSpeed > 0.1f) {
            mpSound->startSound(0x38u, 0);
        }
        fn_80298A44(normal, TRUE, depth, 0.5f, 0.5f);
    } else if (mSpeed > 0.8f || mStep % 60 < 12) {
        if ((!mIsSimulated || last) && unk148) {
            mpSound->startSound(0x37u, 0);
            if (hit == 2) {
                RPGolEffect effect("Gol_tree_leaf", *mpPos);
            }
            if (hit == 3) {
                RPGolEffect effect("Gol_tree_conifer", *mpPos);
            }
            unk148 = false;
        }
        nw4r::math::VEC3Scale(&mVelocity, &mVelocity, 0.98f);
    }
}

void RPGolBall::fn_80298A44(RPGolVec3 normal, BOOL flat, f32 depth, f32 bounce,
                            f32 friction) {
    mpPos->AddScaled(normal, depth);

    if (flat) {
        normal.y = 0.0f;
        RPGolUtlVec::Normalize(normal, &normal);
    }

    RPGolVec3 along;
    RPGolVec3 across;
    f32 impact = -Split(mVelocity, normal, &along, &across);

    RPGolVec3 axis;
    nw4r::math::VEC3Cross(&axis, &normal, &across);
    axis *= 2.0f;
    f32 t = RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(impact, 0.0f, 0.25f, 0.07f, 1.0f), 0.07f, 1.0f);
    nw4r::math::VEC3Lerp(&mRollAxis, &mRollAxis, &axis, t);

    if (impact > 0.0f) {
        nw4r::math::VEC3Scale(&along, &along, -bounce);
    }

    f32 loss = impact * friction;
    f32 len = nw4r::math::VEC3Len(&across);
    if (loss < len) {
        nw4r::math::VEC3Scale(&across, &across, loss / len);
    }

    mSpin = 0.0f;
    mSideSpin = 0.0f;
    mVelocity = across;
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &along);
}

void RPGolBall::fn_802988E0(BOOL last) {
    RPGolVec3 normal;
    f32 depth;
    if (fn_802911C8(RPGolFieldManager::GetInstance(), *mpPos, &normal, &depth,
                    0.5f)) {
        if ((!mIsSimulated || last) && mSpeed > 0.1f) {
            mpSound->startSound(0x4Au, 0);
            if (IsStrokeMode()) {
                fn_802A01A0(
                    RPGolPlayerManager::GetInstance()->GetCurrentPlayer(),
                    TRUE);
            }
        }

        RPGolVec3 along;
        f32 dot = nw4r::math::VEC3Dot(&mVelocity, &normal);
        f32 impact = -dot;
        nw4r::math::VEC3Scale(&along, &normal, dot);
        f32 friction = RPGolUtlInline::Clamp(
            RPGolUtlInline::MapBias(0.3f, impact, 0.5f, 0.0f, 0.001f, 0.3f),
            0.001f, 0.3f);
        fn_80298A44(normal, TRUE, depth, 0.7f, friction);
    }
}

BOOL RPGolBall::fn_802985B8(BOOL last) {
    BOOL hit = FALSE;

    RPGolVec3 normal;
    f32 depth;
    if (fn_802911C0(RPGolFieldManager::GetInstance(), *mpPos, &normal, &depth,
                    0.5f)) {
        RPGolVec3 along;
        RPGolVec3 across;
        f32 impact = -Split(mVelocity, normal, &along, &across);
        if (impact < 0.0f) {
            return FALSE;
        }

        if (!mIsSimulated || last) {
            if (!unk14A) {
                unk14A = true;
                RPSndAudioMgr::GetInstance()->startSystemSe(0u);
            }
            if (IsStrokeMode()) {
                fn_802A0164(
                    RPGolPlayerManager::GetInstance()->GetCurrentPlayer(),
                    TRUE);
            }
        }

        RPGolVec2 dir;
        RPGolMath::SubXZ(&dir, *mpPos,
                         fn_80292294(RPGolFieldManager::GetInstance()));
        RPGolMath::Normalize(&dir);
        dir.x *= 0.013f;
        dir.y *= 0.013f;

        if (depth < 0.0f) {
            mpPos->AddScaled(normal, -depth);
        }
        depth = nw4r::ut::Max(depth, 0.0f);
        RPGolUtlVec::SetLength(along, &along,
                               nw4r::ut::Min(impact, depth / 2.0f));

        f32 rate = mVelocity.y > 0.0f ? 0.1f : 0.98f;
        across.y *= rate;
        across.x = Lerp(0.9f, across.x, dir.x);
        across.z = Lerp(0.9f, across.z, dir.y);

        mVelocity = along;
        nw4r::math::VEC3Add(&mVelocity, &mVelocity, &across);
        if (mVelocity.y < -0.15f) {
            mVelocity.y *= 0.95f;
        }
        if (mVelocity.y < -0.05f && (!mIsSimulated || last)) {
            fn_80290B44(RPGolFieldManager::GetInstance(), 0.035f);
        }

        hit = TRUE;
    }

    return hit;
}

void RPGolBall::fn_80297A00(BOOL target, BOOL last) {
    RPGolKColManager* pKCol = RPGolKColManager::GetInstance();
    int count = 0;
    u16 maxAttr = 0;
    if (target) {
        maxAttr = 14;
    }

    VecRange normals;
    VecRange pushes;
    VecRange vels;
    FloatRange impacts;
    RPGolVec3 push;
    RPGolVec3 along;
    RPGolVec3 across;
    RPGolVec3 normal;

    fn_802A599C(pKCol, *mpPos, 0.5f);

    RPGolVec3 axis(0.0f, 0.0f, 0.0f);
    f32 impactSum = 0.0f;
    f32 impactTop = 0.0f;
    f32 depth;
    u16 attr;
    while (TRUE) {
        if (!fn_802A58A8(pKCol, &depth, &normal, &attr, TRUE)) {
            break;
        }
        if (attr == 0) {
            continue;
        }

        if (!(1 << attr & lbl_804C4458)) {
            switch (attr) {
            case 7: {
                if (mState != EState_Normal) {
                    break;
                }
                mState = EState_Water;
                if (!mIsSimulated || last) {
                    StartSplash(*mpPos);
                    PlayBound(7, last, mSpeed);
                }
                break;
            }
            case 13: {
                if (mState != EState_Normal) {
                    break;
                }
                mState = EState_3;
                PlayBound(13, last, mSpeed);
                break;
            }
            }
            continue;
        }

        count++;
        if (mVelocity.y < 0.25f && attr > maxAttr) {
            maxAttr = attr;
        }

        normals.Add(normal);
        nw4r::math::VEC3Scale(&push, &normal, depth);
        pushes.Add(push);

        f32 impact = -Split(mVelocity, normal, &along, &across);
        if (impact < 0.0f) {
            continue;
        }

        impacts.Add(impact);

        RPGolVec3 cross;
        nw4r::math::VEC3Cross(&cross, &normal, &across);
        axis += cross * impact;
        impactSum += impact;
        if (impact > impactTop) {
            impactTop = impact;
        }

        f32 friction = sFriction[attr];
        f32 bounce = sBounce[attr];
        if (!unk14B &&
            RPGolClubManager::GetInstance()->GetClubType() ==
                RPGolClubManager::EClub_IR &&
            (attr == 6 || attr == 9)) {
            friction = 0.48f;
            bounce = 0.5f;
        }

        f32 loss = impact * friction;
        f32 len = nw4r::math::VEC3Len(&across);
        if (loss < len) {
            nw4r::math::VEC3Scale(&across, &across, loss / len);
        }

        nw4r::math::VEC3Scale(&push, &along, -(1.0f + bounce));
        if (attr == 10) {
            push.y = nw4r::ut::Min(push.y, 0.1f);
        }
        nw4r::math::VEC3Sub(&push, &push, &across);
        vels.Add(push);
        mSpin = 0.0f;
        mSideSpin = 0.0f;
    }

    nw4r::math::VEC3Add(mpPos, mpPos, &pushes.min);
    nw4r::math::VEC3Add(mpPos, mpPos, &pushes.max);
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &vels.min);
    nw4r::math::VEC3Add(&mVelocity, &mVelocity, &vels.max);

    if (impactSum > 0.0f) {
        axis *= 1.0f / (impactSum / 2.0f);
        f32 t = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(impactTop, 0.0f, 0.25f, 0.07f, 1.0f), 0.07f,
            1.0f);
        nw4r::math::VEC3Lerp(&mRollAxis, &mRollAxis, &axis, t);
    }

    if (mState == EState_Water) {
        mVelocity.x *= 0.96f;
        mVelocity.y *= 0.97f;
        mVelocity.z *= 0.96f;
    }

    if (count > 0) {
        if (count > 1) {
            nw4r::math::VEC3Add(&normal, &normals.min, &normals.max);
            if (RPGolUtlVec::Normalize(normal, &normal) == 0.0f) {
                normal = RPGolUtlVec::Y;
            }
        }

        unk14B = true;
        f32 impact = impacts.GetSum();
        PlayBound(maxAttr, last, impact);

        if ((!mIsSimulated || last) && impact > 0.05f && mState != EState_Water) {
            if (mFrame < 15) {
                return;
            }

            f32 t = RPGolUtlInline::Clamp(
                RPGolUtlInline::Map(impact, 0.05f, 0.5f, 0.0f, 1.0f), 0.0f,
                1.0f);
            switch (maxAttr) {
            case 12: {
                RPGolEffect effect("Gol_rock_bound", *mpPos, normal);
                break;
            }
            case 1: {
                RPGolEffect effect("Gol_fairway_bound", *mpPos, normal, 0.5f);
                effect.setLife(Lerp(t, 35.0f, 45.0f));
                effect.setEmitRatio(Lerp(t, 5.0f, 15.0f));
                effect.setPowerSpecDir(Lerp(t, 0.1f, 0.3f));
                effect.setPowerRadiationDir(Lerp(t, 0.2f, 0.4f));
                break;
            }
            case 2:
            case 4: {
                RPGolEffect effect("Gol_rough_bound", *mpPos, normal, 0.5f);
                effect.setLife(Lerp(t, 35.0f, 45.0f));
                effect.setEmitRatio(Lerp(t, 5.0f, 15.0f));
                effect.setPowerSpecDir(Lerp(t, 0.1f, 0.3f));
                effect.setPowerRadiationDir(Lerp(t, 0.2f, 0.4f));
                break;
            }
            case 3:
            case 16: {
                if (mState != EState_Water) {
                    nw4r::math::VEC2 scale(Lerp(t, 0.8f, 1.0f),
                                           Lerp(t, 0.6f, 0.8f));
                    RPGolEffect effect("Gol_bunker_fall", *mpPos, normal, 0.5f);
                    effect.setPowerSpecDir(Lerp(t, 0.25f, 0.5f));
                    effect.setPowerRadiationDir(Lerp(t, 0.2f, 0.4f));
                    effect.setEmitEmitDiv(Lerp(t, 3.0f, 8.0f));
                    effect.setParticleScale(scale);
                }
                break;
            }
            }
        }
    } else {
        normal.x = 0.0f;
        normal.y = 1.0f;
        normal.z = 0.0f;
    }

    if (mState == EState_Normal &&
        mpPos->y < GetMinHeight(RPGolKColManager::GetInstance()) - 100.0f) {
        maxAttr = 4;
        Stop();
    }

    mContacts.Push(Contact(maxAttr, normal));

    if (mState == EState_Normal) {
        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, *mpPos);
        RPGolVec3 ground;
        u16 groundAttr;
        u32 flags;
        if (fn_802A3DE4(pKCol, xz, &ground, NULL, &groundAttr, &flags)) {
            if (flags & 0x20) {
                mState = EState_OB;
            }
            if (groundAttr != 7 && groundAttr != 12) {
                mGroundPos = ground;
            }
        }
    } else {
        mStateCount++;
    }
}

// NOTE: Not matching. The original passes both colors in one stack slot, and
// this version uses two. Tried const, reference and scoped colors, one or two
// copies of WHITE, a loop and inline helpers.
void RPGolBall::DrawShadow() {
    nw4r::math::MTX34 mtx;
    RPGolUtlMtx2::MakeFlipMtx(*mpPos, &mtx, 500.0f, 1.0f);

    EGG::DrawGX::BeginDrawCornY();
    GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_FRONT);
    GXColor color = EGG::DrawGX::WHITE;
    EGG::DrawGX::DrawCornY(EGG::DrawGX::CIRCLE_32, mtx, color);

    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);
    EGG::DrawGX::DrawCornY(EGG::DrawGX::CIRCLE_32, mtx, color);
}

f32 RPGolBall::fn_8029792C() {
    return 0.5f;
}

f32 RPGolBall::fn_80297924() {
    return 200.0f;
}

BOOL RPGolBall::IsFlying() const {
    BOOL flying = FALSE;
    if ((mStep < 8 || mAttr == 0) && mState != EState_Water) {
        flying = TRUE;
    }
    return flying;
}

void RPGolBall::ShootSwing(f32 power, RPGolSwing* pSwing) {
    RPGolVec3 vel;
    f32 spin;
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
    RPGolClubManager::GetInstance()->GetClub()->Shoot(
        power, pPlayer->mShotDir, pPlayer->mGroundAttr, &vel, &spin);
    Shoot(vel, pSwing, spin, 0.0f);
}

void RPGolBall::Stop() {
    StopImpl(FALSE);
}

// NOTE: Not matching. Only registers differ: the original keeps the cup in r29
// and this in r28. Tried about 30 orders of the declarations, getters for the
// position and forms of RPGolRing::GetLast.
BOOL RPGolBall::fn_802974B0(RPGolVec3* pPos, u16* pAttr) {
    const RPGolVec3& rCup = fn_80292294(RPGolFieldManager::GetInstance());

    RPGolVec2 dir;
    RPGolMath::SubXZ(&dir, rCup, mGroundPos);
    RPGolVec3 pos(mGroundPos);
    RPGolMath::Normalize(&dir);

    spFlagRing->Fill(false);
    RPGolKColManager* pKCol = RPGolKColManager::GetInstance();

    while (!spFlagRing->GetLast(0) || !spFlagRing->GetLast(1) ||
           !spFlagRing->GetLast(2)) {
        AddXZ(&pos, dir, 15.0f);

        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, pos);
        u16 attr;
        if (fn_802A3DE4(pKCol, xz, &pos, NULL, &attr, NULL)) {
            spPosRing->Push(pos);
            spFlagRing->Push(1 << attr & (1 << 1 | 1 << 2 | 1 << 6 | 1 << 9 |
                                          1 << 15));
            spAttrRing->Push(attr);
            if (1 << attr & (1 << 4 | 1 << 5 | 1 << 16)) {
                return FALSE;
            }
        } else {
            return FALSE;
        }
    }

    const RPGolVec3& rPos = spPosRing->GetLast(1);
    if (nw4r::math::VEC3DistSq(
            &RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos,
            &rCup) < nw4r::math::VEC3DistSq(&rPos, &rCup)) {
        return FALSE;
    }

    if (pPos != NULL) {
        *pPos = rPos;
    }
    if (pAttr != NULL) {
        *pAttr = spAttrRing->GetLast(1);
    }
    return TRUE;
}

void RPGolBall::CalcEffect() {
    if (!mIsSimulated) {
        RPGolVec3 pos(
            RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos);
        pos.y += 0.15f;
        mpTail->setPos(*mpPos);
        mpTeeSet->setPos(pos);
        mpTail->update();
        mpTeeSet->update();
    }
}

void RPGolBall::fn_802973DC() {
    fn_80291044(RPGolFieldManager::GetInstance(), unkBC, unkC0, *mpPos);
}

BOOL RPGolBall::IsTimeUp() const {
    return mStep > MAX_STEP;
}

void RPGolBall::CalcSound() {
    if (mIsMoving && !IsFlying()) {
        f32 volume = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(mSpeed, 0.0f, 0.5f, 0.0f, 1.0f), 0.0f, 1.0f);
        mpSound->fn_802B7AD0(mAttr, volume);
    }
    mpSound->set3DPosition(*mpPos);
}

void RPGolBall::PlayBound(u16 attr, BOOL last, f32 speed) {
    if (mIsSimulated && !last) {
        return;
    }

    if (attr == 11) {
        if (!unk149) {
            unk149 = true;
            mpSound->fn_802B7C0C(11, 1.0f);
        }
    } else if (attr == 10) {
        f32 volume = fn_8029683C(
            RPGolUtlInline::Map(speed, 0.01f, 0.1f, 0.0f, 1.0f), 0.0f, 1.0f);
        mpSound->fn_802B7C0C(attr, volume);
    } else if (speed > 0.05f && mFrame >= 15) {
        f32 volume = fn_8029683C(
            RPGolUtlInline::Map(speed, 0.05f, 0.5f, 0.0f, 1.0f), 0.0f, 1.0f);
        if (mState == EState_Water) {
            mStateCount++;
            if (mStateCount >= 20) {
                return;
            }
        }
        mpSound->fn_802B7C0C(attr, volume);
    }
}

BOOL RPGolBall::IsInCup() const {
    return IsInCupImpl(mAttr, mpPos->y);
}

BOOL RPGolBall::IsEndInCup() const {
    return IsInCupImpl(mEndAttr, mEndPos.y);
}

BOOL RPGolBall::IsOnGreen() const {
    return IsGreenAttr(mAttr);
}

BOOL RPGolBall::IsOnTee() const {
    return mAttr == 15;
}

f32 RPGolBall::GetCupDistance() const {
    const RPGolVec3& rPos = *mpPos;
    const RPGolVec3& rCup = fn_80292294(RPGolFieldManager::GetInstance());
    RPGolVec2 diff(rPos.x - rCup.x, rPos.z - rCup.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

void RPGolBall::HideTee() {
    mpTeeSet->forceKill();
}
