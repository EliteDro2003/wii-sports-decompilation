#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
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

//! Largest angle of the posture animations, up or down
static f32 sMaxPosture = DegToRad(30.0f);

//! Factor from radians to degrees
static const f32 RAD_TO_DEG = 57.29578f;

//! Height of a ball on a tee, above the position of the tee
static const f32 TEE_HEIGHT = 0.45f;
//! Distance from the ball at which a tree is near
static const f32 NEAR_TREE_DISTANCE = 200.0f;
//! Highest skill level of a player who gets help with the controls
static const f32 LOW_SKILL_LEVEL = 80.0f;

//! Distance that the player stands back before the address
static const f32 STEP_BACK_DISTANCE = 3.0f;
//! Radius of the sphere that finds the ground below the player
static const f32 FOOT_RADIUS = 1.0f;
//! Change of mAddressRate per frame: the step to the ball takes 6 frames
static const f32 ADDRESS_SPEED = 0.167f;

//! Change of the turning speed per frame, in radians
static const f32 TURN_ACCEL = 0.00035f;
//! Largest turning speed, in radians per frame
static const f32 TURN_SPEED_MAX = 0.02f;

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
        RPSndAudioMgr::GetInstance()->startSystemSe(
            static_cast<unsigned int>(SE_TR_OB_SoundEffect));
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

/**
 * @brief Creates the avatar and the face picture of a player
 *
 * @param player Player (0-3)
 */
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

    mHand = pPlayer->GetHandPrimary();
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
 *
 * The error is at most 0.2 degrees to each side, and is mostly close to that
 * value on the right side. A putt has no error.
 *
 * @param noError Whether to aim exactly at the pin
 */
inline void RPGolPlayer::AimAtPin(BOOL noError) {
    AimAt(RPGolFieldManager::GetInstance()->GetPinPos() - mBallPos);

    if (!noError && !IsPutt()) {
        f32 error =
            1.0f - 2.0f * RPGolMathTrig::Bias(0.95f, RandF(1.0f));
        // A positive angle is to the left
        mShotAngle += DegToRad(0.2f * error);
        RPGolMath::FromAngle(&mShotDir, mShotAngle);
    }

    UpdateSideDir();
}

/**
 * @brief Moves the player to the tee, and clears the score of the hole
 *
 * @param player Player (0-3)
 */
void RPGolPlayer::Reset(int player) {
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

    mScore = 0;
    mResult = EResult_None;
    mIsHoleOut = false;
    mpBall = RPGolBallManager::GetInstance()->GetBall(player);
    mpSwing->InitController();

    mBallPos = RPGolFieldManager::GetInstance()->GetTeePos();
    if (RPGolFieldManager::GetInstance()->IsCommonTee()) {
        mGroundAttr = RPGolKColManager::EAttribute_Tee;
        mBallPos.y += TEE_HEIGHT;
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
    mIsLowSkill = pPlayer->GetSkillLevel(0) <= LOW_SKILL_LEVEL;
    mpAvatar->SetReverseCulling(mHand);

    SetupStance(FALSE);

    mNextPos = mBallPos;
    mNextAttr = mGroundAttr;
    mNextScore = 1;
}

/**
 * @brief Moves the player and the ball to the current tee of a training event
 *
 * @param keepPos Whether to keep the position and the direction of the last
 * shot
 * @param noError Whether to aim exactly at the pin
 */
void RPGolPlayer::SetupTee(BOOL keepPos, BOOL noError) {
    if (!keepPos) {
        mBallPos = RPGolFieldManager::GetInstance()->GetTeePos();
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

/**
 * @brief Moves the player and the ball to the start of the next shot
 *
 * The player aims along the tee, or at the pin. For the first shot after Reset
 * and for a repeated shot, the direction stays.
 *
 * @param retry Whether the last shot does not count. No caller sets it.
 */
void RPGolPlayer::SetupShot(BOOL retry) {
    if (retry) {
        SetResult(FALSE, retry);
        mBallPos = mNextPos;
        mGroundAttr = mNextAttr;
        SetBallAttr(mpBall, mGroundAttr);
    } else {
        mScore = mNextScore;
        mBallPos = mNextPos;
        mGroundAttr = mNextAttr;
        mpBall->GetPos() = mBallPos;
        SetBallAttr(mpBall, mGroundAttr);

        switch (mResult) {
        case EResult_None:
        case EResult_Again:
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

        mIsWaitPose = true;
        mIsQuickEnd = false;
    }

    SetupStance(retry);
}

//! The ball is hit: until the next shot, swings are only for practice
void RPGolPlayer::ResetSwing() {
    mpSwing->StartPractice();
}

/**
 * @brief Puts the player next to the ball and gets the swing ready
 *
 * @param retry Whether the last shot does not count. This keeps the swing, and
 * the player moves smoothly.
 */
void RPGolPlayer::SetupStance(BOOL retry) {
    if (!retry) {
        RPGolFieldManager::GetInstance()->CalcGrid();
    }

    if (!retry) {
        mAddressRate = 0.0f;
        mSwingRate = 0.0f;
        mpSwing->Reset(mHand);
        mpAvatar->ResetBlend();
    }

    RPGolVec3 pos;
    FindStance(&pos);
    SetStance(pos, !retry);

    mNearTreeNum = RPGolFieldManager::GetInstance()->CountNearTrees(
        mBallPos, NEAR_TREE_DISTANCE);

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    pArg->mSide = mHand == RPSportsPlayerData::EHand_Right;
    pArg->mIsWindVisible = !IsOnGreen();

    for (int i = 0; i < ESe_Max; i++) {
        mSeState[i] = ESeState_None;
    }
}

/**
 * @brief Starts a sound about the shot, at most once per shot
 *
 * It does nothing once the pity or the disappointment has a state.
 *
 * @param se Sound (ESe)
 */
void RPGolPlayer::StartSe(int se) {
    if (mSeState[se] >= ESeState_Started ||
        mSeState[ESe_Pity] != ESeState_None ||
        mSeState[ESe_Disappoint] != ESeState_None) {
        return;
    }

    PlaySe(se);
    mSeState[se] = ESeState_Started;
}

/**
 * @brief Requests a sound about the shot, for StartRequestedSe
 *
 * It does nothing once the pity or the disappointment has a state.
 *
 * @param se Sound (ESe)
 */
void RPGolPlayer::RequestSe(int se) {
    if (mSeState[se] >= ESeState_Requested ||
        mSeState[ESe_Pity] != ESeState_None ||
        mSeState[ESe_Disappoint] != ESeState_None) {
        return;
    }

    mSeState[se] = ESeState_Requested;
}

/**
 * @brief Requests a sound about the shot, for StartLowSe
 *
 * It does nothing once the pity or the disappointment has a state.
 *
 * @param se Sound (ESe)
 */
void RPGolPlayer::RequestLowSe(int se) {
    if (mSeState[se] >= ESeState_LowRequested ||
        mSeState[ESe_Pity] != ESeState_None ||
        mSeState[ESe_Disappoint] != ESeState_None) {
        return;
    }

    mSeState[se] = ESeState_LowRequested;
}

/**
 * @brief Plays a sound about the shot, unless another one keeps it silent
 *
 * The pity and the disappointment keep the other sounds silent. After the
 * expectation, only the applause, the big cheer and the disappointment play.
 *
 * @param se Sound (ESe)
 */
void RPGolPlayer::PlaySe(int se) {
    if (se != ESe_Pity && se != ESe_Disappoint) {
        if (mSeState[ESe_Pity] != ESeState_None ||
            mSeState[ESe_Disappoint] != ESeState_None) {
            return;
        }
    } else if (se != ESe_Pity && mSeState[ESe_Disappoint] != ESeState_None) {
        return;
    }

    if (mSeState[ESe_Expect] != ESeState_None && se != ESe_BigCheer &&
        se != ESe_Applause && se != ESe_Disappoint) {
        return;
    }

    switch (se) {
    case ESe_Applause:
        mpSound->Start(SE_TR_Kansei_Hakushu);
        break;
    case ESe_Admire:
        mpSound->Start(SE_TR_Kansei_Kanshin);
        break;
    case ESe_Cheer:
        mpSound->Start(SE_TR_Kansei_Shukufuku);
        break;
    case ESe_BigCheer:
        mpSound->Start(SE_TR_Kansei_ShukufukuBig);
        break;
    case ESe_Pity:
        mpSound->Start(SE_TR_Kansei_Zannen);
        break;
    case ESe_Disappoint:
        mpSound->Start(SE_TR_Kansei_Rakutan);
        break;
    case ESe_Expect:
        mpSound->Start(SE_TR_Kansei_Kitai);
        break;
    case ESe_HoleInOne:
        mpSound->Start(SE_TR_Kansei_HoleInOne);
        break;
    }
}

/**
 * @brief Starts the sounds of RequestSe, at the end of the shot
 */
void RPGolPlayer::StartRequestedSe() {
    for (int i = 0; i < ESe_Max; i++) {
        if (mSeState[i] == ESeState_Requested) {
            PlaySe(i);
        }
    }
}

/**
 * @brief Starts the sounds of RequestLowSe, when the result is shown
 */
void RPGolPlayer::StartLowSe() {
    for (int i = 0; i < ESe_Max; i++) {
        if (mSeState[i] == ESeState_LowRequested) {
            PlaySe(i);
        }
    }
}

/**
 * @brief Finds the point where the player stands
 *
 * @param rAimPos Point that the player addresses
 * @param[out] pFoot Point FOOT_RADIUS above the ground. Without ground, it has
 * the height of rAimPos.
 * @param[out] pNormal Normal of the ground, or NULL. Unset without ground.
 * @param[out] pAngle Angle from rAimPos to the point, in radians, or NULL.
 * Unset without ground.
 * @return Whether there is ground
 */
inline BOOL RPGolPlayer::FindFoot(const RPGolVec3& rAimPos, RPGolVec3* pFoot,
                                  RPGolVec3* pNormal, f32* pAngle) const {
    f32 length =
        RPGolClubManager::GetInstance()->GetClub()->GetStanceDistance();
    // Direction from the ball to the player
    RPGolVec2 dir = mHand ? mSideDir : -mSideDir;

    if (RPGolKColManager::GetInstance()->FindSlope(
            rAimPos, dir, length, DegToRad(85.0f), DegToRad(-85.0f),
            FOOT_RADIUS, RPGolKColManager::MASK_GROUND, pFoot, pNormal, NULL,
            pAngle)) {
        return TRUE;
    }

    *pFoot = rAimPos;
    pFoot->x += dir.x * length;
    pFoot->z += dir.y * length;
    return FALSE;
}

/**
 * @brief Finds the point that the player addresses
 *
 * This is the ball during the address. Before it, the point is a step closer
 * to the player, so that the player stands back. The search for the point does
 * not go below the slope of the ground between the two places for the feet.
 *
 * @param[out] pAimPos Center of a ball at that point
 */
void RPGolPlayer::FindStance(RPGolVec3* pAimPos) const {
    RPGolKColManager* pCol = RPGolKColManager::GetInstance();
    BOOL valid = TRUE;
    RPGolVec2 dir = mHand ? mSideDir : -mSideDir;

    RPGolVec3 pos;
    RPGolVec3 near;
    RPGolVec3 far;

    pCol->FindSlope(mBallPos, dir, 0.0f, DegToRad(85.0f), DegToRad(-85.0f),
                    RPGolBall::GetRadius(), RPGolKColManager::MASK_GROUND,
                    &pos, NULL, NULL, NULL);
    if (!FindFoot(pos, &near, NULL, NULL)) {
        valid = FALSE;
    }

    pCol->FindSlope(mBallPos, dir, STEP_BACK_DISTANCE, DegToRad(85.0f),
                    DegToRad(-85.0f), RPGolBall::GetRadius(),
                    RPGolKColManager::MASK_GROUND, &pos, NULL, NULL, NULL);
    if (!FindFoot(pos, &far, NULL, NULL)) {
        valid = FALSE;
    }

    f32 slope = 0.0f;
    if (valid) {
        slope = RPGolUtlInline::Clamp(
            -(RAD_TO_DEG * RPGolMath::GetSlope(-dir, near - far)),
            -85.0f, 85.0f);
    }

    pCol->FindSlope(mBallPos, dir,
                    Approach(STEP_BACK_DISTANCE, 0.0f, mAddressRate),
                    DegToRad(85.0f), DegToRad(slope), RPGolBall::GetRadius(),
                    RPGolKColManager::MASK_GROUND, pAimPos, NULL, NULL, NULL);
}

/**
 * @brief Computes the position, the orientation and the posture of the body
 *
 * The posture animations make up for ground that is higher or lower than the
 * ball. The body takes over what they cannot reach. Without ground the player
 * stands upright, along mSideDir. This is the direction to the ball for a
 * right-handed player. A left-handed one turns away from the ball, but the
 * holes of the game have ground around the places where a ball is played.
 *
 * @param rAimPos Point that the player addresses
 * @param force Whether to jump there. If not, the body moves smoothly.
 */
void RPGolPlayer::SetStance(const RPGolVec3& rAimPos, BOOL force) {
    RPGolClub* pClub = RPGolClubManager::GetInstance()->GetClub();
    f32 length = pClub->GetStanceDistance();
    f32 lean = DegToRad(pClub->GetPostureAngle());

    RPGolDir body;
    RPGolDir foot;
    RPGolVec3 footPos;
    RPGolVec3 normal;
    f32 angle;

    if (FindFoot(rAimPos, &footPos, &normal, &angle)) {
        // Stand on the ground and look along the line to the ball
        RPGolVec3 dir = rAimPos - footPos;
        RPGolUtlVec::Normalize(dir, &dir);
        RPGolUtlMtx::FromDirUp(&body, dir, normal);

        // Angle of that line on level ground
        f32 arm =
            NW4R_MATH_PI / 2.0f -
            RPGolMathTrig::Acos((FOOT_RADIUS - RPGolBall::GetRadius()) /
                                length);

        // Slope of the line on this ground
        RPGolVec2 levelZ(-body.x.z, body.x.x);
        f32 slope = RPGolUtlVec::GetAngle(
            body.z, RPGolVec3(levelZ.x, 0.0f, levelZ.y), body.x);

        // The posture takes the angle of the club and the difference of the
        // two slopes. The rest goes into the lean of the body.
        f32 posture;
        f32 diff;
        f32 base;
        base = RPGolUtlVec::GetAngle(body.z, dir, body.x) - arm;
        diff = base - slope;
        posture =
            RPGolUtlInline::Clamp(lean + diff, -sMaxPosture, sMaxPosture);
        lean += base - posture;
        mPosture = RAD_TO_DEG * posture;

        // Go half of the way back to upright on ground that slopes along the
        // shot
        RPGolVec2 levelX(body.z.z, -body.z.x);
        f32 roll = RPGolUtlVec::GetAngle(
            body.x, RPGolVec3(levelX.x, 0.0f, levelX.y), body.z);

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotXYZRad(&mtx, lean, 0.0f,
                                   Approach(roll, 0.0f, 0.5f));
        RPGolUtlMtx::Rotate(&body, mtx);

        // The feet stay flat on the ground
        RPGolDir ground;
        RPGolUtlMtx::FromUpDir(&ground, normal, body.z);
        RPGolUtlMtx::MultTranspose(&foot, ground, body);

        footPos.AddScaled(body.y, -FOOT_RADIUS);
    } else {
        footPos.y -= FOOT_RADIUS - RPGolBall::GetRadius();
        RPGolUtlMtx::FromDirXZ(&body, mSideDir);
        foot.SetIdentity();
    }

    // Without force, the rotations move by 30% of the way per frame. So does
    // the height while the player stands back from the ball.
    if (force || 0.0f != mAddressRate) {
        mAvatarPos = footPos;
    } else {
        mAvatarPos.x = footPos.x;
        mAvatarPos.y = Approach(mAvatarPos.y, footPos.y, 0.3f);
        mAvatarPos.z = footPos.z;
    }

    if (force) {
        RPGolUtlMtx::ToQuat(body, &mBodyQuat);
    } else {
        nw4r::math::QUAT quat;
        RPGolUtlMtx::ToQuat(body, &quat);
        nw4r::math::C_QUATSlerp(&mBodyQuat, &mBodyQuat, &quat, 0.3f);
        PSQUATNormalize(mBodyQuat, mBodyQuat);
    }

    if (force) {
        RPGolUtlMtx::ToQuat(foot, &mFootQuat);
    } else {
        nw4r::math::QUAT quat;
        RPGolUtlMtx::ToQuat(foot, &quat);
        nw4r::math::C_QUATSlerp(&mFootQuat, &mFootQuat, &quat, 0.3f);
        PSQUATNormalize(mFootQuat, mFootQuat);
    }
}

/**
 * @brief Puts the player at the right place for the direction and the address
 *
 * @param force Whether to jump there. If not, the body moves smoothly.
 */
void RPGolPlayer::CalcStance(BOOL force) {
    RPGolVec3 pos;
    FindStance(&pos);
    SetStance(pos, force);
}

/**
 * @brief Updates the pose of the avatar and holds the ambient sounds
 *
 * The avatar blends between its wait and swing animations. For a putt, the
 * share of the wait animations is smaller close to the pin. In the practice
 * after the shot it grows with the distance that the ball has gone.
 */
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

    if (mIsWaitPose) {
        mStanceRate += 0.03f * (rate - mStanceRate);
    } else if (mIsQuickEnd) {
        // The club hit the ball, or its place in a practice swing
        mStanceRate *= IsPutter() ? 0.9f : 0.64f;
    } else {
        mStanceRate *= 0.9f;
    }
    mpAvatar->SetStanceRate(mStanceRate);

    CalcStance(FALSE);

    RPGolPose pose;
    RPGolUtlMtx::FromQuat(&pose.dir, mFootQuat);
    mpAvatar->SetFootMtx(pose.ToMtx());

    pose.pos = mAvatarPos;
    RPGolUtlMtx::FromQuat(&pose.dir, mBodyQuat);
    mpAvatar->Calc(pose, IsOnGreen());

    HoldAmbientSe();
}

/**
 * @brief Updates the models (also while the game is stopped)
 */
void RPGolPlayer::CalcModel() {
    mpAvatar->CalcModel(RPGolClubManager::GetModel(FALSE), mHand);

    if (!RPGolPlayerManager::IsGaugeHidden()) {
        mpSwing->StartEffect();
        mpSwing->CalcModel();
    } else {
        mpSwing->KillEffect();
    }
}

/**
 * @brief Sets the result of the shot, and the start and the score of the next
 * one
 *
 * @param again Whether to play the same shot again. The start of the next shot
 * and the score then stay.
 * @param retry Whether the shot does not count. The result is then always
 * EResult_Normal.
 */
void RPGolPlayer::SetResult(BOOL again, BOOL retry) {
    if (again) {
        mResult = EResult_Again;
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
            mpBall->mState == RPGolBall::EState_Valley || mpBall->IsTimeUp()) {
            mResult = EResult_OB;
            StartLostSe();
        }

        if (mpBall->mState == RPGolBall::EState_Water) {
            mResult = EResult_Water;
            StartLostSe();
        }
    }

    // Find the start of the next shot. It stays the same after a ball out of
    // bounds, or in the water without a place to drop it.
    BOOL findGround = TRUE;
    if (RPGolConfig::IsTraining()) {
        mNextPos = RPGolFieldManager::GetInstance()->GetTeePos();
        if (RPGolConfig::GetInstance()->IsTarget()) {
            mNextAttr = RPGolKColManager::EAttribute_Tee;
            mNextPos.y += TEE_HEIGHT;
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
            if (!mpBall->FindDropPos(&mNextPos, &mNextAttr)) {
                findGround = FALSE;
            }
            break;

        default:
            mNextPos = mpBall->GetPos();
            mNextAttr = mpBall->mAttr;
            break;
        }
    }

    // Count the stroke, and one more as a penalty
    if (IsStrokeMode() && !retry) {
        switch (mResult) {
        case EResult_OB:
        case EResult_Water:
            mNextScore = mScore + 2;
            break;

        default:
            mNextScore = mScore + 1;
            break;
        }
    }

    // Put the ball on the ground
    if (findGround && !RPGolConfig::GetInstance()->IsTarget()) {
        RPGolKColManager* pCol = RPGolKColManager::GetInstance();
        RPGolVec2 xz;
        RPGolMath::GetXZ(&xz, mNextPos);
        if (pCol->FindGround(xz, &mNextPos, NULL, &mNextAttr, NULL)) {
            mNextPos.y += RPGolBall::GetRadius();
            mNextAttr = pCol->CheckBunker(mNextPos, mNextAttr);
        }
    }
}

/**
 * @brief Turns the player around the ball while a button is held
 *
 * The turn gets faster, up to TURN_SPEED_MAX.
 *
 * @param left Whether the button to the left is held
 * @param right Whether the button to the right is held
 */
void RPGolPlayer::Turn(BOOL left, BOOL right) {
    if (left) {
        if (mTurnSpeed < 0.0f) {
            mTurnSpeed = 0.0f;
        }
        mTurnSpeed = StepUp(mTurnSpeed, TURN_ACCEL, TURN_SPEED_MAX);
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
        mTurnSpeed = StepDown(mTurnSpeed, TURN_ACCEL, -TURN_SPEED_MAX);
        mShotAngle += mTurnSpeed;
        RPGolMath::FromAngle(&mShotDir, mShotAngle);
        UpdateSideDir();
    } else if (mTurnSpeed < 0.0f) {
        mTurnSpeed = 0.0f;
    }

    if (left || right) {
        mpSound->holdSound(
            static_cast<u32>(SE_LV_Common_click_CTSP),
            1 << RPGolPlayerManager::GetInstance()
                     ->GetCurrentPlayer()
                     ->mChannel);
        mpSound->holdSound(
            static_cast<u32>(SE_LV_Common_click_TVSP),
            1 << RPGolPlayerManager::GetInstance()
                     ->GetCurrentPlayer()
                     ->mChannel);
    }
}

/**
 * @brief Updates the swing from the controller
 *
 * After the shot, the avatar goes back to its wait animations. This starts
 * after the follow-through of a putt, or when any other shot has passed its
 * highest point.
 *
 * @return Whether the club hits the ball, or its place in a practice swing
 */
BOOL RPGolPlayer::CalcSwing() {
    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    if (mpSwing->mIsPractice) {
        if (IsPutter()) {
            if (mpSwing->IsFinish()) {
                mIsWaitPose = true;
                mIsQuickEnd = false;
            }
        } else if (pBall->IsPredicted() &&
                   pBall->mFrame > pBall->mHighestFrame) {
            mIsWaitPose = true;
            mIsQuickEnd = false;
        }
    }

    if (mpSwing->Calc(static_cast<RPSysCoreController*>(GetController()),
                      &mSwingRate)) {
        mIsWaitPose = false;
        mIsQuickEnd = true;
        return TRUE;
    }
    return FALSE;
}

/**
 * @brief Moves the player to the ball or a step back
 *
 * @param address Whether to go to the ball
 * @return Always true
 */
BOOL RPGolPlayer::CalcAddress(BOOL address) {
    if (address) {
        if (0.0f == mAddressRate) {
            mpAvatar->StartReadySe();
        }
        mAddressRate = StepUp(mAddressRate, ADDRESS_SPEED, 1.0f);
    } else {
        if (1.0f == mAddressRate) {
            mpAvatar->StartUnreadySe();
        }
        mAddressRate = StepDown(mAddressRate, ADDRESS_SPEED, 0.0f);
    }
    return TRUE;
}

/**
 * @brief Gives the place in the swing and the posture to the avatar
 */
void RPGolPlayer::CalcSwingPose() {
    mpAvatar->SetSwingFrame(mSwingRate * GetSwingFrameNum());

    f32 rate = 1.0f - mPosture / 30.0f;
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
 * @brief Holds the ambient sounds for the start of the shot and the course
 */
void RPGolPlayer::HoldAmbientSe() {
    switch (mGroundAttr) {
    case RPGolKColManager::EAttribute_Tee:
        mpSound->holdSound(static_cast<u32>(SE_LV_Env_TeeShot));
        break;

    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
        mpSound->holdSound(static_cast<u32>(SE_LV_Env_Green));
        break;

    case RPGolKColManager::EAttribute_Rough:
        if (mNearTreeNum >= 3) {
            mpSound->holdSound(static_cast<u32>(SE_LV_Env_ForestShot));
            break;
        }
        // Fall through

    default:
        mpSound->holdSound(static_cast<u32>(SE_LV_Env_Other));
        break;
    }

    if (RPGolConfig::IsRiverField()) {
        mpSound->holdSound(static_cast<u32>(SE_LV_Env2_River));
    }
    if (RPGolConfig::IsSeaField()) {
        mpSound->holdSound(static_cast<u32>(SE_LV_Env2_Sea));
    }
}

/**
 * @brief Gets the share of the wait animations for a putt
 *
 * @param dist Distance on the ground. The share is 1 from 25 units on.
 */
f32 RPGolPlayer::CalcStanceRate(f32 dist) const {
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(0.0f, 1.0f, 0.0f, 25.0f, dist), 0.0f, 1.0f);
}

//! Gets the distance from the start of the shot to the pin
f32 RPGolPlayer::GetPinDistance() const {
    const RPGolVec3& rPin = RPGolFieldManager::GetInstance()->GetPinPos();
    return nw4r::math::FSqrt(nw4r::math::VEC3DistSq(&mBallPos, &rPin));
}

//! Gets the distance from the start of the shot to the pin, seen from above
f32 RPGolPlayer::GetPinDistanceXZ() const {
    return DistXZ(mBallPos, RPGolFieldManager::GetInstance()->GetPinPos());
}

/**
 * @brief Tests whether the next stroke is at least three times the par
 */
BOOL RPGolPlayer::IsMaxScore() const {
    return mNextScore >= RPGolConfig::GetCurrentPar() * 3;
}

void RPGolPlayer::SetHoleOut() {
    mIsHoleOut = true;
}

/**
 * @brief Ends the hole with a score of three times the par
 */
void RPGolPlayer::SetMaxScore() {
    mIsHoleOut = true;
    mScore = RPGolConfig::GetCurrentPar() * 3;
}

void RPGolPlayer::FinishSwing() {
    mpSwing->Finish();
}

/**
 * @brief Starts the change from the wait to the swing animations
 *
 * @param quick Whether to change as fast as after a shot. No caller sets it.
 */
void RPGolPlayer::EndStance(bool quick) {
    mIsQuickEnd = quick;
    mIsWaitPose = false;
}
