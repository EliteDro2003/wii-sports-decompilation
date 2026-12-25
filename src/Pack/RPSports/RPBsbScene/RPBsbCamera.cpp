#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <egg/gfxe.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official. The rest are guesses.
//
// "Base view" is the view of the last SetBase.

RPUtlVec3 RPBsbLerp(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 t);

//! Whether to apply the view. Always on.
static bool sIsApplied = true;

// Hit state
//! Frames until the camera goes to the side view
static f32 HIT_WATCH_FRAMES = 20.0f;

// Fly state (not used)
//! Age of the ball at which the camera starts to rise and zoom (frames)
static f32 FLY_WAIT_TIME = 30.0f;
//! Part of the way to the ball that the target moves per frame
static f32 FLY_TARGET_RATE = 0.05f;
//! Part of the way to the new field of view per frame
static f32 FLY_FOVY_RATE = 0.015f;
//! Limits of the field of view, as a scale of the base view
static f32 FLY_FOVY_MIN = 0.05f;
static f32 FLY_FOVY_MAX = 2.0f;
//! Whether the height of the ball changes the zoom. Always on.
static bool sIsHeightZoom = true;
//! Heights of the ball between which the zoom changes
static f32 FLY_HEIGHT_0 = 100.0f;
static f32 FLY_HEIGHT_1 = 400.0f;
static f32 FLY_HEIGHT_2 = 600.0f;
static f32 FLY_HEIGHT_3 = 800.0f;
//! Whether the distance of the ball changes the zoom. Always on.
static bool sIsDistZoom = true;
//! Distances of the ball between which the camera zooms in
static f32 FLY_ZOOM_DIST_0 = 50.0f;
static f32 FLY_ZOOM_DIST_1 = 250.0f;
//! Height of the camera for a far ball
static f32 FLY_RISE_HEIGHT = 350.0f;
//! Distances of the ball between which the camera goes up
static f32 FLY_RISE_DIST_0 = 140.0f;
static f32 FLY_RISE_DIST_1 = 400.0f;
//! Change of mRiseRate per frame
static f32 FLY_RISE_ACCEL = 0.001f;
//! Limit of mRiseRate, also in the Behind state
static f32 RISE_RATE_MAX = 0.01f;
//! Whether step 2 of the Behind state can end. Always on.
static bool sIsBehindEnd = true;

// Hit state again
//! A ball that goes up more steeply and flies faster than this is a high hit
static f32 HIT_HIGH_DIR_Y = 0.2f;
static f32 HIT_HIGH_SPEED = 6.0f;

// Behind state
//! Height below which a falling ball ends step 2 (very high)
static f32 BEHIND_FALL_HEIGHT = 10000.0f;
//! Frames until the side view in a match
static f32 BEHIND_FRAMES = 60.0f;
//! Frames before the camera moves
static f32 BEHIND_WAIT_FRAMES = 20.0f;
//! Distance from the home plate
static f32 BEHIND_DIST = 12.0f;
//! How far the camera looks up, for a horizontal part of 1
static f32 BEHIND_DIR_Y = 0.3f;
//! Height of the camera
static f32 BEHIND_POS_Y = 1.5f;
//! Part of the way to the new view per frame
static f32 BEHIND_RATE = 0.1f;
//! Field of view (degrees)
static f32 BEHIND_FOVY = 60.0f;
//! Length of a move that has no effect (frames)
static f32 BEHIND_MOVE_FRAMES = 30.0f;
//! Scale for the distance of the target
static f32 BEHIND_TARGET_DIST = 200.0f;
//! Part of the way back to the base field of view per frame, in step 3
static f32 BEHIND_FOVY_RATE = 0.001f;
//! Scale of the base field of view in step 3
static f32 BEHIND_FOVY_SCALE = 1.0f;
//! Height to which the camera goes in step 3
static f32 BEHIND_RISE_HEIGHT = 14.0f;
//! Change of mRiseRate per frame
static f32 BEHIND_RISE_ACCEL = 0.0001f;

// Return state (not used)
//! Change of mReturnRatio per frame at the start, its limit and its decrease
static f32 RETURN_STEP = 0.01f;
static f32 RETURN_STEP_MIN = 0.01f;
static f32 RETURN_STEP_DECEL = 0.0005f;
//! Change of mFallSpeed per frame
static f32 RETURN_FALL_ACCEL = 0.1f;
//! Part of the way to RETURN_FOVY per frame
static f32 RETURN_FOVY_RATE = 0.01f;
//! Degrees of zoom for each unit of mFallSpeed
static f32 RETURN_FOVY_SPEED = 0.02f;
//! Field of view while the camera moves back (degrees)
static f32 RETURN_FOVY = 60.0f;
//! Frames before the camera moves
static f32 RETURN_WAIT_FRAMES = 40.0f;
//! Length of the way down (frames)
static f32 RETURN_FRAMES = 140.0f;

// Area state
//! Part of the way to the new view per frame
static f32 AREA_RATE = 0.05f;

// Face state (not used). The timer counts 2 per frame, because each step also
// advances it.
//! Field of view at the end (degrees)
static f32 FACE_FOVY = 26.5f;
//! Height of the face above the feet
static f32 FACE_OFFSET_Y = 11.0f;
//! Offset of the face in X and Z
static f32 FACE_OFFSET_SCALE = 1.0f;
//! Distance from the camera to the target
static f32 FACE_TARGET_DIST = 40.0f;
//! Times on the timer: end of the move, turn of the head, start and length of
//! the zoom, end of the state
static f32 FACE_FRAMES = 60.0f;
static f32 FACE_LOOK_FRAME = 40.0f;
static f32 FACE_ZOOM_START = 30.0f;
static f32 FACE_ZOOM_FRAMES = 40.0f;
static f32 FACE_WAIT_FRAMES = 160.0f;

// Side state
//! Part of the way to the ball that the target moves per frame
static f32 SIDE_RATE = 0.05f;
//! Change of mLookRatio per frame, once the ball falls
static f32 SIDE_LOOK_STEP = 0.0075f;
//! Height of the point on the ground under the ball
static f32 SIDE_LOOK_HEIGHT = 10.0f;
//! Field of view for a near and for a far ball (degrees)
static f32 SIDE_FOVY_NEAR = 40.0f;
static f32 SIDE_FOVY_FAR = 10.0f;
//! Zoom out per frame and its limit when the ball leaves the field (degrees)
static f32 SIDE_FOVY_STEP = 0.07f;
static f32 SIDE_FOVY_MAX = 60.0f;
//! Distances from the home plate for SIDE_FOVY_NEAR and SIDE_FOVY_FAR
static f32 SIDE_DIST_NEAR = 200.0f;
static f32 SIDE_DIST_FAR = 800.0f;
//! Scale of the field of view after a catch
static f32 SIDE_CATCH_FOVY = 0.12f;
//! Scale of the field of view for an out at first base
static f32 SIDE_FIELDER_FOVY = 0.1f;
//! Part of the way to the scaled field of view per frame
static f32 SIDE_CATCH_FOVY_RATE = 0.1f;
//! Height of the target above the feet of the fielder
static f32 SIDE_FIELDER_HEIGHT = 10.0f;

// Turn state
//! Field of view (degrees)
static f32 TURN_FOVY = 23.5f;
//! Part of the speed that is left after each frame
static f32 TURN_SPEED_RATE = 0.999f;
//! Speed at the start (radians per frame)
static f32 TURN_SPEED = -0.0015f;
//! Frames until IsTurnEnd
static f32 TURN_FRAMES = 200.0f;

// Zoom state
//! Scale of the field of view at the start
static f32 ZOOM_FOVY_SCALE = 1.2f;
//! Speed of the zoom at the start (degrees per frame)
static f32 ZOOM_SPEED = 0.048f;
//! Change of the zoom speed per frame. It stops after 480 frames.
static f32 ZOOM_ACCEL = -0.0001f;

// Move state
//! Progress per frame for EMode_PlayBall (200 frames) and EMode_LineUp (400)
static f32 MOVE_STEP_0 = 0.005f;
static f32 MOVE_STEP_1 = 0.0025f;
//! Frames of the move that EMode_LineUp skips
static int MOVE_SKIP_FRAMES = 60;

// Result state
//! Speed of the turn (radians per frame)
static f32 RESULT_TURN_SPEED = 0.0007f;

// Depth of field. The values are for EGG::DrawPathDOF.
static f32 FOCUS_RANGE = 21.0f;
static f32 BLUR_RADIUS = 1.8f;
static f32 FOCUS_DIST = 16.0f;

//! Values of unk3AC for the two pitch views. Nothing reads them.
static f32 BATTER_VIEW_UNK = 200.0f;
static f32 PITCHER_VIEW_UNK = 200.0f;
//! Change of mTimer per update (frames)
static f32 FRAME_STEP = 1.0f;
//! Pause between the two moves of the Return state (frames)
static f32 RETURN_END_FRAMES = 0.0f;

/**
 * @brief Numbers of the fixed views that the camera uses
 * @details "Right" and "Left" are the hand of the player. A view without them
 * is for a right-handed player, or for both.
 */
enum EView {
    EView_Pitch = 0,          //!< Behind the home plate
    EView_PitcherVs = 8,      //!< Far behind the pitcher, for two players
    EView_PitcherCpu = 10,    //!< Behind the pitcher, while the CPU bats
    EView_RunWide = 12,       //!< All bases, on a 16:9 screen
    EView_RunStd = 14,        //!< All bases, on a 4:3 screen
    EView_VsPitcherRight = 15,
    EView_VsPitcherLeft = 16,
    EView_VsBatterRight = 17,
    EView_VsBatterLeft = 18,
    EView_Face = 19,          //!< In front of the batter
    EView_Area = 20,          //!< Field from high behind the home plate
    EView_SideFirst = 21,     //!< Beside the line to first base
    EView_SideThird = 22,     //!< Beside the line to third base
    EView_BatterIntro = 24,   //!< In front of the batter
    EView_PlayBallStart = 25,
    EView_PlayBallEnd = 26,
    EView_PitcherWin = 27,    //!< Looks up at the pitcher
    EView_PitcherHigh = 28,   //!< Looks down at the pitcher
    EView_BatterWin = 29,     //!< Looks up at the batter
    EView_BatterHigh = 30,    //!< Looks down at the batter
    EView_Stadium = 31,       //!< Far behind the home plate
    EView_Result = 32,        //!< High behind second base
    EView_LineUpStart = 33,
    EView_LineUpEnd = 34,
};

/**
 * @brief Fixed views: number, position, target and field of view
 * @details The code never asks for the ones without a name.
 */
static RPBsbCameraData sCameraData[] = {
    RPBsbCameraData(EView_Pitch, RPUtlVec3(-19.7f, 11.0f, -22.5f),
                    RPUtlVec3(483.9f, -57.7f, 483.5f), 39.0f),
    RPBsbCameraData(1, RPUtlVec3(-20.2f, 18.6f, -22.0f),
                    RPUtlVec3(461.1f, -201.8f, 462.0f), 39.5f),
    RPBsbCameraData(2, RPUtlVec3(-24.2f, 14.9f, -21.6f),
                    RPUtlVec3(509.2f, -111.3f, 440.8f), 32.5f),
    RPBsbCameraData(3, RPUtlVec3(-20.5f, 9.5f, -24.0f),
                    RPUtlVec3(492.0f, -15.3f, 477.0f), 36.5f),
    RPBsbCameraData(4, RPUtlVec3(-20.5f, 18.2f, -20.5f),
                    RPUtlVec3(469.7f, -165.8f, 469.7f), 39.0f),
    RPBsbCameraData(5, RPUtlVec3(-19.7f, 11.0f, -22.5f),
                    RPUtlVec3(483.9f, -57.7f, 483.5f), 62.4f),
    RPBsbCameraData(6, RPUtlVec3(300.1f, 14.9f, 248.7f),
                    RPUtlVec3(-261.2f, -1.8f, -197.4f), 4.5f),
    RPBsbCameraData(7, RPUtlVec3(159.1f, 14.6f, 144.3f),
                    RPUtlVec3(-385.3f, -18.1f, -321.5f), 22.0f),
    RPBsbCameraData(EView_PitcherVs, RPUtlVec3(321.2f, 19.6f, 280.9f),
                    RPUtlVec3(-223.7f, -3.4f, -184.9f), 3.5f),
    RPBsbCameraData(9, RPUtlVec3(188.8f, 14.6f, 166.0f),
                    RPUtlVec3(-364.9f, -5.6f, -289.4f), 12.5f),
    RPBsbCameraData(EView_PitcherCpu, RPUtlVec3(154.0f, 8.6f, 137.6f),
                    RPUtlVec3(-424.2f, 42.4f, -285.6f), 19.8f),
    RPBsbCameraData(11, RPUtlVec3(140.4f, 16.0f, 127.7f),
                    RPUtlVec3(-408.0f, -84.8f, -323.4f), 35.5f),
    RPBsbCameraData(EView_RunWide, RPUtlVec3(-59.8f, 73.0f, -59.8f),
                    RPUtlVec3(400.0f, -223.3f, 400.0f), 39.0f),
    RPBsbCameraData(EView_RunStd, RPUtlVec3(-46.3f, 112.4f, -46.3f),
                    RPUtlVec3(362.1f, -308.3f, 362.1f), 54.0f),
    RPBsbCameraData(13, RPUtlVec3(-92.0f, 83.4f, -92.0f),
                    RPUtlVec3(375.2f, -188.9f, 375.2f), 44.0f),
    RPBsbCameraData(EView_Area, RPUtlVec3(-120.0f, 126.0f, -120.0f),
                    RPUtlVec3(345.5f, -153.5f, 345.5f), 39.0f),
    RPBsbCameraData(EView_Face, RPUtlVec3(-24.9f, 3.4f, 14.5f),
                    RPUtlVec3(8.6f, 8.5f, -6.8f), 29.0f),
    RPBsbCameraData(EView_VsPitcherRight, RPUtlVec3(89.1f, 9.4f, 100.7f),
                    RPUtlVec3(753.4f, 69.2f, 364.2f), 56.0f),
    RPBsbCameraData(EView_VsPitcherLeft, RPUtlVec3(88.7f, 9.2f, 102.6f),
                    RPUtlVec3(756.0f, 71.7f, 357.6f), 55.5f),
    RPBsbCameraData(EView_VsBatterRight, RPUtlVec3(11.7f, 4.6f, 11.7f),
                    RPUtlVec3(-227.6f, 114.3f, -655.4f), 66.0f),
    RPBsbCameraData(EView_VsBatterLeft, RPUtlVec3(3.8f, 5.0f, 21.9f),
                    RPUtlVec3(-397.1f, 99.3f, -565.2f), 64.5f),
    RPBsbCameraData(EView_SideFirst, RPUtlVec3(-112.7f, 89.0f, 171.5f),
                    RPUtlVec3(589.5f, -37.4f, 98.9f), 21.0f),
    RPBsbCameraData(EView_SideThird, RPUtlVec3(112.7f, 89.0f, -171.5f),
                    RPUtlVec3(589.5f, -37.4f, 98.9f), 21.0f),
    RPBsbCameraData(23, RPUtlVec3(106.0f, 104.6f, 871.9f),
                    RPUtlVec3(-74.8f, 35.5f, 181.3f), 23.5f),
    RPBsbCameraData(EView_BatterIntro, RPUtlVec3(8.4f, 4.2f, 16.5f),
                    RPUtlVec3(7.4f, 6.8f, -23.3f), 57.1f),
    RPBsbCameraData(EView_PlayBallStart, RPUtlVec3(-211.0f, 129.0f, -211.0f),
                    RPUtlVec3(290.0f, 26.5f, 290.0f), 39.0f),
    RPBsbCameraData(EView_PlayBallEnd, RPUtlVec3(-71.0f, 71.0f, -71.0f),
                    RPUtlVec3(395.0f, -207.8f, 395.0f), 39.0f),
    RPBsbCameraData(EView_PitcherWin, RPUtlVec3(104.0f, 7.6f, 91.9f),
                    RPUtlVec3(305.8f, 136.5f, 768.0f), 62.0f),
    RPBsbCameraData(EView_PitcherHigh, RPUtlVec3(103.2f, 17.4f, 92.6f),
                    RPUtlVec3(340.6f, -252.7f, 713.1f), 62.0f),
    RPBsbCameraData(EView_BatterWin, RPUtlVec3(13.9f, 4.0f, 10.4f),
                    RPUtlVec3(-268.1f, 123.3f, -638.1f), 62.0f),
    RPBsbCameraData(EView_BatterHigh, RPUtlVec3(13.1f, 15.0f, 8.7f),
                    RPUtlVec3(-245.2f, -292.5f, -585.5f), 62.0f),
    RPBsbCameraData(EView_Stadium, RPUtlVec3(-223.3f, 145.0f, -223.3f),
                    RPUtlVec3(275.0f, 11.6f, 275.0f), 39.0f),
    RPBsbCameraData(EView_Result, RPUtlVec3(293.0f, 335.0f, 293.0f),
                    RPUtlVec3(775.0f, 111.2f, 775.0f), 39.0f),
    RPBsbCameraData(EView_LineUpStart, RPUtlVec3(42.8f, 7.2f, 42.8f),
                    RPUtlVec3(530.5f, 298.3f, 530.5f), 59.0f),
    RPBsbCameraData(EView_LineUpEnd, RPUtlVec3(-10.2f, 7.2f, -10.2f),
                    RPUtlVec3(477.5f, 298.3f, 477.5f), 59.0f),
    RPBsbCameraData(-1, RPUtlVec3(0.0f, 0.0f, 0.0f),
                    RPUtlVec3(0.0f, 0.0f, 0.0f), 0.0f),
};

//! Limits of IsInField, outside of the foul lines
static RPUtlVec3 sFieldCorner(-50.0f, 0.0f, -50.0f);
//! Target of the Return state, high above the target of the base view
static RPUtlVec3 sReturnTarget(500.0f, 700.0f, 500.0f);
//! View of the Turn state, behind the outfield. Fixed view 23 is the same.
static RPUtlVec3 sTurnPos(106.0f, 104.6f, 871.9f);
static RPUtlVec3 sTurnTarget(-74.8f, 35.5f, 181.3f);

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

static inline f32 Lerp(const f32& from, const f32& to, f32 t) {
    return t * (to - from) + from;
}

/**
 * @brief Gets where a value lies between two others, 0 at x0 and 1 at x1
 */
static inline f32 Rate(f32 x, f32 x0, f32 x1) {
    return (x - x0) / (x1 - x0);
}

static inline void Normalize(nw4r::math::VEC3* pVec) {
    if (0.0f != pVec->x || 0.0f != pVec->y || 0.0f != pVec->z) {
        nw4r::math::VEC3Normalize(pVec, pVec);
    }
}

/**
 * @brief Mirrors a position from a right-handed to a left-handed player
 */
static inline void SwapXZ(nw4r::math::VEC3* pVec) {
    f32 x = pVec->x;
    pVec->x = pVec->z;
    pVec->z = x;
}

/**
 * @brief Gets a fixed view by its number
 * @details The number must be in the table, because the loop has no end.
 *
 * @param no EView
 */
static inline RPBsbCameraData& FindCameraData(int no) {
    for (int i = 0;; i++) {
        if (sCameraData[i].mNo == no) {
            return sCameraData[i];
        }
    }
}

/**
 * @brief Chooses the part of the sine curve and goes back to its start
 *
 * @param from_ Angle at the start in radians
 * @param to_ Angle at the end in radians
 */
inline void RPBsbCamera::SineCurve::Set(f32 from_, f32 to_) {
    from = from_;
    to = to_;
    sinFrom = nw4r::math::SinRad(from_);
    sinTo = nw4r::math::SinRad(to_);
    ratio = 0.0f;
}

/**
 * @brief Moves on by one frame
 */
inline void RPBsbCamera::SineCurve::Advance() {
    ratio += step;
    ratio = Clamp(ratio, 0.0f, 1.0f);
}

/**
 * @brief Gets the ratio of the curve, from 0 at the start to 1 at the end
 */
inline f32 RPBsbCamera::SineCurve::Get() const {
    f32 angle = Lerp(from, to, ratio);
    return (nw4r::math::SinRad(angle) - sinFrom) / (sinTo - sinFrom);
}

/**
 * @brief Cuts to a view
 */
inline void RPBsbCamera::SetData(const RPBsbCameraData& rData) {
    mpData->mPos = rData.mPos;
    mpData->mUp = rData.mUp;
    mpData->mTarget = rData.mTarget;
    mpData->mFovy = rData.mFovy;
}

/**
 * @brief Sets the base view. The camera does not move.
 */
inline void RPBsbCamera::SetBase(const RPBsbCameraData& rData) {
    mBasePos = rData.mPos;
    mBaseUp = rData.mUp;
    mBaseTarget = rData.mTarget;
    mBaseFovy = rData.mFovy;
}

/**
 * @brief Cuts to the base view
 */
inline void RPBsbCamera::SetDataToBase() {
    mpData->mPos = mBasePos;
    mpData->mUp = mBaseUp;
    mpData->mTarget = mBaseTarget;
    mpData->mFovy = mBaseFovy;
}

/**
 * @brief Constructor
 *
 * @param pData Where to put the view
 * @param rPos Position of the home plate
 * @param view 0 for the main view, 1 for the second view
 */
RPBsbCamera::RPBsbCamera(RPBsbCameraData* pData, const nw4r::math::VEC3& rPos,
                         int view)
    : mView(view),
      mMode(0),
      mPitchView(EPitchView_Batter),
      unk20C(false),
      mIsBallOutside(false),
      mIsFocusEnabled(false),
      mIsNoCpu(false),
      mFovyScale(1.0f),
      mpData(pData),
      mpBall(NULL),
      mpAvatar(NULL),
      mpFielder(NULL),
      mpSequence(NULL),
      mpFielderManager(NULL),
      mHomePos(rPos),
      mIsBallFollowed(true),
      mStep(0),
      mTimer(0.0f),
      unk3B0(0) {

    SetBatterView(0, TRUE);

    mPitchState.Set(this, &RPBsbCamera::EnterPitch, &RPBsbCamera::CalcPitch);
    mHitState.Set(this, &RPBsbCamera::EnterHit, &RPBsbCamera::CalcHit);
    mFlyState.Set(this, &RPBsbCamera::EnterFly, &RPBsbCamera::CalcFly);
    mBehindState.Set(this, &RPBsbCamera::EnterBehind, &RPBsbCamera::CalcBehind);
    mReturnState.Set(this, &RPBsbCamera::EnterReturn, &RPBsbCamera::CalcReturn);
    mAreaState.Set(this, &RPBsbCamera::EnterArea, &RPBsbCamera::CalcArea);
    mFaceState.Set(this, &RPBsbCamera::EnterFace, &RPBsbCamera::CalcFace);
    mRunState.Set(this, &RPBsbCamera::EnterRun, &RPBsbCamera::CalcRun);
    mSideState.Set(this, &RPBsbCamera::EnterSide, &RPBsbCamera::CalcSide);
    mVsState.Set(this, &RPBsbCamera::EnterVs, &RPBsbCamera::CalcVs);
    mTurnState.Set(this, &RPBsbCamera::EnterTurn, &RPBsbCamera::CalcTurn);
    mZoomState.Set(this, &RPBsbCamera::EnterZoom, &RPBsbCamera::CalcZoom);
    mMoveState.Set(this, &RPBsbCamera::EnterMove, &RPBsbCamera::CalcMove);
    mResultState.Set(this, &RPBsbCamera::EnterResult, &RPBsbCamera::CalcResult);
}

RPBsbCamera::~RPBsbCamera() {}

/**
 * @brief Does nothing (called after the constructor)
 */
void RPBsbCamera::OnConfigure() {}

/**
 * @brief Does nothing (called when the sequence loads its resources)
 */
void RPBsbCamera::OnLoadResource() {}

/**
 * @brief Resets the camera. It does not move until the next SetMode.
 */
void RPBsbCamera::OnReset() {
    mStep = 0;
    mTimer = 0.0f;
    mRiseRate = 0.0f;
    unk3AC = 0.0f;
    mpFielder = NULL;

    Reset();
}

/**
 * @brief Makes EMode_Pitch show the pitch from behind the home plate
 * @details The arguments have no effect.
 */
void RPBsbCamera::SetBatterView(int /* view */, BOOL /* unk */) {
    unk20C = false;
    mPitchView = EPitchView_Batter;
    unk3AC = BATTER_VIEW_UNK;
}

/**
 * @brief Makes EMode_Pitch show the pitch from behind the pitcher
 * @details The arguments have no effect.
 */
void RPBsbCamera::SetPitcherView(int /* view */, BOOL /* unk */) {
    mPitchView = EPitchView_Pitcher;
    unk3AC = PITCHER_VIEW_UNK;
}

/**
 * @brief Chooses the view for a part of the game
 * @details This also turns the depth of field off.
 *
 * @param mode EMode
 */
void RPBsbCamera::SetMode(int mode) {
    mIsBallOutside = false;
    SetFocusEnable(false);
    mMode = mode;

    switch (mode) {
    case EMode_Pitch:
        SetNextState(&mPitchState);
        break;

    case EMode_VsPitcher:
        SetNextState(&mVsState);
        break;

    case EMode_VsBatter:
        SetNextState(&mVsState);
        break;

    case EMode_Pitch2:
        SetNextState(&mPitchState);
        break;

    case EMode_HitHomerun:
        SetNextState(&mBehindState);
        break;

    case EMode_Hit:
        SetNextState(&mHitState);
        break;

    case EMode_Area:
        SetNextState(&mAreaState);
        break;

    case EMode_AreaEnd:
        SetNextState(&mPitchState);
        break;

    case EMode_Run:
        SetNextState(&mRunState);
        break;

    case EMode_Return:
        SetNextState(&mReturnState);
        break;

    case EMode_Face:
        SetNextState(&mFaceState);
        break;

    case EMode_Turn:
        SetNextState(&mTurnState);
        break;

    case EMode_BatterIntro:
    case EMode_PitcherWin:
    case EMode_PitcherHigh:
    case EMode_BatterWin:
    case EMode_BatterHigh:
    case EMode_Stadium:
        SetNextState(&mZoomState);
        break;

    case EMode_Result:
        SetNextState(&mResultState);
        break;

    case EMode_PlayBall:
    case EMode_LineUp:
        SetNextState(&mMoveState);
        break;
    }
}

/**
 * @brief Tests whether the turn of EMode_Turn has taken TURN_FRAMES
 */
bool RPBsbCamera::IsTurnEnd() const {
    if (IsCurrentState(&mTurnState) && mTimer > TURN_FRAMES) {
        return true;
    }

    return false;
}

/**
 * @brief Moves the camera and applies the view, once SetMode has set a state
 */
BOOL RPBsbCamera::OnCalculate() {
    Calc();

    if (!IsInitState()) {
        CalcFocus();

        if (sIsApplied) {
            mpData->Apply(mFovyScale);
        }
    }

    return FALSE;
}

/**
 * @brief Does nothing (debug draw)
 */
BOOL RPBsbCamera::OnDebugDraw() {
    return FALSE;
}

/**
 * @brief Takes the camera out of the list of objects
 */
void RPBsbCamera::OnExit() {
    Remove();
}

void RPBsbCamera::CalcInit() {}

/**
 * @brief Chooses the view for the pitch
 * @details It also shows the pitcher in place of the fielder on the mound.
 */
void RPBsbCamera::EnterPitch() {
    mStep = 0;
    mTimer = 0.0f;

    const RPBsbCameraData* pData = &FindCameraData(EView_Pitch);

    switch (mPitchView) {
    case EPitchView_Batter:
        unk3AC = BATTER_VIEW_UNK;
        pData = &FindCameraData(EView_Pitch);
        break;

    case EPitchView_Pitcher:
        unk3AC = PITCHER_VIEW_UNK;
        if (mIsNoCpu) {
            pData = &FindCameraData(EView_PitcherVs);
        } else {
            pData = &FindCameraData(EView_PitcherCpu);
        }
        break;
    }

    SetBase(*pData);

    if (mpAvatar->mIsLeftHanded && mPitchView == EPitchView_Batter) {
        SwapXZ(&mBasePos);
        SwapXZ(&mBaseTarget);
    }

    if (mpSequence != NULL) {
        mpSequence->ShowPitcherForPitch();
    }
}

/**
 * @brief Cuts to the base view, from the second frame of the state on
 */
void RPBsbCamera::CalcPitch() {
    static f32 PITCH_RATE = 0.1f;

    switch (mStep) {
    case 0:
        mStep++;
        break;

    case 1:
        SetDataToBase();

        // No effect: the view is the same as the base view now
        mpData->mPos = RPBsbLerp(mpData->mPos, mBasePos, PITCH_RATE);
        mpData->mTarget = RPBsbLerp(mpData->mTarget, mBaseTarget, PITCH_RATE);
        mpData->mFovy = Lerp(mpData->mFovy, mBaseFovy, PITCH_RATE);
        break;
    }
}

/**
 * @brief Starts to watch a hit
 */
void RPBsbCamera::EnterHit() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Chooses the view for a batted ball
 * @details The camera stands still in this state. In the batter's view there
 * are three cases:
 * - A high and fast ball: the view from behind (Behind state).
 * - A ball that is not in the field: back to the Pitch state.
 * - Anything else: the side view, after HIT_WATCH_FRAMES.
 *
 * The pitcher's view always changes to the side view.
 */
void RPBsbCamera::CalcHit() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 ballDir = mpBall->mpPhysics->GetVel();

    f32 speed = nw4r::math::VEC3Len(&ballDir);
    Normalize(&ballDir);

    if (mPitchView == EPitchView_Batter) {
        if (ballDir.y > HIT_HIGH_DIR_Y && speed > HIT_HIGH_SPEED) {
            SetNextState(&mBehindState);
        } else if (mTimer > HIT_WATCH_FRAMES) {
            SetNextState(&mSideState);
        } else if (!IsInField(ballPos)) {
            SetNextState(&mPitchState);
        }
    } else if (mTimer > HIT_WATCH_FRAMES) {
        SetNextState(&mSideState);
    }

    mTimer += FRAME_STEP;
}

/**
 * @brief Starts to follow a fly ball. Nothing starts this state.
 */
void RPBsbCamera::EnterFly() {
    mStep = 0;
    unk28C = 0.0f;
    unk288 = 0.0f;
    unk284 = 0.0f;
    mTimer = 0.0f;
}

/**
 * @brief Follows a fly ball: turns to it, rises and zooms
 * @details Nothing starts this state, so this function never runs.
 */
void RPBsbCamera::CalcFly() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    switch (mStep) {
    // Turn to the ball
    case 0: {
        target = target + (ballPos - target) * FLY_TARGET_RATE;

        if (mpBall->mpPhysics->mTime > FLY_WAIT_TIME) {
            mIsBallFollowed = true;
            mRiseRate = 0.0f;
            mStep++;
        }
        break;
    }

    // Turn to the ball, rise and zoom
    case 1: {
        // Stop at the point where the ball reaches the seats, the wall around
        // them or the edge of the foul territory
        if (mpBall->mpPhysics->mIsTouching) {
            int attribute = mpBall->mpHit->attribute;
            if (attribute == RPBsbField::EAttribute_Stand ||
                attribute == RPBsbField::EAttribute_FoulEdge ||
                attribute == RPBsbField::EAttribute_OuterWall) {
                mIsBallFollowed = false;
            }
        }

        if (mIsBallFollowed) {
            mLastBallPos = mpBall->mpPhysics->GetPos();
        }

        ballPos = mLastBallPos;
        target = target + (ballPos - target) * FLY_TARGET_RATE;

        RPUtlVec3 diff;
        diff = ballPos - mHomePos;
        f32 dist = nw4r::math::VEC3Len(&diff);

        // The camera goes up when the ball is far away
        f32 cameraHeight = pos.y;
        if (dist > FLY_RISE_DIST_1) {
            cameraHeight = FLY_RISE_HEIGHT;
        } else if (dist > FLY_RISE_DIST_0) {
            f32 t = (dist - FLY_RISE_DIST_0) /
                    (FLY_RISE_DIST_1 - FLY_RISE_DIST_0);
            cameraHeight = t * (FLY_RISE_HEIGHT - cameraHeight) + cameraHeight;
        }

        mRiseRate += FLY_RISE_ACCEL;
        if (mRiseRate > RISE_RATE_MAX) {
            mRiseRate = RISE_RATE_MAX;
        }
        pos.y = mRiseRate * (cameraHeight - pos.y) + pos.y;

        // Zoom: a high ball needs a wide view
        f32 heightScale = 1.0f;
        f32 ballHeight = ballPos.y;
        if (ballHeight <= FLY_HEIGHT_0) {
            heightScale = FLY_FOVY_MIN;
        } else if (ballHeight <= FLY_HEIGHT_1) {
            // MATCH: With Rate the registers change
            heightScale = (heightScale - FLY_FOVY_MIN) *
                              ((ballHeight - FLY_HEIGHT_0) /
                               (FLY_HEIGHT_1 - FLY_HEIGHT_0)) +
                          FLY_FOVY_MIN;
        } else if (ballHeight > FLY_HEIGHT_3) {
            heightScale = FLY_FOVY_MAX;
        } else if (ballHeight > FLY_HEIGHT_2) {
            // @bug Uses the scale in place of the height, so the result is
            // about -2 and distScale decides alone. No effect in the game,
            // because this state never runs.
            heightScale = (FLY_FOVY_MAX - heightScale) *
                              Rate(heightScale, FLY_HEIGHT_2, FLY_HEIGHT_3) +
                          heightScale;
        }

        // A far ball needs a narrow view
        f32 distScale = 1.0f;
        if (dist > FLY_ZOOM_DIST_1) {
            distScale = FLY_FOVY_MIN;
        } else if (dist > FLY_ZOOM_DIST_0) {
            distScale = distScale -
                        (distScale - FLY_FOVY_MIN) *
                            Rate(dist, FLY_ZOOM_DIST_0, FLY_ZOOM_DIST_1);
        }

        // The wider view wins
        f32 scale = heightScale > distScale ? heightScale : distScale;
        if (!sIsHeightZoom) {
            scale = distScale;
        }
        if (!sIsDistZoom) {
            scale = heightScale;
        }
        if (!sIsDistZoom && !sIsHeightZoom) {
            scale = 1.0f;
        }

        fovy = FLY_FOVY_RATE * (mBaseFovy * scale - fovy) + fovy;
        fovy = Clamp(fovy, mBaseFovy * FLY_FOVY_MIN, mBaseFovy * FLY_FOVY_MAX);
        break;
    }
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

/**
 * @brief Starts the view of a hit from behind
 */
void RPBsbCamera::EnterBehind() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Shows a hit from behind the home plate
 * @details Used for a high hit in a match and for each hit in the home run
 * training. The camera waits, and goes back to the Pitch state if the ball is
 * not in the field. Then it moves behind the home plate and looks up in the
 * direction of the ball. It does not follow the ball. In a match, the side view
 * comes next. In the home run training, the camera rises a little when the ball
 * falls or leaves the field, and then stays there until the next SetMode.
 */
void RPBsbCamera::CalcBehind() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 ballVel = mpBall->mpPhysics->GetVel();
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    // The result is not used
    RPUtlVec3 diff = ballPos - pos;

    switch (mStep) {
    // Wait
    case 0:
        if (mTimer > BEHIND_WAIT_FRAMES) {
            mStep++;
            unk28C = 0.0f;
            unk288 = 0.0f;
            unk284 = 0.0f;
        }

        if (!IsInField(ballPos)) {
            SetNextState(&mPitchState);
        }
        break;

    // Prepare the view in the direction of the ball
    case 1: {
        RPUtlVec3 dir = ballPos - mHomePos;
        dir.y = 0.0f;
        nw4r::math::VEC3Normalize(&dir, &dir);

        mPosTo = mHomePos - dir * BEHIND_DIST;
        mPosTo.y = BEHIND_POS_Y;

        RPUtlVec3 targetDir;
        targetDir = dir;
        targetDir.y = BEHIND_DIR_Y;
        mTargetTo = mPosTo + targetDir * BEHIND_TARGET_DIST;

        mFovyTo = BEHIND_FOVY;
        mTimer = 0.0f;
        mStep++;
        // fallthrough
    }

    // Move to the view
    case 2: {
        // The ratio is not used
        f32 ratio = mTimer / BEHIND_MOVE_FRAMES;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        pos = pos + (mPosTo - pos) * BEHIND_RATE;
        target = target + (mTargetTo - target) * BEHIND_RATE;
        fovy = BEHIND_RATE * (mFovyTo - fovy) + fovy;

        if (sIsBehindEnd) {
            if (mMode == EMode_Hit) {
                if (mTimer > BEHIND_FRAMES) {
                    SetNextState(&mSideState);
                }
            } else if ((ballVel.y < 0.0f && ballPos.y < BEHIND_FALL_HEIGHT) ||
                       mIsBallOutside) {
                mIsBallFollowed = true;
                mRiseRate = 0.0f;
                mStep++;
            }
        }
        break;
    }

    // Rise (only in the home run training)
    case 3:
        mRiseRate += BEHIND_RISE_ACCEL;
        if (mRiseRate > RISE_RATE_MAX) {
            mRiseRate = RISE_RATE_MAX;
        }

        pos.y = mRiseRate * (BEHIND_RISE_HEIGHT - pos.y) + pos.y;
        fovy = BEHIND_FOVY_RATE * (mBaseFovy * BEHIND_FOVY_SCALE - fovy) + fovy;
        break;
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

/**
 * @brief Starts the way back to the base view
 * @details Only for EMode_Return (not used).
 */
void RPBsbCamera::EnterReturn() {
    const RPBsbCameraData* pData = mpData;

    mStep = 0;
    mTimer = 0.0f;
    mReturnStep = RETURN_STEP;
    mFallSpeed = 0.0f;
    mPosFrom = pData->mPos;
    mTargetFrom = pData->mTarget;
}

/**
 * @brief Moves back to the base view, first with a look at the sky
 * @details Only for EMode_Return (not used).
 */
void RPBsbCamera::CalcReturn() {
    static f32 RETURN_RATE = 0.05f;

    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    switch (mStep) {
    // Wait
    case 0:
        if (mTimer > RETURN_WAIT_FRAMES) {
            mStep++;
            mReturnRatio = 0.0f;
            mTimer = 0.0f;
        }
        break;

    // Move to the base position and look up
    case 1:
        sReturnTarget.x = mBaseTarget.x;
        sReturnTarget.z = mBaseTarget.z;

        // No effect: the step is at its limit from the start
        mReturnStep -= RETURN_STEP_DECEL;
        if (mReturnStep < RETURN_STEP_MIN) {
            mReturnStep = RETURN_STEP_MIN;
        }

        target = mTargetFrom + (sReturnTarget - mTargetFrom) * mReturnRatio;
        pos = mPosFrom + (mBasePos - mPosFrom) * mReturnRatio;
        fovy = RETURN_FOVY_RATE * (RETURN_FOVY - fovy) + fovy;

        mReturnRatio += mReturnStep;
        if (mReturnRatio > 1.0f) {
            mTimer = 0.0f;
            mStep++;
        }
        break;

    // Pause
    case 2:
        if (mTimer > RETURN_END_FRAMES) {
            mStep++;
            mFallSpeed = 0.0f;
            mTimer = 0.0f;
        }
        break;

    // Look down to the base target and zoom in
    case 3:
        mFallSpeed += RETURN_FALL_ACCEL;
        target.y -= mFallSpeed;
        if (target.y < mBaseTarget.y) {
            target.y = mBaseTarget.y;
        }

        target.x = RETURN_RATE * (mBaseTarget.x - target.x) + target.x;
        target.z = RETURN_RATE * (mBaseTarget.z - target.z) + target.z;
        pos = pos + (mBasePos - pos) * RETURN_RATE;

        fovy -= mFallSpeed * RETURN_FOVY_SPEED;
        if (fovy < mBaseFovy) {
            fovy = mBaseFovy;
        }

        if (mTimer > RETURN_FRAMES) {
            mStep++;
        }
        break;

    // End
    case 4:
        break;
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

void RPBsbCamera::EnterArea() {}

/**
 * @brief Moves to a view of the whole field. The field of view does not change.
 */
void RPBsbCamera::CalcArea() {
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    const RPBsbCameraData& rData = FindCameraData(EView_Area);

    mpData->mPos = RPBsbLerp(pos, rData.mPos, AREA_RATE);
    mpData->mTarget = RPBsbLerp(target, rData.mTarget, AREA_RATE);
}

/**
 * @brief Prepares the move to the player's face
 * @details Only for EMode_Face (not used).
 */
void RPBsbCamera::EnterFace() {
    mStep = 0;
    mTimer = 0.0f;
    mFovyTo = FACE_FOVY;
    mFovyFrom = mpData->mFovy;

    const RPBsbCameraData& rData = FindCameraData(EView_Face);
    RPBsbAvatar* pAvatar = mpAvatar;
    mFacePosFrom = mpData->mPos;
    mPosTo = rData.mPos;

    if (pAvatar->mIsLeftHanded) {
        SwapXZ(&mPosTo);
    }

    RPUtlVec3 dir;
    RPUtlVec3 offset(1.0f, 0.0f, 1.0f);
    offset *= FACE_OFFSET_SCALE;

    RPUtlVec3 face = pAvatar->GetPos();
    face.y += FACE_OFFSET_Y;
    face += offset;

    dir = face - mPosTo;
    nw4r::math::VEC3Normalize(&dir, &dir);
    dir *= FACE_TARGET_DIST;
    mTargetTo = mPosTo + dir;

    dir = mpData->mTarget - mpData->mPos;
    nw4r::math::VEC3Normalize(&dir, &dir);
    dir *= FACE_TARGET_DIST;
    mFaceTargetFrom = mpData->mPos + dir;
}

/**
 * @brief Moves to the player's face and zooms in, and the player looks back
 * @details Only for EMode_Face (not used). The state starts again at its end.
 */
void RPBsbCamera::CalcFace() {
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    switch (mStep) {
    // Move, then zoom
    case 0: {
        f32 ratio = mTimer / FACE_FRAMES;
        f32 zoom = (mTimer - FACE_ZOOM_START) / FACE_ZOOM_FRAMES;
        ratio = Clamp(ratio, 0.0f, 1.0f);
        zoom = Clamp(zoom, 0.0f, 1.0f);

        target = RPBsbLerp(mFaceTargetFrom, mTargetTo, ratio);
        pos = RPBsbLerp(mFacePosFrom, mPosTo, ratio);
        fovy = Lerp(mFovyFrom, mFovyTo, zoom);
        mTimer += FRAME_STEP;

        if (mTimer > FACE_LOOK_FRAME) {
            mpAvatar->mIsLooking = true;
            mpAvatar->mLookPos = pos;
        }

        if (mTimer > FACE_ZOOM_START + FACE_ZOOM_FRAMES) {
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // Wait
    case 1:
        mTimer += FRAME_STEP;
        if (mTimer > FACE_WAIT_FRAMES) {
            SetNextState(&mFaceState);
        }
        break;
    }

    mpData->mPos = pos;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
    mTimer += FRAME_STEP;
}

/**
 * @brief Cuts to a view of all bases for the runners
 */
void RPBsbCamera::EnterRun() {
    const RPBsbCameraData* pData;

    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD) {
        pData = &FindCameraData(EView_RunStd);
    } else {
        pData = &FindCameraData(EView_RunWide);
    }

    mpData->mPos = pData->mPos;
    mpData->mTarget = pData->mTarget;
    mpData->mFovy = pData->mFovy;
}

void RPBsbCamera::CalcRun() {}

/**
 * @brief Cuts to the side of the field that is opposite to the ball
 * @details It also shows the fielder on the mound in place of the pitcher.
 */
void RPBsbCamera::EnterSide() {
    mTimer = 0.0f;
    mStep = 0;
    mLookRatio = 0.0f;

    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    const RPBsbCameraData* pData;

    if (ballPos.x > ballPos.z) {
        pData = &FindCameraData(EView_SideFirst);
    } else {
        pData = &FindCameraData(EView_SideThird);
    }

    mpData->mPos = pData->mPos;
    mpData->mTarget = ballPos;

    if (mpSequence != NULL) {
        mpSequence->ShowPitcher(FALSE, TRUE);
    }
}

/**
 * @brief Follows the batted ball from the side of the field
 * @details The camera only turns and zooms. After a catch it zooms in. In the
 * second view, mpFielderManager is NULL, so the last step does not come.
 */
void RPBsbCamera::CalcSide() {
    RPUtlVec3 ballPos = mpBall->mpPhysics->GetPos();
    RPUtlVec3 ballVel = mpBall->mpPhysics->GetVel();
    RPUtlVec3 ground;
    ground = ballPos;
    ground.y = SIDE_LOOK_HEIGHT;
    RPUtlVec3 look;
    RPBsbFielderManager* pFielderManager = mpFielderManager;
    RPUtlVec3 target;
    target = mpData->mTarget;

    // Look at the ball until it falls for the first time. Then look more and
    // more at the ground under it.
    if (ballVel.y > 0.0f && 0.0f == mLookRatio) {
        look = ballPos;
    } else {
        look = ballPos + (ground - ballPos) * mLookRatio;

        mLookRatio += SIDE_LOOK_STEP;
        if (mLookRatio > 1.0f) {
            mLookRatio = 1.0f;
        }
    }

    // Zoom in on a far ball, or zoom out when the ball leaves the field
    ground.y = 0.0f;
    f32 dist = nw4r::math::VEC3Len(&ground);
    f32 ratio = Clamp((dist - SIDE_DIST_NEAR) /
                          (SIDE_DIST_FAR - SIDE_DIST_NEAR),
                      0.0f, 1.0f);

    f32 fovy;
    if (mIsBallOutside) {
        fovy = mpData->mFovy;
        fovy += SIDE_FOVY_STEP;
        if (fovy > SIDE_FOVY_MAX) {
            fovy = SIDE_FOVY_MAX;
        }
    } else {
        fovy = ratio * (SIDE_FOVY_FAR - SIDE_FOVY_NEAR) + SIDE_FOVY_NEAR;
    }

    switch (mStep) {
    // Wait for a catch
    case 0:
        if (!mIsBallOutside && mpBall->mpPhysics->mIsCaught) {
            mTimer = 0.0f;
            // Nothing reads the curve
            mCatchCurve.Set(0.0f, NW4R_MATH_PI / 2.0f);
            mStep++;
        }
        break;

    // Zoom in, and wait until a fielder holds or throws the ball
    case 1:
        fovy = Lerp(mpData->mFovy, fovy * SIDE_CATCH_FOVY,
                    SIDE_CATCH_FOVY_RATE);

        if (pFielderManager != NULL) {
            int position;
            if (pFielderManager->HasAnyCaught(&position)) {
                mpFielder = pFielderManager->FindFielder(position);
                mStep++;
            }
        }
        break;

    // Keep the zoom, and look at an infielder who throws to first base
    case 2:
        if (mpFielder->mIsThrowToFirst) {
            fovy = Lerp(mpData->mFovy, fovy * SIDE_FIELDER_FOVY,
                        SIDE_CATCH_FOVY_RATE);

            look = mpFielder->GetPos();
            look.y += SIDE_FIELDER_HEIGHT;
        } else {
            fovy = Lerp(mpData->mFovy, fovy * SIDE_CATCH_FOVY,
                        SIDE_CATCH_FOVY_RATE);
        }
        break;
    }

    target = target + (look - target) * SIDE_RATE;
    mTimer += FRAME_STEP;
    mpData->mTarget = target;
    mpData->mFovy = fovy;
}

/**
 * @brief Cuts to the pitcher or the batter at the start of a match
 */
void RPBsbCamera::EnterVs() {
    RPBsbAvatar* pAvatar = mpAvatar;

    mStep = 0;
    mTimer = 0.0f;

    switch (mMode) {
    case EMode_VsPitcher:
        if (pAvatar != NULL && pAvatar->mIsLeftHanded) {
            SetBase(FindCameraData(EView_VsPitcherLeft));
        } else {
            SetBase(FindCameraData(EView_VsPitcherRight));
        }
        break;

    case EMode_VsBatter:
        if (pAvatar != NULL && pAvatar->mIsLeftHanded) {
            SetBase(FindCameraData(EView_VsBatterLeft));
        } else {
            SetBase(FindCameraData(EView_VsBatterRight));
        }
        break;
    }

    SetDataToBase();
}

/**
 * @brief Moves to the base view
 * @details EnterVs has already set it, so nothing moves.
 */
void RPBsbCamera::CalcVs() {
    static f32 VS_RATE = 0.1f;

    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    f32 fovy = mpData->mFovy;

    mpData->mPos = pos + (mBasePos - pos) * VS_RATE;
    mpData->mTarget = target + (mBaseTarget - target) * VS_RATE;
    mpData->mFovy = VS_RATE * (mBaseFovy - fovy) + fovy;
}

/**
 * @brief Cuts to the view for a change of sides, behind the outfield
 * @details It also shows the fielder on the mound in place of the pitcher.
 */
void RPBsbCamera::EnterTurn() {
    mStep = 0;
    mTimer = 0.0f;
    mTurnSpeed = TURN_SPEED;

    RPBsbCameraData data;
    data.mPos = sTurnPos;
    data.mUp.x = 0.0f;
    data.mUp.y = 1.0f;
    data.mUp.z = 0.0f;
    data.mTarget = sTurnTarget;
    data.mFovy = TURN_FOVY;
    SetData(data);

    if (mpSequence != NULL) {
        mpSequence->ShowPitcher(FALSE, TRUE);
    }
}

/**
 * @brief Turns the camera on the spot, slower and slower
 */
void RPBsbCamera::CalcTurn() {
    nw4r::math::MTX34 mtx;
    RPUtlVec3 pos;
    pos = mpData->mPos;
    RPUtlVec3 target;
    target = mpData->mTarget;
    RPUtlVec3 dir = target - pos;

    RPUtlVec3 axis(0.0f, 1.0f, 0.0f);
    RPUtlMath::RotAxisRad(&mtx, &axis, mTurnSpeed);
    dir = RPUtlMath::MultVec(mtx, dir);

    mTurnSpeed *= TURN_SPEED_RATE;
    mTimer += FRAME_STEP;
    mpData->mTarget = pos + dir;
}

/**
 * @brief Cuts to a fixed view and prepares its zoom
 * @details In all modes, the hand of mpAvatar decides whether the view is
 * mirrored. The function also shows the pitcher in place of the fielder on the
 * mound.
 */
void RPBsbCamera::EnterZoom() {
    bool isZoom = true;

    mStep = 0;
    mTimer = 0.0f;

    RPBsbCameraData data;

    switch (mMode) {
    case EMode_BatterIntro:
        data = FindCameraData(EView_BatterIntro);
        break;

    case EMode_PitcherWin:
        data = FindCameraData(EView_PitcherWin);
        break;

    case EMode_PitcherHigh:
        data = FindCameraData(EView_PitcherHigh);
        break;

    case EMode_BatterWin:
        data = FindCameraData(EView_BatterWin);
        break;

    case EMode_BatterHigh:
        data = FindCameraData(EView_BatterHigh);
        break;

    case EMode_Stadium:
        data = FindCameraData(EView_Stadium);
        isZoom = false;
        break;
    }

    if (isZoom) {
        data.mFovy *= ZOOM_FOVY_SCALE;
        mZoomSpeed = ZOOM_SPEED;
        mZoomAccel = ZOOM_ACCEL;
    } else {
        mZoomSpeed = 0.0f;
        mZoomAccel = 0.0f;
    }

    if (mpAvatar->mIsLeftHanded) {
        SwapXZ(&data.mPos);
        SwapXZ(&data.mTarget);
    }

    SetData(data);

    if (mpSequence != NULL) {
        mpSequence->ShowPitcherForZoom();
    }
}

/**
 * @brief Zooms in, slower and slower
 */
void RPBsbCamera::CalcZoom() {
    f32 fovy = mpData->mFovy;

    mZoomSpeed += mZoomAccel;
    if (mZoomSpeed < 0.0f) {
        mZoomSpeed = 0.0f;
    }

    fovy -= mZoomSpeed;
    mpData->mFovy = fovy;
}

/**
 * @brief Chooses the two views of the move and cuts to the first one
 */
void RPBsbCamera::EnterMove() {
    mTimer = 0.0f;
    mStep = 0;
    mMoveCurve.Set(-NW4R_MATH_PI / 2.0f, NW4R_MATH_PI / 2.0f);

    switch (mMode) {
    case EMode_PlayBall:
        mMoveFrom = FindCameraData(EView_PlayBallStart);
        mMoveTo = FindCameraData(EView_PlayBallEnd);
        mMoveCurve.step = MOVE_STEP_0;
        break;

    case EMode_LineUp:
        mMoveFrom = FindCameraData(EView_LineUpStart);
        mMoveTo = FindCameraData(EView_LineUpEnd);
        mMoveCurve.step = MOVE_STEP_1;

        for (int i = 0; i < MOVE_SKIP_FRAMES; i++) {
            mMoveCurve.Advance();
        }
        break;
    }

    SetData(mMoveFrom);
}

/**
 * @brief Moves from one fixed view to the other with a slow start and end
 */
void RPBsbCamera::CalcMove() {
    mMoveCurve.Advance();
    f32 ratio = mMoveCurve.Get();

    mpData->mPos = RPBsbLerp(mMoveFrom.mPos, mMoveTo.mPos, ratio);
    mpData->mTarget = RPBsbLerp(mMoveFrom.mTarget, mMoveTo.mTarget, ratio);
}

/**
 * @brief Cuts to the view behind the table with the runs
 */
void RPBsbCamera::EnterResult() {
    mStep = 0;
    mTimer = 0.0f;
    mTurnAngle = 0.0f;
    unk3A8 = 0.0f;

    RPBsbCameraData data;

    switch (mMode) {
    case EMode_Result:
        data = FindCameraData(EView_Result);
        break;
    }

    SetData(data);
    SetBase(data);
}

/**
 * @brief Turns the camera on the spot at an even speed
 */
void RPBsbCamera::CalcResult() {
    nw4r::math::MTX34 mtx;
    RPUtlVec3 dir = mBaseTarget - mBasePos;

    mTurnAngle += RESULT_TURN_SPEED;
    if (mTurnAngle > 2.0f * NW4R_MATH_PI) {
        mTurnAngle -= 2.0f * NW4R_MATH_PI;
    }

    RPUtlVec3 axis(0.0f, 1.0f, 0.0f);
    RPUtlMath::Identity(&mtx);
    RPUtlMath::RotAxisRad(&mtx, &axis, mTurnAngle);
    dir = RPUtlMath::MultVec(mtx, dir);

    mpData->mTarget = mBasePos + dir;
}

/**
 * @brief Tests whether a position is in front of the home plate and not far
 * outside of the foul lines
 * @details The field starts at a line just behind the home plate, at a right
 * angle to the direction of the pitch.
 */
bool RPBsbCamera::IsInField(const nw4r::math::VEC3& rPos) const {
    static RPUtlVec3 sOffset(-5.0f, 0.0f, -5.0f);

    RPUtlVec3 corner = mHomePos + sOffset;
    if (rPos.x + rPos.z + -1.0f * corner.x + -1.0f * corner.z < 0.0f) {
        return false;
    }

    if (rPos.x < sFieldCorner.x || rPos.z < sFieldCorner.z) {
        return false;
    }

    return true;
}

/**
 * @brief Turns the depth of field on or off
 * @details The setting belongs to the scene, not only to this view.
 */
void RPBsbCamera::SetFocusEnable(bool enable) {
    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();

    if (enable) {
        pDOF->On();
    } else {
        pDOF->Off();
    }

    mIsFocusEnabled = enable;
}

/**
 * @brief Sets the values of the depth of field while it is on
 */
// MATCH: This function must come last in the file, because its constants come
// first in .sdata2.
void RPBsbCamera::CalcFocus() {
    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();

    if (mIsFocusEnabled) {
        pDOF->SetFocusDist(FOCUS_DIST);

        if (FOCUS_RANGE <= 0.0f) {
            FOCUS_RANGE = 0.1f;
        }

        pDOF->SetFocusRange(FOCUS_RANGE);
        pDOF->SetBlurRadius(BLUR_RADIUS);
    }
}
