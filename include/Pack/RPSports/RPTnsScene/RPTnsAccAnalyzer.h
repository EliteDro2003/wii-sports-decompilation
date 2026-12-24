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
 * @brief Finds the racket swings of a player in the Wii Remote acceleration
 *
 * @details RPTnsCtrlPlayer owns one and calls Calc every frame, except during a
 * replay. It gets the results through OnSwingStart, OnSwingSide and OnSwingEnd.
 *
 * A swing pulls on the remote along its length (Z axis), so it lasts as long as
 * that part of the acceleration is large. The turn of the X and Y part tells
 * the side of the swing: the analyzer adds up the area that this part covers in
 * each direction until one side has enough.
 */
class RPTnsAccAnalyzer : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Side of the body where a swing starts, for either hand
     *
     * @details The values are the same as in RPTnsPlayer::ESide. The right side
     * is RPTnsSwing::EState_Forehand, the left one EState_Backhand.
     */
    enum ESide {
        ESide_Right, //!< The acceleration turns counterclockwise
        ESide_Left,  //!< The acceleration turns clockwise
        ESide_None
    };

public:
    explicit RPTnsAccAnalyzer(RPTnsCtrlPlayer* pCtrl);
    virtual ~RPTnsAccAnalyzer(); // at 0x8

    void Calc(int chan, int bias);
    void AddSample(const nw4r::math::VEC3& rAcc);
    void StartSwing();
    void AddSwingSample(const nw4r::math::VEC3& rAcc);
    void CalcSwing(const nw4r::math::VEC3& rAcc);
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
        f32 angle;            // at 0xC, of the X and Y part, in radians
    };

private:
    static BOOL CalcAngle(f32* pAngle, const nw4r::math::VEC2& rAcc);

private:
    RPTnsCtrlPlayer* mpCtrl;     // at 0x4
    f32 mHistoryZ[HISTORY_NUM];  // at 0x8, mRatioZ of the last samples (ring)
    f32* mpHistoryZ;             // at 0x408, next one to write
    Sample mSamples[SAMPLE_NUM]; // at 0x40C, of the current swing
    Sample* mpSample;            // at 0x440C, next one to write
    BOOL mIsSwing;               // at 0x4410
    int mSlowNum;                // at 0x4414, slow samples in a row in a swing
    f32 mTiltZ;                  // at 0x4418, average mRatioZ before the swing
    f32 field_0x441C;            // at 0x441C, set to 0 and never read
    f32 mTurn;                   // at 0x4420, area in both directions
    f32 mAngle;                  // at 0x4424, turn since the swing started
    f32 mAngleMin;               // at 0x4428
    f32 mAngleMax;               // at 0x442C
    f32 mAngleRange;             // at 0x4430
    f32 mPower;                  // at 0x4434, from mPeaks
    f32 mRatioZ;                 // at 0x4438, Z part of a sample (-1 to 1)
    int mSide;                   // at 0x443C, ESide of the current swing
    f32 mPeaks[PEAK_NUM];        // at 0x4440, largest changes, largest last
    f32 mTurnRight;              // at 0x4458, area for ESide_Right
    f32 mTurnLeft;               // at 0x445C, area for ESide_Left
    int field_0x4460;            // at 0x4460, set to 1 and never read
    int field_0x4464;            // at 0x4464, set to 1 and never read
    int mBias;                   // at 0x4468, expected side (ESide)
    int mSwingBias;              // at 0x446C, mBias when the swing started
    int mLockFrame;              // at 0x4470, frames until the lock ends
};

//! @}

#endif
