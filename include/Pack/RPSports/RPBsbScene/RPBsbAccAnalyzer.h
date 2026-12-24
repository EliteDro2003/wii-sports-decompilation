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
 * @details Each RPBsbRemote owns one and calls Calc every frame. There are two
 * ring buffers: mpAccs gets one sample per frame, and mpAccYs gets one Y value
 * for each sample that the controller has read (see the bug in Calc).
 *
 * A swing or a throw is measured in this way: one of the two Start functions
 * marks the start in mpAccs, the test in mStopFunc finds the end, and GetPower
 * looks at the samples between them.
 */
class RPBsbAccAnalyzer {
public:
    //! Number of samples to keep
    static const int ACC_NUM = 500;

    /**
     * @brief Tests whether a sample ends the recording
     */
    typedef bool (RPBsbAccAnalyzer::*StopFunc)(const RPUtlVec3& rAcc);

public:
    RPBsbAccAnalyzer();
    virtual ~RPBsbAccAnalyzer(); // at 0x8

    void Reset();

    void StartUntilStop(f32 limit);
    f32 GetAverageY();
    void StartUntilBack(const RPUtlVec3& rLimit);

    f32 GetPower();

    void Calc(EGG::CoreController* pController, int num);

private:
    /**
     * @brief Gets the number of recorded samples
     * @details While the recording runs, it ends at the newest sample. When the
     * start and the end are the same, the result is the whole buffer.
     */
    int GetNum() {
        int end = mStopFunc != NULL ? mHead : mEnd;
        int start = mStart;
        return start < end ? end - start : end + ACC_NUM - start;
    }

    bool IsBack(const RPUtlVec3& rAcc);
    bool IsStop(const RPUtlVec3& rAcc);

public:
    RPUtlVec3* mpAccs;    // at 0x4, ring buffer with one sample per frame
    int mHead;            // at 0x8, next index to write in mpAccs
    int mStart;           // at 0xC, first index of the recording
    int mEnd;             // at 0x10, index of the sample that ended it
    f32* mpAccYs;         // at 0x14, ring buffer with all Y values
    int mAccYHead;        // at 0x18, next index to write in mpAccYs
    RPUtlVec3 mSum;       // at 0x1C, sum of the recorded samples, never read
    StopFunc mStopFunc;   // at 0x28, NULL when nothing is recorded
    RPUtlVec3 mBackLimit; // at 0x34, limit of IsBack, which reads only Z
    f32 mStopLimit;       // at 0x40, limit of IsStop
};

//! @}

#endif
