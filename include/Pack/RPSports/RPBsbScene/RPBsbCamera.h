#ifndef RP_SPORTS_BSB_CAMERA_H
#define RP_SPORTS_BSB_CAMERA_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbAvatar;
class RPBsbBall;
class RPBsbFielder;
class RPBsbFielderManager;
class RPBsbSequenceVs;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Moves the camera of one view
 * @details RPBsbSequenceBase owns two: camera 0 for the main view and camera 1
 * for the second view. The second view shows the pitcher beside the batter at
 * the start of each match, and is the small picture in a match between two
 * players. In a training game, camera 1 never gets a mode, so it stays still.
 *
 * The sequences call SetMode at each part of the game (EMode). SetMode picks
 * one of the states, and the state moves the camera until the next SetMode.
 * The states for a batted ball also change on their own: mHitState watches the
 * first frames, then picks mBehindState, mSideState or mPitchState.
 *
 * The result goes to mpData in each update, and from there to the RPGrpCamera
 * and the RPGrpScreen of the view. Many states use a fixed view from the table
 * at the top of the source file.
 *
 * Axes: the home plate is at the origin. X goes to third base, Z goes to first
 * base and Y goes up. To swap X and Z mirrors a view for a left-handed player.
 */
class RPBsbCamera : public RPUtlBaseSequence, public RPUtlObject {
public:
    /**
     * @brief Part of the game, for SetMode
     * @details "Not used" means that no sequence asks for the mode.
     */
    enum EMode {
        EMode_VsPitcher = 1, //!< Start of a match, close to the pitcher
        EMode_VsBatter,      //!< Start of a match, close to the batter
        EMode_Pitch,         //!< Before and during a pitch
        EMode_Pitch2,        //!< Same as EMode_Pitch, not used
        EMode_HitHomerun,    //!< Hit in the home run training
        EMode_Hit,           //!< Hit in a match
        EMode_Area,          //!< Shows the target area (RPBsbSequenceUchiwake)
        EMode_AreaEnd,       //!< Same as EMode_Pitch, after EMode_Area
        EMode_Return,        //!< Not used
        EMode_Face,          //!< Not used
        EMode_Run,           //!< Runners go to the next bases after a play
        EMode_Turn,          //!< The teams change sides
        EMode_BatterIntro,   //!< Introduces a batter
        EMode_PlayBall,      //!< "Play ball!"
        EMode_PitcherWin,    //!< Two-player match, the team in the field won
        EMode_PitcherHigh,   //!< Pitcher from above, not used
        EMode_BatterWin,     //!< Two-player match, the team at bat won
        EMode_BatterHigh,    //!< Batter from above, not used
        EMode_Stadium,       //!< Far behind the home plate, not used
        EMode_Result,        //!< Table with the runs at the end of a match
        EMode_LineUp,        //!< Each team stands in a line
    };

    /**
     * @brief Whose view EMode_Pitch shows
     * @details The camera is behind this player and looks at the other one.
     */
    enum EPitchView {
        EPitchView_Batter,  //!< From behind the home plate
        EPitchView_Pitcher, //!< From behind the pitcher
    };

public:
    RPBsbCamera(RPBsbCameraData* pData, const nw4r::math::VEC3& rPos, int view);
    virtual ~RPBsbCamera(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void OnConfigure();    // at 0x40
    virtual void OnLoadResource(); // at 0x44
    virtual void OnReset();        // at 0x48
    virtual BOOL OnCalculate();    // at 0x4C
    virtual BOOL OnDebugDraw();    // at 0x50
    virtual void OnExit();         // at 0x54

    virtual void EnterPitch();  // at 0x58
    virtual void CalcPitch();   // at 0x5C
    virtual void EnterHit();    // at 0x60
    virtual void CalcHit();     // at 0x64
    virtual void EnterFly();    // at 0x68
    virtual void CalcFly();     // at 0x6C
    virtual void EnterBehind(); // at 0x70
    virtual void CalcBehind();  // at 0x74
    virtual void EnterReturn(); // at 0x78
    virtual void CalcReturn();  // at 0x7C
    virtual void EnterArea();   // at 0x80
    virtual void CalcArea();    // at 0x84
    virtual void EnterFace();   // at 0x88
    virtual void CalcFace();    // at 0x8C
    virtual void EnterRun();    // at 0x90
    virtual void CalcRun();     // at 0x94
    virtual void EnterSide();   // at 0x98
    virtual void CalcSide();    // at 0x9C
    virtual void EnterVs();     // at 0xA0
    virtual void CalcVs();      // at 0xA4
    virtual void EnterTurn();   // at 0xA8
    virtual void CalcTurn();    // at 0xAC
    virtual void EnterZoom();   // at 0xB0
    virtual void CalcZoom();    // at 0xB4
    virtual void EnterMove();   // at 0xB8
    virtual void CalcMove();    // at 0xBC
    virtual void EnterResult(); // at 0xC0
    virtual void CalcResult();  // at 0xC4

    void SetMode(int mode);
    bool IsTurnEnd() const;
    bool IsInField(const nw4r::math::VEC3& rPos) const;

    void SetBatterView(int view, BOOL unk);
    void SetPitcherView(int view, BOOL unk);
    void SetFocusEnable(bool enable);
    void CalcFocus();

private:
    typedef RPUtlSequenceState<RPBsbCamera> State;

    /**
     * @brief Ratio from 0 to 1 that follows a part of a sine curve
     * @details Set chooses the part by its two angles. From -pi/2 to pi/2 the
     * ratio starts and ends slowly.
     */
    struct SineCurve {
        SineCurve()
            : ratio(0.0f),
              step(0.0f),
              from(0.0f),
              to(0.0f),
              sinFrom(0.0f),
              sinTo(0.0f) {}

        void Set(f32 from_, f32 to_);
        void Advance();
        f32 Get() const;

        f32 ratio;   // at 0x0, progress from 0 to 1
        f32 step;    // at 0x4, change of the progress per frame
        f32 from;    // at 0x8, angle in radians
        f32 to;      // at 0xC, angle in radians
        f32 sinFrom; // at 0x10
        f32 sinTo;   // at 0x14
    };

    void SetData(const RPBsbCameraData& rData);
    void SetBase(const RPBsbCameraData& rData);
    void SetDataToBase();

public:
    State mPitchState;                     // at 0x40, waits for the pitch
    State mHitState;                       // at 0x60, first frames after a hit
    State mFlyState;                       // at 0x80, never starts
    State mBehindState;                    // at 0xA0, hit from behind
    State mReturnState;                    // at 0xC0, only for EMode_Return
    State mAreaState;                      // at 0xE0
    State mFaceState;                      // at 0x100, only for EMode_Face
    State mRunState;                       // at 0x120
    State mSideState;                      // at 0x140, follows the batted ball
    State mVsState;                        // at 0x160
    State mTurnState;                      // at 0x180
    State mZoomState;                      // at 0x1A0, fixed view with a zoom
    State mMoveState;                      // at 0x1C0, from one view to another
    State mResultState;                    // at 0x1E0
    int mView;                             // at 0x200, 0 or 1, never read
    int mMode;                             // at 0x204, EMode, or 0 at the start
    int mPitchView;                        // at 0x208, EPitchView
    bool unk20C;                           // at 0x20C, set to false, never read
    bool mIsBallOutside;                   // at 0x20D, the ball left the field
    bool mIsFocusEnabled;                  // at 0x20E, depth of field is on
    bool mIsNoCpu;                         // at 0x20F, match of two players
    f32 mRiseRate;                         // at 0x210, for the way up
    f32 mFovyScale;                        // at 0x214, always 1
    RPUtlVec3 mBasePos;                    // at 0x218, view of the last SetBase
    RPUtlVec3 mBaseUp;                     // at 0x224
    RPUtlVec3 mBaseTarget;                 // at 0x230
    f32 mBaseFovy;                         // at 0x23C
    RPUtlVec3 mFacePosFrom;                // at 0x240, only for mFaceState
    char UNK_0x24C[0x258 - 0x24C];
    RPUtlVec3 mFaceTargetFrom;             // at 0x258, only for mFaceState
    f32 mFovyFrom;                         // at 0x264
    f32 mFovyTo;                           // at 0x268
    RPBsbCameraData* mpData;               // at 0x26C, current view
    RPBsbBall* mpBall;                     // at 0x270, set at a hit
    RPBsbAvatar* mpAvatar;                 // at 0x274, batter, or pitcher
    RPBsbFielder* mpFielder;               // at 0x278, who has the ball
    // The next two are NULL, except for camera 0 in a match
    RPBsbSequenceVs* mpSequence;           // at 0x27C
    RPBsbFielderManager* mpFielderManager; // at 0x280
    f32 unk284;                            // at 0x284, set to 0, never read
    f32 unk288;                            // at 0x288, set to 0, never read
    f32 unk28C;                            // at 0x28C, set to 0, never read
    RPUtlVec3 mHomePos;                    // at 0x290, home plate
    RPUtlVec3 mLastBallPos;                // at 0x29C, only for mFlyState
    bool mIsBallFollowed;                  // at 0x2A8, only read in mFlyState
    int mStep;                             // at 0x2AC, step in the state
    f32 mTimer;                            // at 0x2B0, in frames
    RPUtlVec3 mPosTo;                      // at 0x2B4
    RPUtlVec3 mTargetTo;                   // at 0x2C0
    RPUtlVec3 mPosFrom;                    // at 0x2CC, only for mReturnState
    RPUtlVec3 mTargetFrom;                 // at 0x2D8, only for mReturnState
    f32 mFallSpeed;                        // at 0x2E4, only for mReturnState
    f32 mReturnStep;                       // at 0x2E8, of mReturnRatio
    f32 mReturnRatio;                      // at 0x2EC, only for mReturnState
    SineCurve mCatchCurve;                 // at 0x2F0, set but never used
    f32 mLookRatio;                        // at 0x308, only for mSideState
    f32 mTurnSpeed;                        // at 0x30C, radians per frame
    char UNK_0x310[0x314 - 0x310];
    f32 mZoomSpeed;                        // at 0x314, degrees per frame
    f32 mZoomAccel;                        // at 0x318, change of mZoomSpeed
    RPBsbCameraData mMoveFrom;             // at 0x31C, only for mMoveState
    RPBsbCameraData mMoveTo;               // at 0x354, only for mMoveState
    SineCurve mMoveCurve;                  // at 0x38C, only for mMoveState
    f32 mTurnAngle;                        // at 0x3A4, in mResultState, radians
    f32 unk3A8;                            // at 0x3A8, set to 0, never read
    f32 unk3AC;                            // at 0x3AC, 0 or 200, never read
    int unk3B0;                            // at 0x3B0, set to 0, never read
};

//! @}

#endif
