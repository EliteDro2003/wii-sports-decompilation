#ifndef RP_SPORTS_BOW_CONTROLLER_WRAPPER_H
#define RP_SPORTS_BOW_CONTROLLER_WRAPPER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The Wii Remote of the player whose turn it is
 *
 * RPBowRemote.cpp has the same struct under the name RPBowRemote, with the
 * functions. BowlerContext points to it. No file includes this header: the
 * others only declare the names.
 */
struct ControllerWrapper {
    // total size: 0x1C
    int playerNo;      // offset 0x0, size 0x4
    int chan;          // offset 0x4, size 0x4 (channel of the Wii Remote)
    u8 enabled;        // offset 0x8, size 0x1 (off: no button counts)
    u8 releasedB;      // offset 0x9, size 0x1 (B was up since
                       // RPBowRemoteResetHoldB)
    u8 pad_0xA[0x2];   // offset 0xA, size 0x2
    int ballTypes[4];  // offset 0xC, size 0x10 (ball model of each player)
};

/**
 * @brief Eight flags and a Wii Remote
 *
 * RPBowScoreManager has a pointer to one. No code that uses it is known, so the
 * meaning of the flags is unknown.
 */
struct ControllerWrapperManager {
    // total size: 0x10
    u8 flag_00;                            // offset 0x0, size 0x1
    u8 flag_01;                            // offset 0x1, size 0x1
    u8 flag_02;                            // offset 0x2, size 0x1
    u8 flag_03;                            // offset 0x3, size 0x1
    u8 flag_04;                            // offset 0x4, size 0x1
    u8 flag_05;                            // offset 0x5, size 0x1
    u8 flag_06;                            // offset 0x6, size 0x1
    u8 flag_07;                            // offset 0x7, size 0x1
    ControllerWrapper* controllerWrapper;  // offset 0x8, size 0x4
    int field_0x0C;                        // offset 0xC, size 0x4
};

//! @}

#endif
