#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPGolScene/RPGolAvatar.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClub.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolEffect.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSwing.h>
#include <Pack/RPSports/RPGolScene/RPGolSystemSound.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <egg/core.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

static inline f32 DegToRad(f32 deg) {
    return NW4R_MATH_DEG_TO_RAD(deg);
}

//! Largest angle of the posture animations
static f32 sMaxPosture = DegToRad(30.0f);

static inline BOOL IsStrokeMode() {
    int mode = RPGolConfig::GetInstance()->GetMode();
    return mode == RPGolConfig::EMode_NineHoles ||
           mode == RPGolConfig::EMode_Beginner ||
           mode == RPGolConfig::EMode_Intermediate ||
           mode == RPGolConfig::EMode_Expert;
}

static inline BOOL IsPutter() {
    return RPGolClubManager::GetInstance()->GetClubType() ==
           RPGolClubManager::EClub_PT;
}

static inline f32 StepUp(f32 x, f32 step, f32 max) {
    f32 next = x + step;
    return next > max ? max : next;
}

static inline f32 StepDown(f32 x, f32 step, f32 min) {
    f32 next = x - step;
    return next < min ? min : next;
}

static inline f32 Approach(f32 value, f32 target, f32 rate) {
    return value + rate * (target - value);
}

static inline f32 RandF(f32 max) {
    return max * RPUtlRandom::getF32();
}

static inline f32 DistXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

/**
 * @brief Gets the length of the swing animations of the current club
 */
static inline int GetSwingFrameNum() {
    return IsPutter() ? 60 : 120;
}

static inline void SetBallAttr(RPGolBall* pBall, const u16& rAttr) {
    pBall->mAttr = pBall->mGroundAttr = rAttr;
}

/**
 * @brief Starts the sound of a ball that is lost
 */
static inline void StartLostSe() {
    if (IsStrokeMode()) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x39u);
    }
}

RPGolPlayer::RPGolPlayer() {
    mpSwing = new RPGolSwing();
    mpSound = new RPGolSystemSound();
    unkC8 = false;
}

EGG::CoreController* RPGolPlayer::GetController() const {
    return EGG::CoreControllerMgr::instance()->getNthController(mChannel);
}

void RPGolPlayer::Create(int player) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

    RPSysKokeshiGenInfo info;
    info.SetGenType(RPSysKokeshiManager::cGenType_Player);
    info.SetPlayerNo(player);
    info.SetBodyType(2);
    info.SetHandType(1);
    info.SetWidth(128);
    info.SetHeight(128);
    info.SetResolution(RFLResolution_128M);
    info.SetOverSampling(true);
    info.SetIconBGType(static_cast<RFLIconBGType>(0));
    info.SetEdge(false);
    info.SetIconView(RPSysKokeshiManager::cIconView_Front);
    info.SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);

    mpAvatar = new RPGolAvatar(&info);

    RPSysKokeshiIcon* pIcon = new RPSysKokeshiIcon(&info);
    mpFaceImage = pIcon->GetResTIMG();

    unk80 = pPlayer->GetHandPrimary();
    mChannel = RPSportsPlayerMgr::GetInstance()->GetChannel(player);
    mpSound->mRemoteFlag = 1 << mChannel;
}

void RPGolPlayer::LoadResource() {
    mpAvatar->LoadModel();
}

inline void RPGolPlayer::UpdateSideDir() {
    mSideDir.x = -mShotDir.y;
    mSideDir.y = mShotDir.x;
    RPGolClubManager::GetInstance()->ResetSearch();
}

/**
 * @brief Turns the player along a direction
 */
inline void RPGolPlayer::AimAt(const RPGolVec3& rDir) {
    RPGolMath::NormalizeXZ(&mShotDir, rDir);
    mShotAngle = RPGolMath::ToAngle(mShotDir);
}

/**
 * @brief Turns the player to the pin, with a small random error
 */
inline void RPGolPlayer::AimAtPin(BOOL noError) {
    AimAt(RPGolFieldManager::GetInstance()->GetPinPos() - mBallPos);

    if (!noError && !IsPutt()) {
        f32 error =
            1.0f - 2.0f * RPGolMathTrig::fn_802A3CF4(0.95f, RandF(1.0f));
        mShotAngle += DegToRad(0.2f * error);
        RPGolMath::FromAngle(&mShotDir, mShotAngle);
    }

    UpdateSideDir();
}

void RPGolPlayer::Reset(int player) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

    mScore = 0;
    mResult = EResult_None;
    mIsHoleOut = false;
    mpBall = RPGolBallManager::GetInstance()->GetBall(player);
    mpSwing->InitController();

    mBallPos = RPGolFieldManager::GetInstance()->fn_802922EC();
    if (RPGolFieldManager::GetInstance()->IsFirstLevel()) {
        mGroundAttr = RPGolKColManager::EAttribute_Tee;
        mBallPos.y += 0.45f;
    } else {
        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, mBallPos);
        RPGolKColManager::GetInstance()->FindGround(xz, NULL, NULL,
                                                    &mGroundAttr, NULL);
    }

    const RPGolVec3* pTeeDir = RPGolFieldManager::GetInstance()->GetTeeDir();
    BOOL noError = mGroundAttr == RPGolKColManager::EAttribute_Green ||
                   mGroundAttr == RPGolKColManager::EAttribute_GreenEdge;
    if (pTeeDir != NULL) {
        AimAt(*pTeeDir);
        UpdateSideDir();
    } else {
        AimAtPin(noError);
    }

    mIsMapZoomed = false;
    unk38 = pPlayer->GetSkillLevel(0) <= 80.0f;
    mpAvatar->SetReverseCulling(unk80);

    SetupStance(FALSE);

    mNextPos = mBallPos;
    mNextAttr = mGroundAttr;
    unk7C = 1;
}

void RPGolPlayer::SetupTee(BOOL keepPos, BOOL noError) {
    if (!keepPos) {
        mBallPos = RPGolFieldManager::GetInstance()->fn_802922EC();
        AimAtPin(noError);
    }

    RPGolVec2 xz;
    RPGolMath::GetXZ(&xz, mBallPos);
    RPGolKColManager::GetInstance()->FindGround(xz, NULL, NULL, &mGroundAttr,
                                                NULL);

    mpBall->GetPos() = mBallPos;
    SetBallAttr(mpBall, mGroundAttr);

    mNextPos = mBallPos;
    mNextAttr = mGroundAttr;

    CalcStance(TRUE);
}

void RPGolPlayer::SetupShot(BOOL retry) {
    if (retry) {
        SetResult(FALSE, retry);
        mBallPos = mNextPos;
        mGroundAttr = mNextAttr;
        SetBallAttr(mpBall, mGroundAttr);
    } else {
        mScore = unk7C;
        mBallPos = mNextPos;
        mGroundAttr = mNextAttr;
        mpBall->GetPos() = mBallPos;
        SetBallAttr(mpBall, mGroundAttr);

        switch (mResult) {
        case EResult_None:
        case EResult_GiveUp:
            break;

        default:
            if (mpBall->IsOnTee()) {
                AimAt(*RPGolFieldManager::GetInstance()->GetTeeDir());
                UpdateSideDir();
            } else {
                AimAtPin(FALSE);
            }
            break;
        }

        if (IsPutter()) {
            mStanceRate = CalcStanceRate(DistXZ(
                mBallPos, RPGolFieldManager::GetInstance()->GetPinPos()));
        } else {
            mStanceRate = 1.0f;
        }

        unk34 = true;
        unk35 = false;
    }

    SetupStance(retry);
}

void RPGolPlayer::ResetSwing() {
    mpSwing->StartPractice();
}

void RPGolPlayer::SetupStance(BOOL retry) {
    if (!retry) {
        RPGolFieldManager::GetInstance()->CalcGrid();
    }

    if (!retry) {
        unk74 = 0.0f;
        unk90 = 0.0f;
        mpSwing->Reset(unk80);
        mpAvatar->ResetBlend();
    }

    RPGolVec3 pos;
    FindStance(&pos);
    SetStance(pos, !retry);

    unk70 = RPGolFieldManager::GetInstance()->CountNearTrees(mBallPos, 200.0f);

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    pArg->mSide = unk80 == 0;
    pArg->mIsWindVisible = !IsOnGreen();

    for (int i = 0; i < 8; i++) {
        mSeState[i] = 0;
    }
}

void RPGolPlayer::StartSe(int se) {
    if (mSeState[se] >= 3 || mSeState[4] != 0 || mSeState[5] != 0) {
        return;
    }

    PlaySe(se);
    mSeState[se] = 3;
}

void RPGolPlayer::RequestSe(int se) {
    if (mSeState[se] >= 2 || mSeState[4] != 0 || mSeState[5] != 0) {
        return;
    }

    mSeState[se] = 2;
}

void RPGolPlayer::RequestLowSe(int se) {
    if (mSeState[se] >= 1 || mSeState[4] != 0 || mSeState[5] != 0) {
        return;
    }

    mSeState[se] = 1;
}

void RPGolPlayer::PlaySe(int se) {
    if (se != 4 && se != 5) {
        if (mSeState[4] != 0 || mSeState[5] != 0) {
            return;
        }
    } else if (se != 4 && mSeState[5] != 0) {
        return;
    }

    if (mSeState[6] != 0 && se != 3 && se != 0 && se != 5) {
        return;
    }

    switch (se) {
    case 0:
        mpSound->Start(0x59);
        break;
    case 1:
        mpSound->Start(0x5A);
        break;
    case 2:
        mpSound->Start(0x5B);
        break;
    case 3:
        mpSound->Start(0x60);
        break;
    case 4:
        mpSound->Start(0x5C);
        break;
    case 5:
        mpSound->Start(0x5D);
        break;
    case 6:
        mpSound->Start(0x5F);
        break;
    case 7:
        mpSound->Start(0x5E);
        break;
    }
}

void RPGolPlayer::StartRequestedSe() {
    for (int i = 0; i < 8; i++) {
        if (mSeState[i] == 2) {
            PlaySe(i);
        }
    }
}

void RPGolPlayer::StartLowSe() {
    for (int i = 0; i < 8; i++) {
        if (mSeState[i] == 1) {
            PlaySe(i);
        }
    }
}

/**
 * @brief Finds the point where the player stands
 *
 * @return Whether the point touches the ground
 */
inline BOOL RPGolPlayer::FindFoot(const RPGolVec3& rBallPos, RPGolVec3* pFoot,
                                  RPGolVec3* pNormal, f32* pAngle) const {
    f32 length = RPGolClubManager::GetInstance()->GetClub()->VF_0x30();
    // Direction from the ball to the player
    RPGolVec2 dir = unk80 ? mSideDir : -mSideDir;

    if (RPGolKColManager::GetInstance()->FindSlope(
            rBallPos, dir, RPGolKColManager::MASK_GROUND, pFoot, pNormal, NULL,
            pAngle, length, DegToRad(85.0f), DegToRad(-85.0f), 1.0f)) {
        return TRUE;
    }

    *pFoot = rBallPos;
    pFoot->x += dir.x * length;
    pFoot->z += dir.y * length;
    return FALSE;
}

// NOTE: Does not match yet: 15 instructions differ. The first call of FindSlope
// loads MASK_GROUND later in the original, and the clamped slope is in f4, not
// f1. Tried: a wrapper of FindSlope, a local for the mask, the order and form
// of the two locals at the end, and other forms of DegToRad and Clamp. The
// slope moves to f4 when dist is (1.0f - unk74) * 3.0f, but that adds
// instructions. A getter, a default argument or a reference for the mask did not
// move its load.
// About 30 more: other types of the mask and of the parameter, inline members of
// RPGolKColManager that add the mask, and a lerp for dist.
// The slope is in f4 when dist comes from a lerp with const f32& parameters
// (a + t * (b - a)), but then b - a is not folded (one instruction too many).
// With "const u32 mask = MASK_GROUND;" at the top of FindFoot the first call
// here takes the mask from r31, at the right place, but SetStance gets longer.
void RPGolPlayer::FindStance(RPGolVec3* pBallPos) const {
    RPGolKColManager* pCol = RPGolKColManager::GetInstance();
    BOOL valid = TRUE;
    RPGolVec2 dir = unk80 ? mSideDir : -mSideDir;

    RPGolVec3 pos;
    RPGolVec3 near;
    RPGolVec3 far;

    pCol->FindSlope(mBallPos, dir, RPGolKColManager::MASK_GROUND, &pos, NULL, NULL, NULL, 0.0f,
                    DegToRad(85.0f), DegToRad(-85.0f),
                    RPGolBall::fn_8029792C());
    if (!FindFoot(pos, &near, NULL, NULL)) {
        valid = FALSE;
    }

    pCol->FindSlope(mBallPos, dir, RPGolKColManager::MASK_GROUND, &pos, NULL, NULL, NULL, 3.0f,
                    DegToRad(85.0f), DegToRad(-85.0f),
                    RPGolBall::fn_8029792C());
    if (!FindFoot(pos, &far, NULL, NULL)) {
        valid = FALSE;
    }

    f32 slope = 0.0f;
    if (valid) {
        slope = RPGolUtlInline::Clamp(
            -(57.29578f * RPGolMath::GetSlope(-dir, near - far)),
            -85.0f, 85.0f);
    }

    f32 minAngle = DegToRad(slope);
    f32 dist = 3.0f + unk74 * -3.0f;
    pCol->FindSlope(mBallPos, dir, RPGolKColManager::MASK_GROUND, pBallPos,
                    NULL, NULL, NULL, dist, DegToRad(85.0f), minAngle,
                    RPGolBall::fn_8029792C());
}

// NOTE: Does not match yet: only the load of MASK_GROUND in FindFoot is too early
// (see FindStance), which also swaps r6 and r7 there. The mask is loaded last as
// in the original when FindFoot has locals for the radius, the largest and the
// smallest angle, in this order. But then 1.0f and the instance move, and
// FindStance gets worse. Tried: all orders of these locals, wrappers of FindSlope
// with the mask at other places, and other types of the mask.
void RPGolPlayer::SetStance(const RPGolVec3& rBallPos, BOOL force) {
    RPGolClub* pClub = RPGolClubManager::GetInstance()->GetClub();
    f32 length = pClub->VF_0x30();
    f32 lean = DegToRad(pClub->VF_0x34());

    RPGolDir body;
    RPGolDir foot;
    RPGolVec3 footPos;
    RPGolVec3 normal;
    f32 angle;

    if (FindFoot(rBallPos, &footPos, &normal, &angle)) {
        RPGolVec3 dir = rBallPos - footPos;
        RPGolUtlVec::Normalize(dir, &dir);
        RPGolUtlMtx::FromDirUp(&body, dir, normal);

        f32 arm =
            NW4R_MATH_PI / 2.0f -
            RPGolMathTrig::Acos((1.0f - RPGolBall::fn_8029792C()) / length);

        RPGolVec2 levelZ(-body.x.z, body.x.x);
        f32 slope = RPGolUtlVec::GetAngle(
            body.z, RPGolVec3(levelZ.x, 0.0f, levelZ.y), body.x);

        f32 posture;
        f32 diff;
        f32 base;
        base = RPGolUtlVec::GetAngle(body.z, dir, body.x) - arm;
        diff = base - slope;
        posture =
            RPGolUtlInline::Clamp(lean + diff, -sMaxPosture, sMaxPosture);
        lean += base - posture;
        unkC0 = 57.29578f * posture;

        RPGolVec2 levelX(body.z.z, -body.z.x);
        f32 roll = RPGolUtlVec::GetAngle(
            body.x, RPGolVec3(levelX.x, 0.0f, levelX.y), body.z);

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotXYZRad(&mtx, lean, 0.0f,
                                   Approach(roll, 0.0f, 0.5f));
        RPGolUtlMtx::Rotate(&body, mtx);

        RPGolDir ground;
        RPGolUtlMtx::FromUpDir(&ground, normal, body.z);
        RPGolUtlMtx::MultTranspose(&foot, ground, body);

        footPos.AddScaled(body.y, -1.0f);
    } else {
        footPos.y -= 1.0f - RPGolBall::fn_8029792C();
        RPGolUtlMtx::FromDirXZ(&body, mSideDir);
        foot.SetIdentity();
    }

    if (force || 0.0f != unk74) {
        mAvatarPos = footPos;
    } else {
        mAvatarPos.x = footPos.x;
        mAvatarPos.y = Approach(mAvatarPos.y, footPos.y, 0.3f);
        mAvatarPos.z = footPos.z;
    }

    if (force) {
        RPGolUtlMtx::ToQuat(body, &unkA0);
    } else {
        nw4r::math::QUAT quat;
        RPGolUtlMtx::ToQuat(body, &quat);
        nw4r::math::C_QUATSlerp(&unkA0, &unkA0, &quat, 0.3f);
        PSQUATNormalize(unkA0, unkA0);
    }

    if (force) {
        RPGolUtlMtx::ToQuat(foot, &unkB0);
    } else {
        nw4r::math::QUAT quat;
        RPGolUtlMtx::ToQuat(foot, &quat);
        nw4r::math::C_QUATSlerp(&unkB0, &unkB0, &quat, 0.3f);
        PSQUATNormalize(unkB0, unkB0);
    }
}

void RPGolPlayer::CalcStance(BOOL force) {
    RPGolVec3 pos;
    FindStance(&pos);
    SetStance(pos, force);
}

void RPGolPlayer::Calc() {
    f32 rate = 1.0f;
    if (IsPutter()) {
        f32 dist;
        if (mpSwing->mIsPractice) {
            dist = DistXZ(
                RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos(),
                mBallPos);
        } else {
            dist = DistXZ(mBallPos,
                          RPGolFieldManager::GetInstance()->GetPinPos());
        }
        rate = CalcStanceRate(dist);
    }

    if (unk34) {
        mStanceRate += 0.03f * (rate - mStanceRate);
    } else if (unk35) {
        mStanceRate *= IsPutter() ? 0.9f : 0.64f;
    } else {
        mStanceRate *= 0.9f;
    }
    mpAvatar->SetStanceRate(mStanceRate);

    CalcStance(FALSE);

    RPGolPose pose;
    RPGolUtlMtx::FromQuat(&pose.dir, unkB0);
    mpAvatar->SetFootMtx(pose.ToMtx());

    pose.pos = mAvatarPos;
    RPGolUtlMtx::FromQuat(&pose.dir, unkA0);
    mpAvatar->Calc(pose, IsOnGreen());

    HoldAmbientSe();
}

void RPGolPlayer::CalcModel() {
    mpAvatar->CalcModel(RPGolClubManager::GetModel(FALSE), unk80);

    if (!RPGolPlayerManager::IsGaugeHidden()) {
        mpSwing->StartEffect();
        mpSwing->CalcModel();
    } else {
        mpSwing->KillEffect();
    }
}

void RPGolPlayer::SetResult(BOOL giveUp, BOOL retry) {
    if (giveUp) {
        mResult = EResult_GiveUp;
        return;
    }

    mResult = EResult_Normal;
    if (!retry) {
        if (mpBall->IsInCup()) {
            mResult = EResult_CupIn;
        }

        if (mpBall->mAttr == RPGolKColManager::EAttribute_OB ||
            mpBall->mAttr == RPGolKColManager::EAttribute_SandOB ||
            mpBall->mState == RPGolBall::EState_OB ||
            mpBall->mState == RPGolBall::EState_3 || mpBall->IsTimeUp()) {
            mResult = EResult_OB;
            StartLostSe();
        }

        if (mpBall->mState == RPGolBall::EState_Water) {
            mResult = EResult_Water;
            StartLostSe();
        }
    }

    BOOL findGround = TRUE;
    if (RPGolConfig::IsTraining()) {
        mNextPos = RPGolFieldManager::GetInstance()->fn_802922EC();
        if (RPGolConfig::GetInstance()->IsTarget()) {
            mNextAttr = RPGolKColManager::EAttribute_Tee;
            mNextPos.y += 0.45f;
        }
    } else {
        switch (mResult) {
        case EResult_CupIn:
            findGround = FALSE;
            break;

        case EResult_OB:
            findGround = FALSE;
            break;

        case EResult_Water:
            if (!mpBall->fn_802974B0(&mNextPos, &mNextAttr)) {
                findGround = FALSE;
            }
            break;

        default:
            mNextPos = mpBall->GetPos();
            mNextAttr = mpBall->mAttr;
            break;
        }
    }

    if (IsStrokeMode() && !retry) {
        switch (mResult) {
        case EResult_OB:
        case EResult_Water:
            unk7C = mScore + 2;
            break;

        default:
            unk7C = mScore + 1;
            break;
        }
    }

    if (findGround && !RPGolConfig::GetInstance()->IsTarget()) {
        RPGolKColManager* pCol = RPGolKColManager::GetInstance();
        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, mNextPos);
        if (pCol->FindGround(xz, &mNextPos, NULL, &mNextAttr, NULL)) {
            mNextPos.y += RPGolBall::fn_8029792C();
            mNextAttr = pCol->CheckBunker(mNextPos, mNextAttr);
        }
    }
}

void RPGolPlayer::Turn(BOOL left, BOOL right) {
    if (left) {
        if (mTurnSpeed < 0.0f) {
            mTurnSpeed = 0.0f;
        }
        mTurnSpeed = StepUp(mTurnSpeed, 0.00035f, 0.02f);
        mShotAngle += mTurnSpeed;
        RPGolMath::FromAngle(&mShotDir, mShotAngle);
        UpdateSideDir();
    } else if (mTurnSpeed > 0.0f) {
        mTurnSpeed = 0.0f;
    }

    if (right) {
        if (mTurnSpeed > 0.0f) {
            mTurnSpeed = 0.0f;
        }
        mTurnSpeed = StepDown(mTurnSpeed, 0.00035f, -0.02f);
        mShotAngle += mTurnSpeed;
        RPGolMath::FromAngle(&mShotDir, mShotAngle);
        UpdateSideDir();
    } else if (mTurnSpeed < 0.0f) {
        mTurnSpeed = 0.0f;
    }

    if (left || right) {
        mpSound->holdSound(
            static_cast<u32>(0xB5),
            1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
        mpSound->holdSound(
            static_cast<u32>(0xB6),
            1 << RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mChannel);
    }
}

BOOL RPGolPlayer::CalcSwing() {
    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    if (mpSwing->mIsPractice) {
        if (IsPutter()) {
            if (mpSwing->IsFinish()) {
                unk34 = true;
                unk35 = false;
            }
        } else if (pBall->IsPredicted() &&
                   pBall->mFrame > pBall->mHighestFrame) {
            unk34 = true;
            unk35 = false;
        }
    }

    if (mpSwing->Calc(static_cast<RPSysCoreController*>(GetController()),
                      &unk90)) {
        unk34 = false;
        unk35 = true;
        return TRUE;
    }
    return FALSE;
}

BOOL RPGolPlayer::CalcAddress(BOOL address) {
    if (address) {
        if (0.0f == unk74) {
            mpAvatar->StartReadySe();
        }
        unk74 = StepUp(unk74, 0.167f, 1.0f);
    } else {
        if (1.0f == unk74) {
            mpAvatar->StartUnreadySe();
        }
        unk74 = StepDown(unk74, 0.167f, 0.0f);
    }
    return TRUE;
}

void RPGolPlayer::CalcSwingPose() {
    mpAvatar->SetSwingFrame(unk90 * GetSwingFrameNum());

    f32 rate = 1.0f - unkC0 / 30.0f;
    if (rate > 1.0f) {
        mpAvatar->SetBlendWeight(rate - 1.0f, 2.0f - rate, 0.0f);
    } else {
        mpAvatar->SetBlendWeight(0.0f, rate, 1.0f - rate);
    }
}

f32 RPGolPlayer::GetShotPower() const {
    return mpSwing->GetShotPower(TRUE);
}

BOOL RPGolPlayer::IsSwingReady() const {
    return mpSwing->mPhase == RPGolSwing::EPhase_Ready ||
           mpSwing->mPhase == RPGolSwing::EPhase_Return;
}

void RPGolPlayer::OnChangeClub() {
    mpSwing->OnChangeClub();
}

/**
 * @brief Holds the sounds of the place where the ball lies
 */
void RPGolPlayer::HoldAmbientSe() {
    switch (mGroundAttr) {
    case RPGolKColManager::EAttribute_Tee:
        mpSound->holdSound(static_cast<u32>(0x62));
        break;

    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
        mpSound->holdSound(static_cast<u32>(0x63));
        break;

    case RPGolKColManager::EAttribute_Rough:
        if (unk70 >= 3) {
            mpSound->holdSound(static_cast<u32>(0x61));
            break;
        }
        // Fall through

    default:
        mpSound->holdSound(static_cast<u32>(0x64));
        break;
    }

    if (RPGolConfig::IsFieldType1()) {
        mpSound->holdSound(static_cast<u32>(0x65));
    }
    if (RPGolConfig::IsFieldType2()) {
        mpSound->holdSound(static_cast<u32>(0x66));
    }
}

/**
 * @brief Gets the width of the stance for a putt
 */
f32 RPGolPlayer::CalcStanceRate(f32 dist) const {
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(0.0f, 1.0f, 0.0f, 25.0f, dist), 0.0f, 1.0f);
}

f32 RPGolPlayer::GetPinDistance() const {
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    return nw4r::math::FSqrt(nw4r::math::VEC3DistSq(&mBallPos, &rPin));
}

f32 RPGolPlayer::GetPinDistanceXZ() const {
    return DistXZ(mBallPos, RPGolFieldManager::GetInstance()->GetPinPos());
}

BOOL RPGolPlayer::IsMaxScore() const {
    return unk7C >= RPGolConfig::GetCurrentPar() * 3;
}

void RPGolPlayer::SetHoleOut() {
    mIsHoleOut = true;
}

void RPGolPlayer::SetMaxScore() {
    mIsHoleOut = true;
    mScore = RPGolConfig::GetCurrentPar() * 3;
}

void RPGolPlayer::FinishSwing() {
    mpSwing->Finish();
}

void RPGolPlayer::EndStance(bool enable) {
    unk35 = enable;
    unk34 = false;
}
