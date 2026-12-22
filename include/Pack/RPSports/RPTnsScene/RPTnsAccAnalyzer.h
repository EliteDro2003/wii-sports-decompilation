#ifndef RP_SPORTS_TNS_ACC_ANALYZER_H
#define RP_SPORTS_TNS_ACC_ANALYZER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsCtrlPlayer;

// NOTE: No official symbols exist for this class. It is named after its unit.
// All member names are guesses.

/**
 * @brief Analyzes the Wii Remote acceleration to find racket swings
 */
class RPTnsAccAnalyzer : public RP_DEBUG_STUB_2 {
public:
    enum ESide {
        ESide_A, // The acceleration turns counterclockwise
        ESide_B, // The acceleration turns clockwise
        ESide_None
    };

public:
    explicit RPTnsAccAnalyzer(RPTnsCtrlPlayer* pCtrl);
    virtual ~RPTnsAccAnalyzer(); // at 0x8

    /**
     * @brief Reads the samples of this frame
     *
     * @param chan Wii Remote channel
     * @param bias Side that needs a stronger swing (see ESide)
     */
    void Calc(int chan, int bias);

    /**
     * @brief Adds one acceleration sample and finds the start and end of a
     * swing
     */
    void AddSample(const nw4r::math::VEC3& rAcc);

    /**
     * @brief Resets the swing values at the start of a swing
     */
    void StartSwing();

    /**
     * @brief Adds one sample of a swing
     */
    void AddSwingSample(const nw4r::math::VEC3& rAcc);

    /**
     * @brief Adds one sample of a swing and finds the side of the swing
     */
    void CalcSwing(const nw4r::math::VEC3& rAcc);

    /**
     * @brief Ignores swings for the next frames
     */
    void Lock();

    f32 GetTiltZ() const {
        return mTiltZ;
    }
    f32 GetTurn() const {
        return mTurn;
    }
    f32 GetAngleRange() const {
        return mAngleRange;
    }
    f32 GetPower() const {
        return mPower;
    }
    f32 GetRatioZ() const {
        return mRatioZ;
    }

private:
    static const int HISTORY_NUM = 256;
    static const int SAMPLE_NUM = 1024;
    static const int PEAK_NUM = 6;
    static const int LOCK_FRAMES = 30;

    /**
     * @brief One sample of a swing
     */
    struct Sample {
        nw4r::math::VEC3 acc; // at 0x0
        f32 angle;            // at 0xC
    };

private:
    static BOOL CalcAngle(f32* pAngle, const nw4r::math::VEC2& rAcc);

private:
    RPTnsCtrlPlayer* mpCtrl;     // at 0x4
    f32 mHistoryZ[HISTORY_NUM];  // at 0x8
    f32* mpHistoryZ;             // at 0x408
    Sample mSamples[SAMPLE_NUM]; // at 0x40C
    Sample* mpSample;            // at 0x440C
    BOOL mIsSwing;               // at 0x4410
    int mSlowNum;                // at 0x4414
    f32 mTiltZ;                  // at 0x4418 (average before the swing)
    f32 field_0x441C;            // at 0x441C
    f32 mTurn;                   // at 0x4420
    f32 mAngle;                  // at 0x4424
    f32 mAngleMin;               // at 0x4428
    f32 mAngleMax;               // at 0x442C
    f32 mAngleRange;             // at 0x4430
    f32 mPower;                  // at 0x4434
    f32 mRatioZ;                 // at 0x4438
    int mSide;                   // at 0x443C
    f32 mPeaks[PEAK_NUM];        // at 0x4440 (largest last)
    f32 mTurnA;                  // at 0x4458
    f32 mTurnB;                  // at 0x445C
    int field_0x4460;            // at 0x4460
    int field_0x4464;            // at 0x4464
    int mBias;                   // at 0x4468
    int mSwingBias;              // at 0x446C
    int mLockFrame;              // at 0x4470
};

//! @}

#endif
