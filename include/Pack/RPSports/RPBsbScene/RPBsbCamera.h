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
 */
class RPBsbCamera : public RPUtlBaseSequence, public RPUtlObject {
public:
    RPBsbCamera(RPBsbCameraData* pData, const nw4r::math::VEC3& rPos, int view);
    virtual ~RPBsbCamera(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void VF_0xC();  // at 0x40
    virtual void VF_0x10(); // at 0x44
    virtual void VF_0x14(); // at 0x48
    virtual BOOL VF_0x18(); // at 0x4C
    virtual BOOL VF_0x20(); // at 0x50
    virtual void VF_0x24(); // at 0x54

    /**
     * @brief Moves to the start view
     */
    virtual void EnterState0(); // at 0x58
    virtual void CalcState0();  // at 0x5C
    /**
     * @brief Follows the pitch until the ball flies or stops
     */
    virtual void EnterState1(); // at 0x60
    virtual void CalcState1();  // at 0x64
    /**
     * @brief Follows a fly ball
     */
    virtual void EnterState2(); // at 0x68
    virtual void CalcState2();  // at 0x6C
    /**
     * @brief Follows a hit from behind the home plate
     */
    virtual void EnterState3(); // at 0x70
    virtual void CalcState3();  // at 0x74
    /**
     * @brief Moves back to the base view and then down to it
     */
    virtual void EnterState4(); // at 0x78
    virtual void CalcState4();  // at 0x7C
    /**
     * @brief Moves to a fixed view of the batter
     */
    virtual void EnterState5(); // at 0x80
    virtual void CalcState5();  // at 0x84
    /**
     * @brief Turns to the batter's face
     */
    virtual void EnterState6(); // at 0x88
    virtual void CalcState6();  // at 0x8C
    /**
     * @brief Fixed view
     */
    virtual void EnterState7(); // at 0x90
    virtual void CalcState7();  // at 0x94
    /**
     * @brief Follows the ball from the side of the field
     */
    virtual void EnterState8(); // at 0x98
    virtual void CalcState8();  // at 0x9C
    /**
     * @brief Moves to the view between two pitches
     */
    virtual void EnterState9(); // at 0xA0
    virtual void CalcState9();  // at 0xA4
    /**
     * @brief Turns around the field
     */
    virtual void EnterState10(); // at 0xA8
    virtual void CalcState10();  // at 0xAC
    /**
     * @brief Zooms out of a fixed view
     */
    virtual void EnterState11(); // at 0xB0
    virtual void CalcState11();  // at 0xB4
    /**
     * @brief Moves from one fixed view to another
     */
    virtual void EnterState12(); // at 0xB8
    virtual void CalcState12();  // at 0xBC
    /**
     * @brief Turns around the base position
     */
    virtual void EnterState13(); // at 0xC0
    virtual void CalcState13();  // at 0xC4

    /**
     * @brief Chooses the state (and with it the view) of the camera
     */
    void SetMode(int mode);
    /**
     * @brief Tests whether the turn around the field is over
     */
    bool IsTurnEnd() const;
    /**
     * @brief Tests whether a position is in front of the home plate
     */
    bool IsInField(const nw4r::math::VEC3& rPos) const;

    // NOTE: The two functions below ignore their arguments.
    void SetPath0(int view, BOOL unk);
    void SetPath1(int view, BOOL unk);
    /**
     * @brief Turns the depth of field on or off
     */
    void SetShadowEnable(bool enable);
    /**
     * @brief Updates the depth of field
     */
    void CalcFocus();

private:
    typedef RPUtlSequenceState<RPBsbCamera> State;

    /**
     * @brief Eases a ratio in and out with a sine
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

        f32 ratio;   // at 0x0
        f32 step;    // at 0x4
        f32 from;    // at 0x8, angle in radians
        f32 to;      // at 0xC
        f32 sinFrom; // at 0x10
        f32 sinTo;   // at 0x14
    };

    void SetData(const RPBsbCameraData& rData);
    void SetBase(const RPBsbCameraData& rData);
    void SetDataToBase();

public:
    State mState0;                        // at 0x40
    State mState1;                        // at 0x60
    State mState2;                        // at 0x80
    State mState3;                        // at 0xA0
    State mState4;                        // at 0xC0
    State mState5;                        // at 0xE0
    State mState6;                        // at 0x100
    State mState7;                        // at 0x120
    State mState8;                        // at 0x140
    State mState9;                        // at 0x160
    State mState10;                       // at 0x180
    State mState11;                       // at 0x1A0
    State mState12;                       // at 0x1C0
    State mState13;                       // at 0x1E0
    int mView;                             // at 0x200
    int mMode;                             // at 0x204
    int mPath;                             // at 0x208
    bool unk20C;                           // at 0x20C
    bool unk20D;                           // at 0x20D
    bool unk20E;                           // at 0x20E, depth of field is on
    bool mIsNoCpu;                         // at 0x20F
    f32 mRiseRate;                         // at 0x210
    f32 mFovyScale;                        // at 0x214
    RPUtlVec3 mBasePos;                    // at 0x218
    RPUtlVec3 mBaseUp;                     // at 0x224
    RPUtlVec3 mBaseTarget;                 // at 0x230
    f32 mBaseFovy;                         // at 0x23C
    RPUtlVec3 mFacePosFrom;                // at 0x240
    char UNK_0x24C[0x258 - 0x24C];
    RPUtlVec3 mFaceTargetFrom;             // at 0x258
    f32 mFovyFrom;                         // at 0x264
    f32 mFovyTo;                           // at 0x268
    RPBsbCameraData* mpData;               // at 0x26C
    RPBsbBall* mpBall;                     // at 0x270
    RPBsbAvatar* mpAvatar;                 // at 0x274, batter or pitcher
    RPBsbFielder* mpFielder;               // at 0x278
    RPBsbSequenceVs* mpSequence;           // at 0x27C
    RPBsbFielderManager* mpFielderManager; // at 0x280
    f32 unk284;                            // at 0x284
    f32 unk288;                            // at 0x288
    f32 unk28C;                            // at 0x28C
    RPUtlVec3 mHomePos;                    // at 0x290
    RPUtlVec3 mLastBallPos;                // at 0x29C
    bool mIsBallFollowed;                  // at 0x2A8
    int mStep;                             // at 0x2AC
    f32 mTimer;                            // at 0x2B0
    RPUtlVec3 mPosTo;                      // at 0x2B4
    RPUtlVec3 mTargetTo;                   // at 0x2C0
    RPUtlVec3 mPosFrom;                    // at 0x2CC
    RPUtlVec3 mTargetFrom;                 // at 0x2D8
    f32 mFallSpeed;                        // at 0x2E4
    f32 mReturnStep;                       // at 0x2E8
    f32 mReturnRatio;                      // at 0x2EC
    SineCurve mCatchCurve;                 // at 0x2F0
    f32 mLookRatio;                        // at 0x308
    f32 mTurnSpeed;                        // at 0x30C
    char UNK_0x310[0x314 - 0x310];
    f32 mZoomSpeed;                        // at 0x314
    f32 mZoomAccel;                        // at 0x318
    RPBsbCameraData mMoveFrom;             // at 0x31C
    RPBsbCameraData mMoveTo;               // at 0x354
    SineCurve mMoveCurve;                  // at 0x38C
    f32 mTurnAngle;                        // at 0x3A4
    f32 unk3A8;                            // at 0x3A8
    f32 unk3AC;                            // at 0x3AC
    int unk3B0;                            // at 0x3B0
};

//! @}

#endif
