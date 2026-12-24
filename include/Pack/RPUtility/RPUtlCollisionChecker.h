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
 * @details Tennis uses it for the ball, the rackets and the blocks of the
 * training wall. A Set function finds the octree block that holds the center of
 * the shape. Each Next call then tests the remaining prisms of that block and
 * stops at the first one that the shape touches. Prisms that lie only in the
 * neighbor blocks are not found.
 *
 * A prism is a triangle that reaches below its face by the thickness of the
 * file.
 */
class RPUtlCollisionChecker {
public:
    enum EType {
        EType_Sphere,
        EType_Point,   // never set
        EType_Segment, // never set
        EType_Box,
    };

    /**
     * @brief One prism the shape touches
     */
    struct Hit {
        nw4r::math::VEC3 normal; // at 0x0, normal of the face
        f32 depth;               // at 0xC, how far the shape is below the face
        u16 attribute;           // at 0x10
        nw4r::math::VEC3 pos;    // at 0x14, contact point (not for a sphere)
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

    void Init(RPUtlKclHeader* pFile);
    BOOL SetSphere(const nw4r::math::VEC3* pPos, f32 radius);

    BOOL SetBox(const nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pAxes,
                const nw4r::math::VEC3* pSize);
    BOOL Next(Hit* pHit);

private:
    BOOL FindBlock(const nw4r::math::VEC3* pPos);
    BOOL NextSphere(Hit* pHit);
    BOOL NextSegment(Hit* pHit) DECOMP_DONT_INLINE;
    BOOL TestPoint(nw4r::math::_VEC3* pPoint, Hit* pHit);
    BOOL TestSegment(Segment* pSegment, Hit* pHit);

private:
    RPUtlKclHeader* mpKcl;        // at 0x0
    char unk4[0x1C - 0x4];        // at 0x4, never used
    u16* mpPrismList;             // at 0x1C, current prism index (0 ends it)
    s32 mType;                    // at 0x20, see EType
    nw4r::math::_VEC3 mSpherePos; // at 0x24
    f32 mRadius;                  // at 0x30
    f32 mRadiusSq;                // at 0x34
    nw4r::math::_VEC3 mPoint;     // at 0x38, point or box corner under test
    Segment mSegment;             // at 0x44
    Segment mBoxCorners[12];      // at 0x5C (only start of the first 8 is used)
    s32 mCornerIdx;               // at 0x17C, next box corner to test
};

//! @}

#endif
