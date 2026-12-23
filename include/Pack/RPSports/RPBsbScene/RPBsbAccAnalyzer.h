#ifndef RP_SPORTS_BSB_ACC_ANALYZER_H
#define RP_SPORTS_BSB_ACC_ANALYZER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
namespace EGG {
class CoreController;
}

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief History of the acceleration of a Wii Remote
 */
class RPBsbAccAnalyzer {
public:
    //! Number of samples to keep
    static const int ACC_NUM = 500;

    /**
     * @brief Test for the end of a recording
     */
    typedef bool (RPBsbAccAnalyzer::*StopFunc)(const RPUtlVec3& rAcc);

public:
    RPBsbAccAnalyzer();
    virtual ~RPBsbAccAnalyzer(); // at 0x8

    void Reset();

    /**
     * @brief Records until the acceleration is smaller than a limit
     */
    void StartUntilStop(f32 limit);
    /**
     * @brief Gets the average of the older Y accelerations
     */
    f32 GetAverageY();
    /**
     * @brief Records until the Z acceleration is smaller than a limit
     */
    void StartUntilBack(const RPUtlVec3& rLimit);

    /**
     * @brief Gets the power of the recorded swing
     */
    f32 GetPower();

    /**
     * @brief Adds the samples of a frame
     *
     * @param pController Controller
     * @param num Number of samples
     */
    void Calc(EGG::CoreController* pController, int num);

private:
    /**
     * @brief Gets the number of recorded samples
     */
    int GetNum() {
        int end = mStopFunc != NULL ? mHead : mEnd;
        int start = mStart;
        return start < end ? end - start : end + ACC_NUM - start;
    }

    bool IsBack(const RPUtlVec3& rAcc);
    bool IsStop(const RPUtlVec3& rAcc);

public:
    RPUtlVec3* mpAccs;    // at 0x4
    int mHead;                   // at 0x8
    int mStart;                  // at 0xC
    int mEnd;                    // at 0x10
    f32* mpAccYs;                // at 0x14
    int mAccYHead;               // at 0x18
    RPUtlVec3 mSum;       // at 0x1C
    StopFunc mStopFunc;          // at 0x28
    RPUtlVec3 mBackLimit; // at 0x34
    f32 mStopLimit;              // at 0x40
};

//! @}

#endif
