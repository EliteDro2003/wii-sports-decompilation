#ifndef RP_SPORTS_TNS_FRAME_CTRL_H
#define RP_SPORTS_TNS_FRAME_CTRL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Frame counter for an animation
 */
class RPTnsFrameCtrl {
public:
    enum EMode {
        EMode_Once,
        EMode_Loop,
    };

public:
    RPTnsFrameCtrl();

    /**
     * @brief Sets every value
     */
    void Set(f32 frame, f32 end, f32 rate, int mode);
    /**
     * @brief Advances the frame
     */
    void Calc();
    /**
     * @brief Tests whether the last frame was reached
     */
    BOOL IsEnd() const;

public:
    f32 mFrame; // at 0x0
    f32 mEnd;   // at 0x4
    f32 mRate;  // at 0x8
    int mMode;  // at 0xC
};

//! @}

#endif
