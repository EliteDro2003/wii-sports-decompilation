#ifndef RP_UTILITY_LAYOUT_SIMPLE_IN_OUT_H
#define RP_UTILITY_LAYOUT_SIMPLE_IN_OUT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameBase.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPSysLytAnmObj;
class RPUtlLytAnmSocket;

// NOTE: The class name is a guess from the unit name. The members are guesses
// too.

/**
 * @brief Layout with animations that open and close it
 * @details It can have several pairs of animations. StartIn chooses one, and
 * StartOut uses the same one.
 */
class RPUtlLayoutSimpleInOut : public RPUtlLytFrameBase {
public:
    enum { cAnmNum = 2 };

public:
    void StartIn(int idx);
    void StartOut();

public:
    int mAnmIdx;       // at 0x8, set by StartIn
    bool mIsInPlaying; // at 0xC
    bool mIsInDone;    // at 0xD
    char UNK_0xE[0x9C - 0xE];
    RPSysLytAnmObj* mpInAnms[cAnmNum];  // at 0x9C
    RPSysLytAnmObj* mpOutAnms[cAnmNum]; // at 0xA4
    bool mIsOutPlaying;                 // at 0xAC
    bool mIsOutDone;                    // at 0xAD
    RPUtlLytAnmSocket* mpSocket;        // at 0xB0, starts with StartIn
};

//! @}

#endif
