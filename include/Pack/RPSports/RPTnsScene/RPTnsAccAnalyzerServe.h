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
 * @brief Analyzes the Wii Remote acceleration to find the toss of a serve
 */
class RPTnsAccAnalyzerServe : public RP_DEBUG_STUB_2 {
public:
    RPTnsAccAnalyzerServe();
    virtual ~RPTnsAccAnalyzerServe(); // at 0x8

    /**
     * @brief Reads the samples of this frame and looks for the toss
     *
     * @param chan Wii Remote channel
     */
    void Calc(int chan);

    /**
     * @brief Adds one acceleration sample
     */
    void AddSample(const nw4r::math::VEC3& rAcc);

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
    nw4r::math::VEC2 mSamples[SAMPLE_NUM]; // at 0x4
    nw4r::math::VEC2* mpSample;            // at 0x404
    nw4r::math::VEC2 mAverage;             // at 0x408
    nw4r::math::VEC2 mAverageStep;         // at 0x410
    f32 mUpSum;                            // at 0x418
    f32 mDownSum;                          // at 0x41C
    nw4r::math::VEC2 mAverageDir;          // at 0x420
    BOOL mIsTossing;                       // at 0x428
    BOOL mIsTossStart;                     // at 0x42C
    f32 mPower;                            // at 0x430
    f32 mPeaks[PEAK_NUM];                  // at 0x434 (largest last)
};

//! @}

#endif
