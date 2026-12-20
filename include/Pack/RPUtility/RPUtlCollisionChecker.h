#ifndef RP_UTILITY_COLLISION_CHECKER_H
#define RP_UTILITY_COLLISION_CHECKER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlKcl.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Walks the KCL prisms near a shape, one hit at a time
 *
 * @details A Set function finds the octree block that holds the shape. Each
 * Next call then tests the remaining prisms of that block and stops at the
 * first one the shape touches.
 */
class RPUtlCollisionChecker {
public:
    enum EType {
        EType_Sphere,
        EType_Point,
        EType_Segment,
        EType_Box,
    };

    /**
     * @brief One prism the shape touches
     */
    struct Hit {
        nw4r::math::VEC3 normal;  // at 0x0
        f32 depth;                // at 0xC
        u16 attribute;            // at 0x10
        nw4r::math::VEC3 pos;     // at 0x14
    };

    /**
     * @brief Line segment given by its start and its direction
     */
    struct Segment {
        nw4r::math::_VEC3 start; // at 0x0
        nw4r::math::_VEC3 dir;   // at 0xC
    };

public:
    RPUtlCollisionChecker();

    /**
     * @brief Turns the offsets in a KCL header into pointers, in place
     *
     * @param pFile KCL file
     */
    void Init(RPUtlKclHeader* pFile);

    /**
     * @brief Starts a search for the prisms near a sphere
     *
     * @param pPos Sphere center
     * @param radius Sphere radius
     * @return Whether the center is inside the collision area
     */
    BOOL SetSphere(const nw4r::math::VEC3* pPos, f32 radius);

    /**
     * @brief Starts a search for the prisms under the corners of a box
     *
     * @param pPos Box center
     * @param pAxes Box axes (three vectors)
     * @param pSize Box size along each axis
     * @return Whether the center is inside the collision area
     */
    BOOL SetBox(const nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pAxes,
                const nw4r::math::VEC3* pSize);

    /**
     * @brief Finds the next prism the shape touches
     *
     * @param[out] pHit Hit information
     * @return Whether a prism was found
     */
    BOOL Next(Hit* pHit);

private:
    BOOL FindBlock(const nw4r::math::VEC3* pPos);
    BOOL NextSphere(Hit* pHit);
    BOOL NextSegment(Hit* pHit) DECOMP_DONT_INLINE;
    BOOL TestPoint(nw4r::math::_VEC3* pPoint, Hit* pHit);
    BOOL TestSegment(Segment* pSegment, Hit* pHit);

private:
    RPUtlKclHeader* mpKcl;            // at 0x0
    char unk4[0x1C - 0x4];            // at 0x4
    u16* mpPrismList;                 // at 0x1C
    s32 mType;                        // at 0x20
    nw4r::math::_VEC3 mSpherePos;     // at 0x24
    f32 mRadius;                      // at 0x30
    f32 mRadiusSq;                    // at 0x34
    nw4r::math::_VEC3 mPoint;         // at 0x38
    Segment mSegment;                 // at 0x44
    Segment mBoxCorners[12];          // at 0x5C (only start is used)
    s32 mCornerIdx;                   // at 0x17C
};

//! @}

#endif
