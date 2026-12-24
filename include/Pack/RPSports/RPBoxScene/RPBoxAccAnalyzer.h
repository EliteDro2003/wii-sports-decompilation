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
class RPBoxAccAnalyzer;
class RPBoxAccTracker;

// NOTE: Only the name of RPBoxAccAnalyzer is official (from the unit name).
// The other classes and every member are guesses.

/**
 * @brief Point that follows two axes of the acceleration at a fixed speed
 * @details The game never reads the result.
 */
struct RPBoxAccSmooth {
    nw4r::math::VEC2 mValue; // at 0x0
    f32 mStableRange;        // at 0x8, distance that counts as close
    f32 mStep;               // at 0xC, distance per frame
    u16 mStableFrame;        // at 0x10, frames close to the target
    u16 mStableFrameMax;     // at 0x12, never read

    void Reset();
    /**
     * @brief Moves the point one step towards the target
     * @details It can pass the target by less than one step.
     */
    void Calc(const nw4r::math::VEC2& rTarget) {
        nw4r::math::VEC2 diff(rTarget.x - mValue.x, rTarget.y - mValue.y);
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
 * @details The value has to leave the place where it started by mSwingRange,
 * and then go past that place by mReturnRange on the other side. The game never
 * reads the result.
 */
struct RPBoxAccPeak {
    /**
     * @brief State
     */
    enum EState {
        EState_Wait,   //!< Waits for a fast change
        EState_Start,  //!< Moves away from the base
        EState_Swing,  //!< Outside of the swing range
        EState_Return, //!< Back inside, has to reach the other side
        EState_Found,  //!< Swing and return found, lasts one frame
        EState_End,    //!< Pause before the next one
    };

    EState mState;    // at 0x0
    f32 mValue;       // at 0x4, newest value
    f32 mBase;        // at 0x8, value at the start of the swing
    f32 mStartSpeed;  // at 0xC, change per frame that starts a swing
    f32 mSwingRange;  // at 0x10, distance of a swing from the base
    f32 mReturnRange; // at 0x14, distance on the other side of the base
    u8 mFrame;        // at 0x18, frames in the state
    u8 mReturnFrame;  // at 0x19, longest return
    f32 mPeak;        // at 0x1C, largest distance from the base
    s8 mSign;         // at 0x20, direction of the swing

    void Reset();
    void Calc(f32 value);
};

/**
 * @brief Attitude of the controller, from the direction of its acceleration
 * @details The game never reads it.
 */
struct RPBoxAccAttitude {
    nw4r::math::VEC3 mDown;  // at 0x0, -Y axis of mMtx
    nw4r::math::VEC3 mAngle; // at 0xC, tilt in half turns, y is always 0
    nw4r::math::MTX34 mMtx;  // at 0x18
    //! Direction of the last acceleration that was not upside down
    nw4r::math::VEC3 mDir;   // at 0x48
    nw4r::math::VEC3 unk54;  // at 0x54, all 1, never read
    f32 mTwistRate;          // at 0x60, picks the axis of the half turn
};

/**
 * @brief Values taken from a range of past samples
 * @details All samplers share one buffer, so it holds the values of the newest
 * sampler only.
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
        EType_Len, //!< Length of the acceleration
    };

    //! Most samples in one range
    static const int SAMPLE_MAX = 200;

protected:
    static f32 sSamples[SAMPLE_MAX];

public:
    RPBoxAccSampler(RPBoxAccAnalyzer* pAnalyzer, u32 start, u32 num, int type,
                    s8 sign);
    virtual ~RPBoxAccSampler(); // at 0x8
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
    RPBoxAccStat(RPBoxAccAnalyzer* pAnalyzer, u32 start, u32 num, int type,
                 s8 sign);
    virtual ~RPBoxAccStat() {} // at 0x8
};

/**
 * @brief Finds punches in the acceleration of a controller
 * @details RPBoxCtrl owns one for the Nunchuk and one for the Wii Remote. It
 * adds the samples of the controller, calls calc() once per frame and reads
 * mPunch, mPower and the average acceleration. A punch is a sudden change: the
 * average of the newest samples is compared with the average of the samples
 * before them.
 *
 * The optional parts are calculated, but nothing reads them.
 */
class RPBoxAccAnalyzer : public RPUtlAccAnalyzer {
    friend class RPBoxAccSampler;

public:
    /**
     * @brief Optional parts
     * @note onReset() needs all of them.
     */
    enum {
        EFlag_Attitude = 1 << 0, //!< mpAttitude
        EFlag_Peak = 1 << 1,     //!< mpPeaks
        EFlag_Smooth = 1 << 2,   //!< mpSmooths
    };

    /**
     * @brief Kind of punch that was found
     */
    enum EPunch {
        EPunch_None,
        EPunch_Straight,
        EPunch_Swing, //!< Hook or uppercut
        EPunch_3,     //!< RPBoxCtrl knows it, this class never sets it
    };

private:
    /**
     * @brief Smooth points, one for each pair of axes
     */
    struct SmoothSet {
        RPBoxAccSmooth xy; // at 0x0
        RPBoxAccSmooth xz; // at 0x14
        RPBoxAccSmooth yz; // at 0x28
    };

    /**
     * @brief Settings of the smooth points
     */
    struct SmoothParam {
        u16 stableFrame; // at 0x0
        f32 stableRange; // at 0x4
        f32 step;        // at 0x8
        f32 unkC;        // at 0xC, never read
    };

    /**
     * @brief Swing finders, one for each axis
     */
    struct PeakSet {
        RPBoxAccPeak x; // at 0x0
        RPBoxAccPeak y; // at 0x24
        RPBoxAccPeak z; // at 0x48
    };

public:
    u8 mSide;                     // at 0x44, 0 Nunchuk, 1 Wii Remote
    SmoothParam mSmoothParam;     // at 0x48
    char unk58[0x74 - 0x58];      // at 0x58, unused
    RPBoxAccTracker* mpTracker;   // at 0x74, gets no samples
    u32 mFlags;                   // at 0x78
    u16 mHistory;                 // at 0x7C, number of samples to keep
    u32 mFrame;                   // at 0x80, frames since the reset
    int unk84;                    // at 0x84, unused
    EPunch mPunch;                // at 0x88, only for the frame of the punch
    f32 mPower;                   // at 0x8C, last punch (0 to 1)
    u16 mWaitFrame;               // at 0x90, frames until the next search
    //! A punch counts only while mOpenFrame is not negative
    s16 mOpenFrame;               // at 0x92
    s16 mCloseFrame;              // at 0x94
    s16 unk96;                    // at 0x96, always 0
    SmoothSet* mpSmooths;         // at 0x98
    RPBoxAccAttitude* mpAttitude; // at 0x9C
    PeakSet* mpPeaks;             // at 0xA0

public:
    RPBoxAccAnalyzer(u32 flags, u16 history, u8 side);
    virtual ~RPBoxAccAnalyzer() {} // at 0x8

    virtual void reset();   // at 0xC
    virtual void calc();    // at 0x10
    virtual void onReset(); // at 0x14

    const nw4r::math::VEC3& GetAverageAcc() const {
        return mAverageAcc;
    }

private:
    void CalcAttitude();
};

/**
 * @brief Keeps a history that fills in saturated samples
 * @details RPUtl_801C72A0 has the functions of this class. Boxing creates and
 * clears it, but never adds samples.
 */
class RPBoxAccTracker : public IRPSysHostIOSocket {
public:
    u8 unk4[0xC];          // at 0x4
    u8 unk10[0x20];        // at 0x10
    int unk30;             // at 0x30, second argument of RPBoxAccTrackerInit
    AccHistory* mpHistory; // at 0x34
};

//! @}

#endif
