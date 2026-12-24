#ifndef RP_SPORTS_GOL_KCOL_H
#define RP_SPORTS_GOL_KCOL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief One prism of the course collision: a triangle and the space below it
 * @details The file stores one corner and four normals. Edges 0 and 1 meet at
 * the corner, edge 2 is opposite. The normals of the edges lie in the plane of
 * the triangle and point outwards.
 */
struct RPGolKclPrism {
    f32 height;    // at 0x0, distance from the corner to edge 2
    u16 posIndex;  // at 0x4, the corner
    u16 faceIndex; // at 0x6, normal of the triangle
    u16 edge0;     // at 0x8, normal of edge 0
    u16 edge1;     // at 0xA, normal of edge 1
    u16 edge2;     // at 0xC, normal of edge 2
    u16 attribute; // at 0xE, RPGolKColManager::EAttribute
};

/**
 * @brief Header of the course collision
 * @details In the file the first four members are offsets from the start of the
 * header. RPGolKCol::Init turns them into pointers.
 *
 * The area is a grid of cube-shaped blocks, and each block is the root of an
 * octree. An entry of a node has 32 bits:
 * - Top bit clear: offset to the eight entries of the node below.
 * - Top bit set: offset to a list of prism numbers, which ends with 0. The
 *   first number comes one place after the offset.
 *
 * Both offsets start at the node that holds the entry. The first prism has the
 * number 1.
 */
struct RPGolKclHeader {
    RPGolVec3* pPositions;  // at 0x0
    RPGolVec3* pNormals;    // at 0x4
    RPGolKclPrism* pPrisms; // at 0x8, one entry before the first prism
    u8* pBlocks;            // at 0xC, grid of the octree roots
    f32 thickness;          // at 0x10, depth of a prism below its triangle
    RPGolVec3 areaMin;      // at 0x14, lowest corner of the area
    u32 maskX;              // at 0x20, bits that are zero inside the area
    u32 maskY;              // at 0x24
    u32 maskZ;              // at 0x28
    u32 blockShift;         // at 0x2C, log2 of the size of a root block
    u32 yShift;             // at 0x30, place of the Y index in a block number
    u32 zShift;             // at 0x34, place of the Z index in a block number
    f32 sphereRadius;       // at 0x38, up to here one list is enough
};

/**
 * @brief Outline of one prism, seen from above
 * @details The same values as in RPGolKclPrism, but on the XZ plane.
 */
struct RPGolKclOutline {
    RPGolKclOutline() {}
    ~RPGolKclOutline() {}

    f32 height;      // at 0x0, distance from the corner to edge 2
    RPGolVec2 edge0; // at 0x4, normal of edge 0
    RPGolVec2 edge1; // at 0xC, normal of edge 1
    RPGolVec2 edge2; // at 0x14, normal of edge 2
};

/**
 * @brief Finds the collision prisms near a point
 * @details The base of RPGolKColManager, which is the only user. Lengths are in
 * units of the course (ten per meter).
 *
 * A caller first starts a walk over a list of prisms, and then goes through it.
 * The current prism is where mpList points to. There are three kinds:
 * - StartBlock, then Next: a sphere against the list of one block. The ball
 *   uses it in each step.
 * - CollectSphere, then Start and Next, FindDeepest or NextAttribute: the
 *   prisms around a sphere, from as many blocks as needed. After CollectSphere
 *   the walk can start more than once, with different spheres.
 * - StartColumn, then NextColumn: all prisms above and below a point. The
 *   getters (GetGroundPos, GetNormal, GetAttribute, IsInside) return values of
 *   the current prism.
 *
 * The hole in the green is not part of the file. SetCup marks one prism, and
 * TestSphere then lets the ball fall into it.
 */
class RPGolKCol : public RPGolDebugObject {
public:
    //! Size of the buffer for collected prisms
    enum { LIST_MAX = 256 };

    //! How the prisms in the buffer were collected
    enum EListType {
        EListType_Sphere,
        EListType_Column,
    };

    //! Function that receives the prism list of an octree block
    typedef void (RPGolKCol::*ListFunc)(u16* pList);

public:
    virtual ~RPGolKCol() {} // at 0x8

    void Init(RPGolKclHeader* pFile);

    u16 NextAttribute();

    BOOL TestSphere(const RPGolVec3& rPos, f32 radius, BOOL collect,
                    u32 attrMask, f32* pDepth, RPGolVec3* pNormal, u16* pAttr,
                    BOOL testCup);

    void SetCup(const RPGolVec3& rPos, f32 radius, f32 depth);
    void ClearCup();

    BOOL TestCup(const RPGolVec3& rPos, f32* pDepth, RPGolVec3* pNormal,
                 u16* pAttr, f32 radius);

    void StartBlock(const RPGolVec3& rPos, f32 radius);
    void CollectSphere(const RPGolVec3& rPos, u32 attrMask, BOOL,
                       f32 radius);
    void Start(const RPGolVec3& rPos, f32 radius);

    BOOL Next(f32* pDepth, RPGolVec3* pNormal, u16* pAttr, BOOL testCup);
    BOOL FindDeepest(f32* pDepth, RPGolVec3* pNormal, u16* pAttr);

    BOOL FindSlope(const RPGolVec3& rPos, const RPGolVec2& rDir, f32 dist,
                   f32 maxAngle, f32 minAngle, f32 radius, u32 attrMask,
                   RPGolVec3* pPos, RPGolVec3* pNormal, u16* pAttr,
                   f32* pAngle);

    void StartColumn(const RPGolVec2& rPos, f32 radius);
    BOOL NextColumn();

    void CalcCorners();
    BOOL IsInside(f32 margin);
    RPGolVec3 GetGroundPos();
    const RPGolVec3& GetNormal();
    u16 GetAttribute();

    BOOL FindGround(const RPGolVec2& rPos, RPGolVec3* pPos, RPGolVec3* pNormal,
                    u16* pAttr, u32* pAttrMask);

    /**
     * @brief Gets the lower limit of the collision area
     */
    f32 GetMinHeight() const {
        return mKcl.areaMin.y;
    }

private:
    static RPGolVec3 GetCorner(const RPGolVec3& rVertex, const RPGolVec3& rFace,
                               const RPGolVec3& rEdge2, const RPGolVec3& rEdge,
                               f32 height);
    RPGolVec3 GetPlanePos(const RPGolVec2& rPos, const RPGolVec3& rVertex,
                          const RPGolVec3& rNormal);

    void MakeOutline(RPGolKclPrism* pPrism, RPGolKclOutline* pOutline);

    u16* FindBlock(const RPGolVec3& rPos);
    void VisitSphere(const RPGolVec3& rPos, ListFunc pFunc, f32 radius);
    void VisitBox(u8* pBlock, u32 offset, ListFunc pFunc, u32 minX,
                  u32 minY, u32 minZ, u32 maxX, u32 maxY, u32 maxZ);
    void VisitAll(u8* pBlock, u32 offset, ListFunc pFunc);
    void CollectList(u16* pList);

    void VisitColumn(const RPGolVec2& rPos);
    void VisitColumn(u8* pBlock, u32 offset, u32 shift, u32 x, u32 z);
    void CollectColumnList(u16* pList);

protected:
    RPGolKclHeader mKcl;         // at 0x4
    RPGolVec3 mPos;              // at 0x40, sphere of the walk
    RPGolVec2 mColumnPos;        // at 0x4C, column of the walk
    f32 mRadius;                 // at 0x54, for the sphere and the column
    u16* mpList;                 // at 0x58, current prism of the walk, or NULL
    int mPrismNum;               // at 0x5C
    RPGolKclOutline* mpOutlines; // at 0x60, by prism number, the first unused
    RPGolKclPrism* mpCupPrism;   // at 0x64, prism with the hole, or NULL
    RPGolVec3 mCupPos;           // at 0x68, center of the opening
    f32 mCupRadius;              // at 0x74
    f32 mCupDepth;               // at 0x78
    u16 mBuffer[LIST_MAX];       // at 0x7C, collected prisms, ends with 0
    u16* mpBufferEnd;            // at 0x27C
    u16* mpBufferList;           // at 0x280, one entry before the buffer
    EListType mListType;         // at 0x284, never read
    RPGolVec3 mSearchPos;        // at 0x288, sphere of CollectSphere
    RPGolVec2 mSearchColumn;     // at 0x294, column of StartColumn
    f32 mSearchRadius;           // at 0x29C, for both
    u32 mSearchMask;             // at 0x2A0, attributes for CollectSphere
};

//! @}

#endif
