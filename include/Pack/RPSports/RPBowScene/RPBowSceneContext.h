#ifndef RP_SPORTS_BOW_SCENE_CONTEXT_H
#define RP_SPORTS_BOW_SCENE_CONTEXT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>

//! @addtogroup rp_bow
//! @{

struct SceneContext {
    // total size: 0xC68
    s32 mUnk0;            // offset 0x0, size 0x4
    u32 mUnk4;            // offset 0x4, size 0x4
    s32 mTotals[4];       // offset 0x8, size 0x10
    bool mIsNewBest[4];   // offset 0x18, size 0x4
    u8 pad_0x1C[0x14];    // offset 0x1C, size 0x14
    s32 mCounter;         // offset 0x30, size 0x4
    u8 mUnk34;            // offset 0x34, size 0x1
    u8 pad_0x35[0x3];     // offset 0x35, size 0x3
    s32 mCurrentRound;    // offset 0x38, size 0x4
    BowlingRoundData mRounds[4][10]; // offset 0x3C, size 0xBE0
    u8 mUnkC1C;           // offset 0xC1C, size 0x1
    u8 pad_0xC1D[0x3];    // offset 0xC1D, size 0x3
    PinStatus pinStatus;  // offset 0xC20, size 0x14
    bool mUnkC34;         // offset 0xC34, size 0x1
    u8 pad_0xC35[0x3];    // offset 0xC35, size 0x3
    s32 field_0xC38;      // offset 0xC38, size 0x4
    s32 field_0xC3C;      // offset 0xC3C, size 0x4
    s32 field_0xC40;      // offset 0xC40, size 0x4
    u8 mUnkC44;           // offset 0xC44, size 0x1
    u8 unkC45[10];        // offset 0xC45, size 0xA
    u8 pad_0xC4F[0x1];    // offset 0xC4F, size 0x1
    s32 unkC50;           // offset 0xC50, size 0x4
    bool mUnkC54;         // offset 0xC54, size 0x1
    u8 mUnkC55;           // offset 0xC55, size 0x1
    u8 pad_0xC56[0x2];    // offset 0xC56, size 0x2
    s32 field_0xC58;      // offset 0xC58, size 0x4
    u8 mUnkC5C;           // offset 0xC5C, size 0x1
    u8 mUnkC5D;           // offset 0xC5D, size 0x1
    u8 pad_0xC5E[0x2];    // offset 0xC5E, size 0x2
    s32 unkC60;           // offset 0xC60, size 0x4
    bool mUnkC64;         // offset 0xC64, size 0x1
};

//! @}

#endif
