#ifndef RP_SPORTS_BOX_ACC_ANALYZER_H
#define RP_SPORTS_BOX_ACC_ANALYZER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>
#include <Pack/RPUtility/RPUtlAccAnalyzer.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
struct AccHistory;

// NOTE: Only the name of RPBoxAccAnalyzer is official (from the unit name).
// The other classes and every member are guesses.

/**
 * @brief Point that follows two axes of the acceleration at a fixed speed
 */
struct RPBoxAccSmooth {
    nw4r::math::VEC2 mValue; // at 0x0
    f32 mStableRange;        // at 0x8
    f32 mStep;               // at 0xC
    u16 mStableFrame;        // at 0x10, frames close to the target
    u16 mStableFrameMax;     // at 0x12

    void Reset() {
        mValue.x = mValue.y = 0.0f;
        mStableRange = 0.3f;
        mStep = 0.01f;
        mStableFrame = 0;
        mStableFrameMax = 10;
    }

    void Calc(const nw4r::math::VEC2& rTarget) {
        nw4r::math::VEC2 diff = rTarget - mValue;
        f32 len = nw4r::math::VEC2Len(&diff);

        if (len < mStableRange) {
            mStableFrame++;
        } else {
            mStableFrame = 0;
        }

        if (len > 0.0f) {
            f32 rate = mStep / len;
            mValue.x += rate * diff.x;
            mValue.y += rate * diff.y;
        }
    }
};

/**
 * @brief Finds a swing and its return on one axis
 */
struct RPBoxAccPeak {
    /**
     * @brief State
     */
    enum EState {
        EState_Wait,
        EState_Start,
        EState_Swing,
        EState_Return,
        EState_Found,
        EState_End,
    };

    EState mState;    // at 0x0
    f32 mValue;       // at 0x4
    f32 mBase;        // at 0x8, value before the swing
    f32 mStartSpeed;  // at 0xC
    f32 mSwingRange;  // at 0x10
    f32 mReturnRange; // at 0x14
    u8 mFrame;        // at 0x18
    u8 mReturnFrame;  // at 0x19, longest return
    f32 mPeak;        // at 0x1C
    s8 mSign;         // at 0x20

    void Reset() {
        mValue = 0.0f;
        mBase = 0.0f;
        mState = EState_Wait;
        mSwingRange = 1.05f;
        mReturnRange = 0.4f;
        mStartSpeed = 0.1f;
        mFrame = 0;
        mReturnFrame = 6;
        mPeak = 0.0f;
        mSign = 0;
    }

    void Calc(f32 value);
};

/**
 * @brief Turns the direction of gravity into the attitude of the controller
 */
struct RPBoxAccAttitude {
    nw4r::math::VEC3 mUp;     // at 0x0, up axis of the controller
    nw4r::math::VEC3 mAngle;  // at 0xC, tilt as part of a half turn
    nw4r::math::MTX34 mMtx;   // at 0x18
    nw4r::math::VEC3 mDir;    // at 0x48
    nw4r::math::VEC3 unk54;   // at 0x54
    f32 mTwistRate;           // at 0x60, picks the axis of the twist
};

/**
 * @brief Values taken from a range of past samples
 */
class RPBoxAccSampler {
public:
    /**
     * @brief Value to take from a sample
     */
    enum EType {
        EType_X,
        EType_Y,
        EType_Z,
        EType_Len,
    };

    //! Most samples in one range
    static const int SAMPLE_MAX = 200;

protected:
    static f32 sSamples[SAMPLE_MAX];

public:
    RPBoxAccSampler(RPUtlAccAnalyzer* pAnalyzer, u32 start, u32 num, int type,
                    s8 sign);
    virtual ~RPBoxAccSampler() {} // at 0x8
};

/**
 * @brief Sum and range of past samples
 */
class RPBoxAccStat : public RPBoxAccSampler {
public:
    f32 mSum; // at 0x4
    f32 mMax; // at 0x8
    f32 mMin; // at 0xC

public:
    RPBoxAccStat(RPUtlAccAnalyzer* pAnalyzer, u32 start, u32 num, int type,
                 s8 sign);
    virtual ~RPBoxAccStat() {} // at 0x8
};

/**
 * @brief Finds punches in the acceleration of a controller
 */
class RPBoxAccAnalyzer : public RPUtlAccAnalyzer {
    friend class RPBoxAccSampler;

public:
    /**
     * @brief Optional parts
     */
    enum {
        EFlag_Attitude = 1 << 0,
        EFlag_Peak = 1 << 1,
        EFlag_Smooth = 1 << 2,
    };

    /**
     * @brief Kind of punch that was found
     */
    enum EPunch {
        EPunch_None,
        EPunch_1,
        EPunch_2,
        EPunch_3, //!< RPBoxCtrl knows it, this class never sets it
    };

private:
    struct SmoothSet {
        RPBoxAccSmooth xy; // at 0x0
        RPBoxAccSmooth xz; // at 0x14
        RPBoxAccSmooth yz; // at 0x28
    };

    struct PeakSet {
        RPBoxAccPeak x; // at 0x0
        RPBoxAccPeak y; // at 0x24
        RPBoxAccPeak z; // at 0x48
    };

    /**
     * @brief History that fills in saturated samples
     */
    class Tracker : public IRPSysHostIOSocket {
    public:
        u8 unk4[0xC];         // at 0x4
        u8 unk10[0x20];       // at 0x10
        int unk30;            // at 0x30
        AccHistory* mpHistory; // at 0x34
    };

public:
    u8 mSide;               // at 0x44, 0 is the left hand
    u16 mSmoothFrame;       // at 0x48
    f32 mSmoothRange;       // at 0x4C
    f32 mSmoothStep;        // at 0x50
    f32 unk54;              // at 0x54
    char unk58[0x74 - 0x58];
    Tracker* mpTracker;     // at 0x74
    u32 mFlags;             // at 0x78
    u16 mHistory;           // at 0x7C
    u32 mFrame;             // at 0x80
    int unk84;              // at 0x84
    EPunch mPunch;          // at 0x88
    f32 mPower;             // at 0x8C
    u16 mWaitFrame;         // at 0x90
    s16 unk92;              // at 0x92
    s16 unk94;              // at 0x94
    s16 unk96;              // at 0x96
    SmoothSet* mpSmooths;   // at 0x98
    RPBoxAccAttitude* mpAttitude; // at 0x9C
    PeakSet* mpPeaks;       // at 0xA0

public:
    RPBoxAccAnalyzer(u32 flags, u16 history, u8 side);
    virtual ~RPBoxAccAnalyzer() {} // at 0x8

    virtual void reset();   // at 0xC
    virtual void calc();    // at 0x10
    virtual void onReset(); // at 0x14

private:
    void CalcAttitude();
};

//! @}

#endif
