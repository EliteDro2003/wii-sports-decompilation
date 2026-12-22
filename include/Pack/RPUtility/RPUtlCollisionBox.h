#ifndef RP_UTILITY_COLLISION_BOX_H
#define RP_UTILITY_COLLISION_BOX_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this file. Names are guesses.

/**
 * @brief Corners and face normals of an oriented box
 */
struct RPUtlBoxShape {
public:
    /**
     * @brief Push-out direction and depth for a point inside a box
     */
    struct PushOut {
        nw4r::math::VEC3 normal; // at 0x0
        f32 depth;               // at 0xC
    };

    /**
     * @brief Edge of a box: a start corner and the direction it runs in
     */
    struct Edge {
        u8 corner; // at 0x0, index into corners
        u8 normal; // at 0x1, index into normals
    };

public:
    RPUtlBoxShape();

    /**
     * @brief Builds the corners and face normals
     *
     * @param rCenter Box center
     * @param rDir Box axes
     * @param rHalf Box half extents
     */
    void Set(const nw4r::math::VEC3& rCenter, const RPUtlDir& rDir,
             const nw4r::math::VEC3& rHalf);

    /**
     * @brief Tests whether a point is inside an oriented box, and if so finds
     * the nearest face
     *
     * @param rPoint Point to test
     * @param rCenter Box center
     * @param rDir Box axes
     * @param rHalf Box half extents
     * @param[out] pOut Nearest face normal (world space) and distance to it
     * @return Whether the point is inside the box
     */
    static bool TestPoint(const nw4r::math::VEC3& rPoint,
                          const nw4r::math::VEC3& rCenter,
                          const RPUtlDir& rDir, const nw4r::math::VEC3& rHalf,
                          PushOut* pOut);

public:
    nw4r::math::VEC3 corners[8]; // at 0x0
    nw4r::math::VEC3 normals[6]; // at 0x60
};

//! The twelve edges of a box
extern "C" const RPUtlBoxShape::Edge lbl_80383990[12];

//! @}

#endif
