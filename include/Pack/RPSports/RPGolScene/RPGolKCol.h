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
 * @brief One prism of the course collision
 */
struct RPGolKclPrism {
    f32 height;    // at 0x0
    u16 posIndex;  // at 0x4
    u16 faceIndex; // at 0x6
    u16 edge0;     // at 0x8
    u16 edge1;     // at 0xA
    u16 edge2;     // at 0xC
    u16 attribute; // at 0xE
};

/**
 * @brief Header of the course collision
 *
 * @details In the file the first four members are offsets from the start of the
 * header. RPGolKCol::Init turns them into pointers.
 */
struct RPGolKclHeader {
    RPGolVec3* pPositions;  // at 0x0
    RPGolVec3* pNormals;    // at 0x4
    RPGolKclPrism* pPrisms; // at 0x8
    u8* pBlocks;            // at 0xC
    f32 thickness;          // at 0x10
    RPGolVec3 areaMin;      // at 0x14
    u32 maskX;              // at 0x20
    u32 maskY;              // at 0x24
    u32 maskZ;              // at 0x28
    u32 blockShift;         // at 0x2C
    u32 yShift;             // at 0x30
    u32 zShift;             // at 0x34
    f32 sphereRadius;       // at 0x38
};

/**
 * @brief Outline of one prism on the ground, seen from above
 */
struct RPGolKclOutline {
    RPGolKclOutline() {}
    ~RPGolKclOutline() {}

    f32 height;      // at 0x0
    RPGolVec2 edge0; // at 0x4
    RPGolVec2 edge1; // at 0xC
    RPGolVec2 edge2; // at 0x14
};

/**
 * @brief Finds the collision prisms near a point
 *
 * @details A search first collects the prisms near a point into a list. The
 * caller then walks this list and tests one prism at a time.
 */
class RPGolKCol : public RPGolDebugObject {
public:
    enum { LIST_MAX = 256 };

    enum EListType {
        EListType_Sphere,
        EListType_Column,
    };

    //! Function that receives the prism list of an octree block
    typedef void (RPGolKCol::*ListFunc)(const u16* pList);

public:
    virtual ~RPGolKCol() {} // at 0x8

    /**
     * @brief Uses a new collision file
     */
    void Init(const RPGolKclHeader* pFile);

    /**
     * @brief Gets the attribute of the next prism of the list
     *
     * @return Attribute, or zero at the end of the list
     */
    u16 NextAttribute();

    /**
     * @brief Tests a sphere against the rest of the list
     *
     * @param collect Whether the test only collects prisms: it skips those that
     * are already in the buffer, and accepts a deeper contact
     * @param attrMask Attributes to test
     * @param testCup Whether to test the hole in the green
     */
    BOOL TestSphere(const RPGolVec3& rPos, BOOL collect, u32 attrMask,
                    f32* pDepth, RPGolVec3* pNormal, u16* pAttr, BOOL testCup,
                    f32 radius);

    /**
     * @brief Makes a hole in the current prism
     */
    void SetCup(const RPGolVec3& rPos, f32 radius, f32 depth);
    void ClearCup();

    /**
     * @brief Tests a sphere against the hole in the green
     */
    BOOL TestCup(const RPGolVec3& rPos, f32* pDepth, RPGolVec3* pNormal,
                 u16* pAttr, f32 radius);

    /**
     * @brief Starts a walk over the prisms of the block that holds a point
     */
    void StartBlock(const RPGolVec3& rPos, f32 radius);
    /**
     * @brief Collects the prisms near a sphere
     */
    // NOTE: The third parameter is not used
    void CollectSphere(const RPGolVec3& rPos, u32 attrMask, BOOL,
                       f32 radius);
    /**
     * @brief Starts a walk over the collected prisms
     */
    void Start(const RPGolVec3& rPos, f32 radius);

    /**
     * @brief Finds the next prism of the walk that the sphere touches
     */
    BOOL Next(f32* pDepth, RPGolVec3* pNormal, u16* pAttr, BOOL testCup);
    /**
     * @brief Finds the prism that the sphere touches the deepest
     */
    BOOL FindDeepest(f32* pDepth, RPGolVec3* pNormal, u16* pAttr);

    /**
     * @brief Turns a point around another until it touches the ground
     */
    BOOL FindSlope(const RPGolVec3& rPos, const RPGolVec2& rDir, u32 attrMask,
                   RPGolVec3* pPos, RPGolVec3* pNormal, u16* pAttr,
                   f32* pAngle, f32 dist, f32 maxAngle, f32 minAngle,
                   f32 radius);

    /**
     * @brief Collects the prisms above and below a point, and starts a walk
     */
    void StartColumn(const RPGolVec2& rPos, f32 radius);
    /**
     * @brief Goes to the next prism of the walk
     */
    BOOL NextColumn();

    void fn_802A4194();
    /**
     * @brief Tests whether the point is inside the outline of the prism
     */
    BOOL IsInside(f32 margin) const;
    /**
     * @brief Gets the point on the plane of the prism
     */
    RPGolVec3 GetGroundPos() const;
    const RPGolVec3& GetNormal() const;
    u16 GetAttribute() const;

    /**
     * @brief Finds the highest ground at a point
     *
     * @param[out] pAttrMask Attributes of all prisms at the point
     */
    BOOL FindGround(const RPGolVec2& rPos, RPGolVec3* pPos, RPGolVec3* pNormal,
                    u16* pAttr, u32* pAttrMask);

private:
    static RPGolVec3 GetCorner(const RPGolVec3& rVertex, const RPGolVec3& rFace,
                               const RPGolVec3& rEdge2, const RPGolVec3& rEdge,
                               f32 height);
    static RPGolVec3 GetPlanePos(const RPGolVec2& rPos,
                                 const RPGolVec3& rVertex,
                                 const RPGolVec3& rNormal);

    void MakeOutline(const RPGolKclPrism* pPrism, RPGolKclOutline* pOutline);

    const u16* FindBlock(const RPGolVec3& rPos) const;
    void VisitSphere(const RPGolVec3& rPos, ListFunc pFunc, f32 radius);
    void VisitBox(const u8* pBlock, u32 offset, ListFunc pFunc, u32 minX,
                  u32 minY, u32 minZ, u32 maxX, u32 maxY, u32 maxZ);
    void VisitAll(const u8* pBlock, u32 offset, ListFunc pFunc);
    void CollectList(const u16* pList);

    void VisitColumn(const RPGolVec2& rPos);
    void VisitColumn(const u8* pBlock, u32 offset, u32 shift, u32 x, u32 z);
    void CollectColumnList(const u16* pList);

protected:
    RPGolKclHeader mKcl;            // at 0x4
    RPGolVec3 mPos;                 // at 0x40, sphere of the walk
    RPGolVec2 mColumnPos;           // at 0x4C, column of the walk
    f32 mRadius;                    // at 0x54
    const u16* mpList;              // at 0x58
    int mPrismNum;                  // at 0x5C
    RPGolKclOutline* mpOutlines;    // at 0x60
    const RPGolKclPrism* mpCupPrism; // at 0x64
    RPGolVec3 mCupPos;              // at 0x68
    f32 mCupRadius;                 // at 0x74
    f32 mCupDepth;                  // at 0x78
    u16 mBuffer[LIST_MAX];          // at 0x7C
    u16* mpBufferEnd;               // at 0x27C
    const u16* mpBufferList;        // at 0x280, one entry before the buffer
    EListType mListType;            // at 0x284
    RPGolVec3 mSearchPos;           // at 0x288
    RPGolVec2 mSearchColumn;        // at 0x294
    f32 mSearchRadius;              // at 0x29C
    u32 mSearchMask;                // at 0x2A0
};

//! @}

#endif
