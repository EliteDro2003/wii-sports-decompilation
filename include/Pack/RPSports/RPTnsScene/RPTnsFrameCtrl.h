#ifndef RP_SPORTS_TNS_FRAME_CTRL_H
#define RP_SPORTS_TNS_FRAME_CTRL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Frame counter of an animation
 *
 * @details RPTnsAvatar has one for each motion that it blends.
 */
class RPTnsFrameCtrl {
public:
    enum EMode {
        EMode_Once, //!< Stops at the end
        EMode_Loop, //!< Goes back to the start after the end
    };

public:
    RPTnsFrameCtrl();

    void Set(f32 frame, f32 end, f32 rate, int mode);
    void Calc();
    BOOL IsEnd() const;

public:
    f32 mFrame; // at 0x0
    f32 mEnd;   // at 0x4, length, and last frame of EMode_Once
    f32 mRate;  // at 0x8, change of mFrame in each Calc
    int mMode;  // at 0xC, see EMode
};

//! @}

#endif
