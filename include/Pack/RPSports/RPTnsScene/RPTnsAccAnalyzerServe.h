#ifndef RP_SPORTS_TNS_ACC_ANALYZER_SERVE_H
#define RP_SPORTS_TNS_ACC_ANALYZER_SERVE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: No official symbols exist for this class. It is named after its unit.
// All member names are guesses.

/**
 * @brief Finds the toss of a serve in the Wii Remote acceleration
 *
 * @details RPTnsCtrlPlayer owns one and calls Calc every frame, except during a
 * replay. A toss moves the remote up and then slows it down, so the
 * acceleration first grows and then drops along the direction of gravity. The
 * slow average of the samples gives that direction, so it does not matter how
 * the remote is rolled around its length.
 */
class RPTnsAccAnalyzerServe : public RP_DEBUG_STUB_2 {
public:
    RPTnsAccAnalyzerServe();
    virtual ~RPTnsAccAnalyzerServe(); // at 0x8

    void Calc(int chan);
    void AddSample(const nw4r::math::VEC3& rAcc);

    //! Tests whether a toss started in this frame
    BOOL IsTossStart() const {
        return mIsTossStart;
    }
    f32 GetPower() const {
        return mPower;
    }

private:
    static const int SAMPLE_NUM = 128;
    static const int PEAK_NUM = 6;

private:
    nw4r::math::VEC2 mSamples[SAMPLE_NUM]; // at 0x4, X and Y part (ring)
    nw4r::math::VEC2* mpSample;            // at 0x404, next one to write
    nw4r::math::VEC2 mAverage;             // at 0x408, slow average
    nw4r::math::VEC2 mAverageStep;         // at 0x410, last change of mAverage
    f32 mUpSum;                            // at 0x418, fading sum of growth
    f32 mDownSum;                          // at 0x41C, fading sum of drops
    nw4r::math::VEC2 mAverageDir;          // at 0x420, direction of gravity
    BOOL mIsTossing;                       // at 0x428
    BOOL mIsTossStart;                     // at 0x42C
    f32 mPower;                            // at 0x430, of the last toss
    f32 mPeaks[PEAK_NUM];                  // at 0x434, largest last
};

//! @}

#endif
