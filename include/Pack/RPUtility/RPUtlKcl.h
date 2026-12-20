#ifndef RP_UTILITY_KCL_H
#define RP_UTILITY_KCL_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these types. Names are guesses.

/**
 * @brief One KCL collision prism
 */
struct RPUtlKclPrism {
    f32 height;    // at 0x0
    u16 posIndex;  // at 0x4
    u16 faceIndex; // at 0x6
    u16 edge0;     // at 0x8
    u16 edge1;     // at 0xA
    u16 edge2;     // at 0xC
    u16 attribute; // at 0xE
};

/**
 * @brief KCL collision header
 *
 * @details In the file the first four members are offsets from the start of
 * the header. The loaders turn them into pointers.
 */
struct RPUtlKclHeader {
    nw4r::math::VEC3* pPositions; // at 0x0
    nw4r::math::VEC3* pNormals;   // at 0x4
    RPUtlKclPrism* pPrisms;       // at 0x8
    u8* pBlocks;                  // at 0xC
    f32 thickness;                // at 0x10
    nw4r::math::_VEC3 areaMin;    // at 0x14
    u32 maskX;                    // at 0x20
    u32 maskY;                    // at 0x24
    u32 maskZ;                    // at 0x28
    u32 blockShift;               // at 0x2C
    u32 yShift;                   // at 0x30
    u32 zShift;                   // at 0x34
    f32 sphereRadius;             // at 0x38
};

//! @}

#endif
