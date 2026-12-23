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

static RPGolVec2 Negate(const RPGolVec2& rVec) {
    return RPGolVec2(-rVec.x, -rVec.y);
}

static inline f32 RandF(f32 max) {
    return max * RPUtlRandom::getF32();
}

static inline f32 DistXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

/**
 * @brief Starts the sound of a ball that is lost
 */
static inline void StartLostSe() {
    if (IsStrokeMode()) {
        RPSndAudioMgr::GetInstance()->playSystemSe(0x39);
    }
}

RPGolPlayer::RPGolPlayer() {
    mpSwing = new RPGolSwing();
    mpSound = new RPGolSystemSound();
    unkC8 = false;
}

RPGolPlayer::~RPGolPlayer() {}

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
    mSideDir.Set(-mShotDir.y, mShotDir.x);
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

/**
 * @brief Gets the width of the stance for a putt
 */
inline f32 RPGolPlayer::CalcStanceRate(f32 dist) const {
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(dist, 0.0f, 25.0f, 0.0f, 1.0f), 0.0f, 1.0f);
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
    unk38 = pPlayer->GetSkillLevel(0) >= 80.0f;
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
    mpBall->mAttr = mpBall->mGroundAttr = mGroundAttr;

    mNextPos = mBallPos;
    mNextAttr = mGroundAttr;

    RPGolVec3 pos;
    FindStance(&pos);
    SetStance(pos, TRUE);
}

void RPGolPlayer::SetupShot(BOOL retry) {
    if (retry) {
        SetResult(FALSE, retry);
        mBallPos = mNextPos;
        mGroundAttr = mNextAttr;
        mpBall->mAttr = mpBall->mGroundAttr = mGroundAttr;
    } else {
        mScore = unk7C;
        mBallPos = mNextPos;
        mGroundAttr = mNextAttr;
        mpBall->GetPos() = mBallPos;
        mpBall->mAttr = mpBall->mGroundAttr = mGroundAttr;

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
    pArg->mSide = !unk80;
    pArg->mIsWindVisible = !IsOnGreen();

    for (int i = 0; i < 8; i++) {
        mSeState[i] = 0;
    }
}

void RPGolPlayer::StartSe(int se) {
    if (mSeState[se] >= 3 || IsResultSe()) {
        return;
    }

    PlaySe(se);
    mSeState[se] = 3;
}

void RPGolPlayer::RequestSe(int se) {
    if (mSeState[se] >= 2 || IsResultSe()) {
        return;
    }

    mSeState[se] = 2;
}

void RPGolPlayer::RequestLowSe(int se) {
    if (mSeState[se] >= 1 || IsResultSe()) {
        return;
    }

    mSeState[se] = 1;
}

void RPGolPlayer::PlaySe(int se) {
    if (se != 4 && se != 5) {
        if (IsResultSe()) {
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
 * @brief Gets the direction from the ball to the player
 */
inline RPGolVec2 RPGolPlayer::GetStanceDir() const {
    return unk80 ? mSideDir : Negate(mSideDir);
}

/**
 * @brief Finds the point where the player stands
 *
 * @return Whether the point touches the ground
 */
inline BOOL RPGolPlayer::FindFoot(const RPGolVec3& rBallPos, RPGolVec3* pFoot,
                                  RPGolVec3* pNormal, f32* pAngle) const {
    f32 length = RPGolClubManager::GetInstance()->GetClub()->VF_0x30();
    RPGolVec2 dir = GetStanceDir();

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

void RPGolPlayer::FindStance(RPGolVec3* pBallPos) const {
    RPGolKColManager* pCol = RPGolKColManager::GetInstance();
    BOOL valid = TRUE;
    RPGolVec2 dir = GetStanceDir();
    u32 mask = RPGolKColManager::MASK_GROUND;

    RPGolVec3 pos;
    RPGolVec3 near;
    RPGolVec3 far;

    pCol->FindSlope(mBallPos, dir, mask, &pos, NULL, NULL, NULL, 0.0f,
                    DegToRad(85.0f), DegToRad(-85.0f),
                    RPGolBall::fn_8029792C());
    if (!FindFoot(pos, &near, NULL, NULL)) {
        valid = FALSE;
    }

    pCol->FindSlope(mBallPos, dir, mask, &pos, NULL, NULL, NULL, 3.0f,
                    DegToRad(85.0f), DegToRad(-85.0f),
                    RPGolBall::fn_8029792C());
    if (!FindFoot(pos, &far, NULL, NULL)) {
        valid = FALSE;
    }

    f32 slope = 0.0f;
    if (valid) {
        slope = RPGolUtlInline::Clamp(
            -NW4R_MATH_RAD_TO_DEG(RPGolMath::GetSlope(Negate(dir), near - far)),
            -85.0f, 85.0f);
    }

    pCol->FindSlope(mBallPos, dir, mask, pBallPos, NULL, NULL, NULL,
                    3.0f + unk74 * -3.0f, DegToRad(85.0f), DegToRad(slope),
                    RPGolBall::fn_8029792C());
}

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
        f32 base = RPGolUtlVec::GetAngle(body.z, dir, body.x) - arm;

        f32 posture = RPGolUtlInline::Clamp(lean + (base - slope),
                                            -sMaxPosture, sMaxPosture);
        lean += base - posture;
        unkC0 = NW4R_MATH_RAD_TO_DEG(posture);

        RPGolVec2 levelX(body.z.z, -body.z.x);
        f32 roll = RPGolUtlVec::GetAngle(
            body.x, RPGolVec3(levelX.x, 0.0f, levelX.y), body.z);

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotXYZRad(&mtx, lean, 0.0f,
                                   roll + 0.5f * (0.0f - roll));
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

    if (force || IsUnk74()) {
        mAvatarPos = footPos;
    } else {
        mAvatarPos.x = footPos.x;
        mAvatarPos.y += 0.3f * (footPos.y - mAvatarPos.y);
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
        f32 speed = mTurnSpeed + 0.00035f;
        mTurnSpeed = speed > 0.02f ? 0.02f : speed;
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
        f32 speed = mTurnSpeed - 0.00035f;
        mTurnSpeed = speed < -0.02f ? -0.02f : speed;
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
        f32 rate = unk74 + 0.167f;
        unk74 = rate > 1.0f ? 1.0f : rate;
    } else {
        if (1.0f == unk74) {
            mpAvatar->StartUnreadySe();
        }
        f32 rate = unk74 - 0.167f;
        unk74 = rate < 0.0f ? 0.0f : rate;
    }
    return TRUE;
}

void RPGolPlayer::CalcSwingPose() {
    int frameNum = 120;
    if (IsPutter()) {
        frameNum = 60;
    }
    mpAvatar->SetSwingFrame(unk90 * frameNum);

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
