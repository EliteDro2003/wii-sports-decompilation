#ifndef RP_SPORTS_TNS_BALL_RECORDER_H
#define RP_SPORTS_TNS_BALL_RECORDER_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModelRecord.h>

#include <cstring>

//! @addtogroup rp_tns
//! @{

// NOTE: All names are guesses.
// This comes before RPTnsBall, because the original has the vtable after the one of
// RPTnsBall.

/**
 * @brief State of a ball that is recorded for the replay
 */
struct RPTnsBallRecord {
    u8 isVisible : 1; // at 0x0
};

/**
 * @brief Recorder of the visibility of a ball
 */
class RPTnsBallRecorder : public RPGrpModelRecorder<RPTnsBallRecord> {
public:
    explicit RPTnsBallRecorder(u16 frames)
        : RPGrpModelRecorder<RPTnsBallRecord>(frames) {}

    virtual void Copy(RPTnsBallRecord& rDst,
                      const RPTnsBallRecord& rSrc) const { // at 0xC
        rDst = rSrc;
    }

    virtual void Interpolate(RPTnsBallRecord& rDst,
                             const RPTnsBallRecord& rFrame0,
                             const RPTnsBallRecord& /* rFrame1 */,
                             f32 /* t */) const { // at 0x10
        rDst = rFrame0;
    }

    virtual void Clear(RPTnsBallRecord& rFrame) const { // at 0x14
        std::memset(&rFrame, 0, sizeof(RPTnsBallRecord));
    }
};

//! @}

#endif
