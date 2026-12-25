#include <Pack/RPSports/RPGolScene/RPGolKCol.h>

#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <egg/gfx/eggColor.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

extern "C" {

// Limits a value to a range (RPGolTree.cpp)
f32 RPGolTreeClamp(f32 x, f32 min, f32 max);
}

//! Most steps that FindSlope takes, both passes together
static const int SLOPE_STEP_MAX = 64;

//! Color of the prisms in a debug display (guess), nothing uses it
static EGG::Color sPrismColor(0xFF, 0xFF, 0xFF, 0xEE);

/**
 * @brief Uses a new collision file, and makes the outlines of its prisms
 *
 * @param pFile File in memory. The prisms stay there, only the header is copied
 */
void RPGolKCol::Init(RPGolKclHeader* pFile) {
    mKcl = *pFile;

    mKcl.pPositions = reinterpret_cast<RPGolVec3*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(mKcl.pPositions));
    mKcl.pNormals = reinterpret_cast<RPGolVec3*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(mKcl.pNormals));
    mKcl.pPrisms = reinterpret_cast<RPGolKclPrism*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(mKcl.pPrisms));
    mKcl.pBlocks = reinterpret_cast<u8*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(mKcl.pBlocks));

    mPos.Set(0.0f, 0.0f, 0.0f);
    mRadius = 0.0f;
    mpList = NULL;
    mpBufferList = mBuffer - 1;

    // The blocks come right after the prisms, which gives the number of prisms
    mPrismNum = (reinterpret_cast<u32>(mKcl.pBlocks) -
                 reinterpret_cast<u32>(mKcl.pPrisms)) /
                    sizeof(RPGolKclPrism) -
                1;
    mpOutlines = new RPGolKclOutline[mPrismNum + 1];
    for (int i = 1; i <= mPrismNum; i++) {
        MakeOutline(&mKcl.pPrisms[i], &mpOutlines[i]);
    }

    mpCupPrism = NULL;
}

/**
 * @brief Makes the outline of a prism, seen from above
 * @details The new edge normals point outwards when the prism faces up.
 */
void RPGolKCol::MakeOutline(RPGolKclPrism* pPrism,
                            RPGolKclOutline* pOutline) {
    const RPGolVec3& rFace = mKcl.pNormals[pPrism->faceIndex];
    const RPGolVec3& rEdge0 = mKcl.pNormals[pPrism->edge0];
    const RPGolVec3& rEdge1 = mKcl.pNormals[pPrism->edge1];
    const RPGolVec3& rEdge2 = mKcl.pNormals[pPrism->edge2];
    const RPGolVec3& rVertex = mKcl.pPositions[pPrism->posIndex];

    RPGolVec3 end0 = GetCorner(rVertex, rFace, rEdge2, rEdge0, pPrism->height);
    RPGolVec3 end1 = GetCorner(rVertex, rFace, rEdge2, rEdge1, pPrism->height);
    end1.y = end0.y = rVertex.y;

    // Directions of the three edges, turned by 90 degrees to get their normals
    pOutline->edge0.Set(end0.x - rVertex.x, end0.z - rVertex.z);
    pOutline->edge1.Set(end1.x - rVertex.x, end1.z - rVertex.z);
    pOutline->edge2.Set(end1.x - end0.x, end1.z - end0.z);
    f32 tmp;
    tmp = pOutline->edge0.x;
    pOutline->edge0.x = pOutline->edge0.y;
    pOutline->edge0.y = -tmp;
    tmp = pOutline->edge1.x;
    pOutline->edge1.x = -pOutline->edge1.y;
    pOutline->edge1.y = tmp;
    tmp = pOutline->edge2.x;
    pOutline->edge2.x = pOutline->edge2.y;
    pOutline->edge2.y = -tmp;

    RPGolMath::Normalize(&pOutline->edge0);
    RPGolMath::Normalize(&pOutline->edge1);
    RPGolMath::Normalize(&pOutline->edge2);

    pOutline->height = pOutline->edge2.x * (end0.x - rVertex.x) +
                       pOutline->edge2.y * (end0.z - rVertex.z);
}

/**
 * @brief Finds the prism list of the octree block that holds a point
 *
 * @return Prism list, or NULL if the point is outside the collision area
 */
u16* RPGolKCol::FindBlock(const RPGolVec3& rPos) {
    u32 x = static_cast<s32>(rPos.x - mKcl.areaMin.x);
    if (x & mKcl.maskX) {
        return NULL;
    }

    u32 y = static_cast<s32>(rPos.y - mKcl.areaMin.y);
    if (y & mKcl.maskY) {
        return NULL;
    }

    u32 z = static_cast<s32>(rPos.z - mKcl.areaMin.z);
    if (z & mKcl.maskZ) {
        return NULL;
    }

    u32 shift = mKcl.blockShift;
    u8* pBlock = mKcl.pBlocks;
    u32 offset = ((z >> shift) << mKcl.zShift | (y >> shift) << mKcl.yShift |
                  x >> shift) *
                 4;

    // Go down the octree. At each level the next lower bit of the position
    // picks one of the eight blocks
    s32 next;
    for (;;) {
        next = *reinterpret_cast<s32*>(pBlock + offset);
        if (next & 0x80000000) {
            break;
        }

        shift--;
        pBlock += next;
        offset = (((z >> shift) & 1) << 2 | ((y >> shift) & 1) << 1 |
                  ((x >> shift) & 1)) *
                 4;
    }

    return reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF));
}

/**
 * @brief Calls a function for each prism list near a sphere
 * @details It visits the blocks that touch the cube around the sphere.
 *
 * @param pFunc Function that receives the lists
 */
void RPGolKCol::VisitSphere(const RPGolVec3& rPos, ListFunc pFunc,
                            f32 radius) {
    int minX = static_cast<int>(rPos.x - radius - mKcl.areaMin.x);
    int minY = static_cast<int>(rPos.y - radius - mKcl.areaMin.y);
    int minZ = static_cast<int>(rPos.z - radius - mKcl.areaMin.z);
    if (minX < 0) {
        minX = 0;
    }
    if (minY < 0) {
        minY = 0;
    }
    if (minZ < 0) {
        minZ = 0;
    }

    int maxX = static_cast<int>(rPos.x + radius - mKcl.areaMin.x);
    int maxY = static_cast<int>(rPos.y + radius - mKcl.areaMin.y);
    int maxZ = static_cast<int>(rPos.z + radius - mKcl.areaMin.z);
    if (maxX > static_cast<int>(~mKcl.maskX)) {
        maxX = ~mKcl.maskX;
    }
    if (maxY > static_cast<int>(~mKcl.maskY)) {
        maxY = ~mKcl.maskY;
    }
    if (maxZ > static_cast<int>(~mKcl.maskZ)) {
        maxZ = ~mKcl.maskZ;
    }

    if (minX >= maxX || minY >= maxY || minZ >= maxZ) {
        return;
    }

    u32 shift = mKcl.blockShift;
    u8* pBlocks = mKcl.pBlocks;

    u32 firstX = static_cast<u32>(minX) >> shift;
    u32 firstY = static_cast<u32>(minY) >> shift;
    u32 lastX = static_cast<u32>(maxX) >> shift;
    u32 lastY = static_cast<u32>(maxY) >> shift;
    u32 firstZ = static_cast<u32>(minZ) >> shift;
    u32 lastZ = static_cast<u32>(maxZ) >> shift;

    // Move the position inside the root block to the top, below bit 31.
    // VisitBox reads one bit of it per level
    u32 fracShift = 31 - shift;
    minX <<= fracShift;
    minY <<= fracShift;
    minZ <<= fracShift;
    maxX <<= fracShift;
    maxY <<= fracShift;
    maxZ <<= fracShift;

    for (u32 x = firstX; x <= lastX; x++) {
        for (u32 y = firstY; y <= lastY; y++) {
            for (u32 z = firstZ; z <= lastZ; z++) {
                u32 offset = (z << mKcl.zShift | y << mKcl.yShift | x) * 4;
                VisitBox(pBlocks, offset, pFunc,
                         x == firstX ? minX : 0, y == firstY ? minY : 0,
                         z == firstZ ? minZ : 0, x == lastX ? maxX : -1,
                         y == lastY ? maxY : -1, z == lastZ ? maxZ : -1);
            }
        }
    }
}

/**
 * @brief Calls a function for the prism lists of a block that touch a box
 * @details The box is relative to the block, on each axis from the minimum to
 * the maximum. Bit 30 of a limit tells which half of the block it lies in, and
 * the lower bits give the place in that half. Bit 31 is left over from the
 * level above.
 *
 * @param pBlock Node of the octree
 * @param offset Offset of the entry in the node
 * @param pFunc Function that receives the lists
 * @param minX Start of the box: 0 for the start of the block, 0xFFFFFFFF if the
 * box starts behind the block
 * @param maxX End of the box: 0xFFFFFFFF for the end of the block, 0 if the box
 * ends before the block or right at its start
 */
void RPGolKCol::VisitBox(u8* pBlock, u32 offset, ListFunc pFunc,
                         u32 minX, u32 minY, u32 minZ, u32 maxX, u32 maxY,
                         u32 maxZ) {
    // The box covers the whole block
    if ((minX | minY | minZ) == 0 && (maxX & maxY & maxZ) == 0xFFFFFFFF) {
        VisitAll(pBlock, offset, pFunc);
        return;
    }

    // The box misses the block
    if (minX == 0xFFFFFFFF || minY == 0xFFFFFFFF || minZ == 0xFFFFFFFF ||
        maxX == 0 || maxY == 0 || maxZ == 0) {
        return;
    }

    s32 next = *reinterpret_cast<s32*>(pBlock + offset);
    if (next & 0x80000000) {
        (this->*pFunc)(
            reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF)));
        return;
    }

    pBlock += next;
    minX <<= 1;
    minY <<= 1;
    minZ <<= 1;
    maxX <<= 1;
    maxY <<= 1;
    maxZ <<= 1;

    // Limits of the box in the low and in the high half of the block
    u32 lowMinX = minX & 0x80000000 ? 0xFFFFFFFF : minX;
    u32 highMinX = minX & 0x80000000 ? minX : 0;
    u32 lowMinY = minY & 0x80000000 ? 0xFFFFFFFF : minY;
    u32 highMinY = minY & 0x80000000 ? minY : 0;
    u32 lowMinZ = minZ & 0x80000000 ? 0xFFFFFFFF : minZ;
    u32 highMinZ = minZ & 0x80000000 ? minZ : 0;
    u32 highMaxX = maxX & 0x80000000 ? maxX : 0;
    u32 lowMaxX = maxX & 0x80000000 ? 0xFFFFFFFF : maxX;
    u32 highMaxY = maxY & 0x80000000 ? maxY : 0;
    u32 lowMaxY = maxY & 0x80000000 ? 0xFFFFFFFF : maxY;
    u32 highMaxZ = maxZ & 0x80000000 ? maxZ : 0;
    u32 lowMaxZ = maxZ & 0x80000000 ? 0xFFFFFFFF : maxZ;

    // X is bit 0 of the entry number, Y is bit 1 and Z is bit 2
    VisitBox(pBlock, 0 * 4, pFunc, lowMinX, lowMinY, lowMinZ, lowMaxX, lowMaxY,
             lowMaxZ);
    VisitBox(pBlock, 1 * 4, pFunc, highMinX, lowMinY, lowMinZ, highMaxX,
             lowMaxY, lowMaxZ);
    VisitBox(pBlock, 2 * 4, pFunc, lowMinX, highMinY, lowMinZ, lowMaxX,
             highMaxY, lowMaxZ);
    VisitBox(pBlock, 3 * 4, pFunc, highMinX, highMinY, lowMinZ, highMaxX,
             highMaxY, lowMaxZ);
    VisitBox(pBlock, 4 * 4, pFunc, lowMinX, lowMinY, highMinZ, lowMaxX, lowMaxY,
             highMaxZ);
    VisitBox(pBlock, 5 * 4, pFunc, highMinX, lowMinY, highMinZ, highMaxX,
             lowMaxY, highMaxZ);
    VisitBox(pBlock, 6 * 4, pFunc, lowMinX, highMinY, highMinZ, lowMaxX,
             highMaxY, highMaxZ);
    VisitBox(pBlock, 7 * 4, pFunc, highMinX, highMinY, highMinZ, highMaxX,
             highMaxY, highMaxZ);
}

/**
 * @brief Calls a function for each prism list of a block
 *
 * @param pBlock Node of the octree
 * @param offset Offset of the entry in the node
 * @param pFunc Function that receives the lists
 */
void RPGolKCol::VisitAll(u8* pBlock, u32 offset, ListFunc pFunc) {
    s32 next = *reinterpret_cast<s32*>(pBlock + offset);
    if (next & 0x80000000) {
        (this->*pFunc)(
            reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF)));
        return;
    }

    pBlock += next;
    for (u32 i = 0; i < 8 * 4; i += 4) {
        VisitAll(pBlock, i, pFunc);
    }
}

/**
 * @brief Goes to the next prism of the walk and gets its attribute
 * @details It does not test whether the sphere touches the prism.
 *
 * @return Attribute, or zero at the end of the list. A prism without an
 * attribute gives zero too
 */
u16 RPGolKCol::NextAttribute() {
    if (mpList == NULL) {
        return 0;
    }

    while (*++mpList != 0) {
        return mKcl.pPrisms[*mpList].attribute;
    }

    mpList = NULL;
    return 0;
}

static inline f32 Sq(f32 x) {
    return x * x;
}

/**
 * @brief Gets the squared length of a sum of two scaled vectors
 */
static inline f32 SumLenSq(const RPGolVec3& rA, f32 a, const RPGolVec3& rB,
                           f32 b) {
    RPGolVec3 sum = rA * a + rB * b;
    return sum.LenSq();
}

static inline f32 SumLenSq(const RPGolVec2& rA, f32 a, const RPGolVec2& rB,
                           f32 b) {
    RPGolVec2 sum = rA * a + rB * b;
    return sum.LenSq();
}

/**
 * @brief Gets the squared distance of a point to the corner between two edges
 * @details Measured in the plane of the two normals.
 *
 * @param rA Normal of the first edge
 * @param rB Normal of the second edge
 * @param dot Dot product of the normals
 * @param distB Distance to the second edge
 * @param distA Distance to the first edge
 */
static inline f32 CornerLenSq(const RPGolVec3& rA, const RPGolVec3& rB,
                              f32 dot, f32 distB, f32 distA) {
    f32 t = (dot * distB - distA) / (dot * dot - 1.0f);
    return SumLenSq(rA, t, rB, distB - t * dot);
}

static inline f32 CornerLenSq(const RPGolVec2& rA, const RPGolVec2& rB,
                              f32 dot, f32 distB, f32 distA) {
    f32 t = (dot * distB - distA) / (dot * dot - 1.0f);
    return SumLenSq(rA, t, rB, distB - t * dot);
}

/**
 * @brief Goes to the next prism of the list that a sphere touches
 * @details Where the center of the sphere is beside the triangle, the nearest
 * edge or corner counts. The normal is still the one of the triangle.
 *
 * With collect set, the test is less strict: it accepts a sphere that is deeper
 * below the triangle, and it does not leave a contact at the side to the prism
 * next to it. It also skips the prisms that are in the buffer already, and has
 * no output other than the current prism.
 *
 * @param rPos Center of the sphere
 * @param radius Radius of the sphere
 * @param collect Whether the test only collects prisms for the buffer
 * @param attrMask Attributes to test, one bit each
 * @param[out] pDepth How far the sphere is in the prism, along the normal, or
 * NULL
 * @param[out] pNormal Normal of the contact, or NULL
 * @param[out] pAttr Attribute of the contact, or NULL
 * @param testCup Whether to test the hole in the green
 * @return Whether there is such a prism. If not, the walk is over
 */
BOOL RPGolKCol::TestSphere(const RPGolVec3& rPos, f32 radius, BOOL collect,
                           u32 attrMask, f32* pDepth, RPGolVec3* pNormal,
                           u16* pAttr, BOOL testCup) {
    BOOL exact = !collect;
    BOOL skipKnown = FALSE;
    if (collect && mpBufferEnd != mBuffer) {
        skipKnown = TRUE;
    }

    const RPGolVec3* pNormals = mKcl.pNormals;
    if (mpList == NULL) {
        return FALSE;
    }

    while (*++mpList != 0) {
        if (skipKnown) {
            u16* pIt = mpBufferEnd;
            while (--pIt >= mBuffer) {
                if (*mpList == *pIt) {
                    break;
                }
            }
            if (pIt >= mBuffer) {
                continue;
            }
        }

        RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
        RPGolVec3 diff = rPos - mKcl.pPositions[pPrism->posIndex];

        // Distances of the center to the edges, positive outside the triangle
        const RPGolVec3& rEdge0 = pNormals[pPrism->edge0];
        f32 dist0 = RPGolUtlVec::Dot(diff, rEdge0);
        if (dist0 >= radius) {
            continue;
        }

        const RPGolVec3& rEdge1 = pNormals[pPrism->edge1];
        f32 dist1 = RPGolUtlVec::Dot(diff, rEdge1);
        if (dist1 >= radius) {
            continue;
        }

        const RPGolVec3& rEdge2 = pNormals[pPrism->edge2];
        f32 dist2 = RPGolUtlVec::Dot(diff, rEdge2) - pPrism->height;
        if (dist2 >= radius) {
            continue;
        }

        // Height of the center above the plane of the triangle. The sphere must
        // reach the plane, but its lowest point must not be below the prism
        RPGolVec3 normal = pNormals[pPrism->faceIndex];
        f32 dist = RPGolUtlVec::Dot(diff, normal);
        f32 depth = radius - dist;
        if (depth <= 0.0f) {
            continue;
        }
        if (mKcl.thickness <= depth) {
            if (exact || mKcl.thickness + 2.0f * radius <= depth) {
                continue;
            }
        }

        u16 attr = pPrism->attribute;
        if (!(1 << attr & attrMask)) {
            continue;
        }

        // Look at the edge that the center is the farthest outside of. If the
        // nearest point of that edge is past its end, the corner counts instead
        f32 dot;
        f32 reachSq;
        f32 radiusSq = radius * radius;

        if (dist0 > dist1) {
            if (!(dist0 > dist2)) {
                goto max2;
            }
            goto max0;
        } else {
            if (!(dist1 > dist2)) {
                goto max2;
            }
            goto max1;
        }

    max0:
        if (dist0 <= 0.0f) {
            goto inside;
        }
        if (dist1 > dist2) {
            dot = RPGolUtlVec::Dot(rEdge0, rEdge1);
            if (!(dot * dist0 > dist1)) {
                goto corner01;
            }
            goto edge0;
        } else {
            dot = RPGolUtlVec::Dot(rEdge0, rEdge2);
            if (!(dot * dist0 > dist2)) {
                goto corner20;
            }
            goto edge0;
        }

    max1:
        if (dist1 <= 0.0f) {
            goto inside;
        }
        if (dist2 > dist0) {
            dot = RPGolUtlVec::Dot(rEdge1, rEdge2);
            if (!(dot * dist1 > dist2)) {
                goto corner12;
            }
            goto edge1;
        } else {
            dot = RPGolUtlVec::Dot(rEdge1, rEdge0);
            if (!(dot * dist1 > dist0)) {
                goto corner01;
            }
            goto edge1;
        }

    max2:
        if (dist2 <= 0.0f) {
            goto inside;
        }
        if (dist0 > dist1) {
            dot = RPGolUtlVec::Dot(rEdge2, rEdge0);
            if (!(dot * dist2 > dist0)) {
                goto corner20;
            }
            goto edge2;
        } else {
            dot = RPGolUtlVec::Dot(rEdge2, rEdge1);
            if (!(dot * dist2 > dist1)) {
                goto corner12;
            }
            goto edge2;
        }

        // An edge: skip it if the center is farther beside the triangle than
        // above it, unless the test only collects
    edge0:
        if (dist0 > dist && exact) {
            continue;
        }
        reachSq = radiusSq - dist0 * dist0;
        goto calc;

    edge1:
        if (dist1 > dist && exact) {
            continue;
        }
        reachSq = radiusSq - dist1 * dist1;
        goto calc;

    edge2:
        if (dist2 > dist && exact) {
            continue;
        }
        reachSq = radiusSq - dist2 * dist2;
        goto calc;

    {
        f32 lenSq;

    corner01:
        // A corner: the same with the distance to the corner
        lenSq = CornerLenSq(rEdge0, rEdge1, dot, dist1, dist0);
        goto corner;

    corner12:
        lenSq = CornerLenSq(rEdge1, rEdge2, dot, dist2, dist1);
        goto corner;

    corner20:
        lenSq = CornerLenSq(rEdge2, rEdge0, dot, dist0, dist2);

    corner:
        if (lenSq < 0.0f) {
            continue;
        }
        if (lenSq > dist * dist && exact) {
            continue;
        }
        reachSq = radiusSq - lenSq;
        if (reachSq <= 0.0f) {
            continue;
        }
    }

        // The root of reachSq is how far the sphere reaches down at the edge or
        // the corner
    calc:
        if (reachSq < dist * dist) {
            continue;
        }
        depth = nw4r::math::FSqrt(reachSq) - dist;
        goto hit;

        // The center is above or below the triangle
    inside:
        if (testCup && mpCupPrism == pPrism) {
            if (!TestCup(rPos, &depth, &normal, &attr, radius)) {
                continue;
            }
        }

    hit:
        if (exact) {
            if (pDepth != NULL) {
                *pDepth = depth;
            }
            if (pNormal != NULL) {
                *pNormal = normal;
            }
            if (pAttr != NULL) {
                *pAttr = attr;
            }
        }

        return TRUE;
    }

    mpList = NULL;
    return FALSE;
}

/**
 * @brief Makes a hole in the current prism
 *
 * @param rPos Center of the opening
 * @param radius Radius of the hole
 * @param depth Distance from the opening to the bottom
 */
void RPGolKCol::SetCup(const RPGolVec3& rPos, f32 radius, f32 depth) {
    mpCupPrism = &mKcl.pPrisms[*mpList];
    mCupPos = rPos;
    mCupRadius = radius;
    mCupDepth = depth;
}

void RPGolKCol::ClearCup() {
    mpCupPrism = NULL;
}

/**
 * @brief Moves a point along a vector
 */
static inline void Offset(RPGolVec3* pOut, const RPGolVec3& rPos,
                          const RPGolVec3& rVec, f32 scale) {
    *pOut = rPos;
    pOut->x += rVec.x * scale;
    pOut->y += rVec.y * scale;
    pOut->z += rVec.z * scale;
}

static inline BOOL IsLonger(const RPGolVec3& rVec, f32 len) {
    return rVec.LenSq() > len * len;
}

/**
 * @brief Tests a sphere against the hole in the green
 * @details The sphere touches the prism with the hole. The result depends on
 * the point of the rim that is nearest to the center of the sphere:
 * - On the green: the contact stays, but close to the rim its normal leans
 *   towards the hole, so that the ball rolls in.
 * - On the rim: the sphere is pushed away from the point of the rim.
 * - In the hole: the wall and the bottom push the sphere. The wall is vertical.
 * - Over the hole, without touching the rim, the wall or the bottom: no
 *   contact.
 *
 * @param rPos Center of the sphere
 * @param[in,out] pDepth Depth of the contact
 * @param[in,out] pNormal Normal of the contact, at first the one of the green
 * @param[in,out] pAttr Attribute of the contact
 * @param radius Radius of the sphere
 * @return Whether the sphere touches anything
 */
BOOL RPGolKCol::TestCup(const RPGolVec3& rPos, f32* pDepth, RPGolVec3* pNormal,
                        u16* pAttr, f32 radius) {
    // Horizontal direction from the center of the hole to the sphere. It is
    // turned around below, so that it points away from the wall
    RPGolVec3 wallNormal(rPos.x - mCupPos.x, 0.0f, rPos.z - mCupPos.z);

    RPGolVec3 edge;
    RPGolVec3 diff;
    RPGolVec2 edgeXZ;
    f32 distFace;
    f32 distSide;
    f32 dot;
    f32 bottom;

    if (RPGolUtlVec::Normalize(wallNormal, &wallNormal) != 0.0f) {
        // Nearest point of the rim, on the plane of the green
        Offset(&edge, mCupPos, wallNormal, mCupRadius);

        RPGolMath::GetXZ(&edgeXZ, edge);
        edge = GetPlanePos(edgeXZ, mCupPos, *pNormal);

        wallNormal.x = -wallNormal.x;
        wallNormal.y = -wallNormal.y;
        wallNormal.z = -wallNormal.z;
        diff = rPos;
        diff -= edge;

        // Distances to the green and to the wall. The second is positive when
        // the center of the sphere is in or over the hole
        distFace = RPGolUtlVec::Dot(diff, *pNormal);
        if (distFace >= radius) {
            return FALSE;
        }

        distSide = RPGolUtlVec::Dot(diff, wallNormal);
        if (!(distSide >= radius)) {
            if (distFace > distSide) {
                if (distFace <= 0.0f) {
                    goto inside;
                }
                dot = RPGolUtlVec::Dot(*pNormal, wallNormal);
                if (!(dot * distFace > distSide)) {
                    goto corner;
                }
                goto inside;
            } else {
                if (distSide <= 0.0f) {
                    goto inside;
                }
                dot = RPGolUtlVec::Dot(wallNormal, *pNormal);
                if (dot * distSide > distFace) {
                    goto side;
                }
            }

        corner:
            if (IsLonger(diff, radius)) {
                return FALSE;
            }

            *pAttr = RPGolKColManager::EAttribute_CupSide;
            *pDepth = radius - RPGolUtlVec::Normalize(diff, pNormal);
            // The center is right on the rim, so there is no direction
            if (*pDepth == radius) {
                pNormal->x = 0.0f;
                pNormal->y = 1.0f;
                pNormal->z = 0.0f;
            }

            return TRUE;

        side:
            // How far the sphere is in the bottom
            bottom = radius + (mCupPos.y - rPos.y - mCupDepth);
            if (bottom >= 0.0f) {
                RPGolVec3 push = wallNormal * (radius - distSide);
                push.y += bottom;
                *pAttr = RPGolKColManager::EAttribute_Cup;
                *pDepth = RPGolUtlVec::Normalize(push, pNormal);
                if (0.0f == *pDepth) {
                    pNormal->x = 0.0f;
                    pNormal->y = 1.0f;
                    pNormal->z = 0.0f;
                }
            } else {
                *pNormal = wallNormal;
                *pAttr = RPGolKColManager::EAttribute_CupSide;
                *pDepth = radius - distSide;
            }

            return TRUE;
        }
    }

    bottom = radius + (mCupPos.y - rPos.y - mCupDepth);
    if (bottom >= 0.0f) {
        pNormal->x = 0.0f;
        pNormal->y = 1.0f;
        pNormal->z = 0.0f;
        *pAttr = RPGolKColManager::EAttribute_Cup;
        *pDepth = bottom;
        return TRUE;
    }

    return FALSE;

inside:
    // Lean the normal towards the hole. The curve is steep: the rate is above
    // 0.1 only when the center is within about a fifth of the radius of the rim
    f32 rate = RPGolTreeClamp(
        RPGolUtlInline::MapBias(0.01f, 0.0f, 0.5f, -radius, 0.0f, distSide),
        0.0f, 0.5f);
    if (rate > 0.1f) {
        *pAttr = RPGolKColManager::EAttribute_CupSide;
    }

    pNormal->x += wallNormal.x * rate;
    pNormal->y += wallNormal.y * rate;
    pNormal->z += wallNormal.z * rate;
    RPGolUtlVec::Normalize(*pNormal, pNormal);
    return TRUE;
}

/**
 * @brief Starts a walk over the prisms of the block that holds a point
 *
 * @param rPos Center of the sphere for Next
 * @param radius Radius of the sphere for Next
 */
void RPGolKCol::StartBlock(const RPGolVec3& rPos, f32 radius) {
    mpList = FindBlock(rPos);
    mPos = rPos;
    mRadius = radius;
}

/**
 * @brief Collects the prisms that touch a sphere
 * @details Start has to follow, to walk over them.
 *
 * @param rPos Center of the sphere
 * @param attrMask Attributes to collect, one bit each
 * @param radius Radius of the sphere
 */
void RPGolKCol::CollectSphere(const RPGolVec3& rPos, u32 attrMask,
                              BOOL /* unused */, f32 radius) {
    mListType = EListType_Sphere;
    mpBufferEnd = mBuffer;
    mSearchPos = rPos;
    mSearchRadius = radius;
    mSearchMask = attrMask;

    // The list of one block is enough for a small sphere
    if (radius > mKcl.sphereRadius) {
        VisitSphere(rPos, &RPGolKCol::CollectList, radius);
    } else {
        CollectList(FindBlock(rPos));
    }

    *mpBufferEnd = 0;
}

/**
 * @brief Starts a walk over the collected prisms
 *
 * @param rPos Center of the sphere for Next
 * @param radius Radius of the sphere for Next
 */
void RPGolKCol::Start(const RPGolVec3& rPos, f32 radius) {
    mPos = rPos;
    mRadius = radius;
    mpList = mpBufferList;
}

/**
 * @brief Goes to the next prism of the walk that the sphere touches
 *
 * @param[out] pDepth How far the sphere is in the prism, or NULL
 * @param[out] pNormal Normal of the contact, or NULL
 * @param[out] pAttr Attribute of the contact, or NULL
 * @param testCup Whether to test the hole in the green
 * @return Whether there is such a prism. If not, the walk is over
 */
BOOL RPGolKCol::Next(f32* pDepth, RPGolVec3* pNormal, u16* pAttr,
                     BOOL testCup) {
    return TestSphere(mPos, mRadius, FALSE, 0xFFFFFFFF, pDepth, pNormal, pAttr,
                      testCup);
}

/**
 * @brief Puts the prisms of a list that touch the search sphere in the buffer
 * @details When the buffer is full, further prisms are lost.
 *
 * @param pList Prism list, or NULL
 */
void RPGolKCol::CollectList(u16* pList) {
    mpList = pList;

    while (TestSphere(mSearchPos, mSearchRadius, TRUE, mSearchMask, NULL, NULL,
                      NULL, FALSE)) {
        *mpBufferEnd++ = *mpList;
        if (mpBufferEnd >= mBuffer + LIST_MAX) {
            mpBufferEnd--;
            return;
        }
    }
}

/**
 * @brief Finds the prism of the walk that the sphere touches the deepest
 * @details It ignores the hole in the green, and ends the walk.
 *
 * @param[out] pDepth How far the sphere is in the prism, or NULL
 * @param[out] pNormal Normal of the prism, or NULL
 * @param[out] pAttr Attribute of the prism, or NULL
 * @return Whether the sphere touches a prism
 */
BOOL RPGolKCol::FindDeepest(f32* pDepth, RPGolVec3* pNormal, u16* pAttr) {
    f32 depth;
    RPGolVec3 normal;
    u16 attr;
    RPGolVec3 maxNormal;
    u16 maxAttr;
    f32 maxDepth = 0.0f;

    while (Next(&depth, &normal, &attr, FALSE)) {
        if (depth > maxDepth) {
            maxDepth = depth;
            maxNormal = normal;
            maxAttr = attr;
        }
    }

    if (maxDepth > 0.0f) {
        if (pDepth != NULL) {
            *pDepth = maxDepth;
        }
        if (pNormal != NULL) {
            *pNormal = maxNormal;
        }
        if (pAttr != NULL) {
            *pAttr = maxAttr;
        }
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Finds the place on the ground at a distance from a point
 * @details It turns a sphere around the point, in a vertical plane and from the
 * top down, until the sphere touches the ground. The first pass uses a larger
 * sphere and mostly larger steps, the second pass starts where the first one
 * found something. A step is at most 30 degrees. If the deepest contact is an
 * exactly vertical wall, the sphere does not count as on the ground.
 *
 * @param rPos Center of the turn
 * @param rDir Direction from the center to the place, seen from above
 * @param dist Distance from the center, at least 0.01
 * @param maxAngle First angle (radians, positive is up)
 * @param minAngle Last angle
 * @param radius Radius of the sphere
 * @param attrMask Attributes that count as ground, one bit each
 * @param[out] pPos Center of the sphere at the end, or NULL. Without ground it
 * is the place at the last angle
 * @param[out] pNormal Normal of the ground, or NULL
 * @param[out] pAttr Attribute of the ground, or NULL
 * @param[out] pAngle Angle of the place, or NULL
 * @return Whether there is ground. If not, only pPos is set
 */
BOOL RPGolKCol::FindSlope(const RPGolVec3& rPos, const RPGolVec2& rDir,
                          f32 dist, f32 maxAngle, f32 minAngle, f32 radius,
                          u32 attrMask, RPGolVec3* pPos, RPGolVec3* pNormal,
                          u16* pAttr, f32* pAngle) {
    f32 minDist;
    f32 maxStep;
    maxStep = NW4R_MATH_PI / 6.0f;
    minDist = 0.01f;
    BOOL found = FALSE;
    RPGolVec3 pos;
    f32 depth;
    RPGolVec3 normal;
    u16 attr;

    dist = dist < minDist ? minDist : dist;

    // First pass, with a larger sphere of at most 2 units
    f32 bigRadius = dist + radius;
    bigRadius = 2.0f > bigRadius ? bigRadius : 2.0f;
    f32 step = 2.0f * (bigRadius - radius) / dist;
    step = step > maxStep ? maxStep : step;

    int i = 0;
    CollectSphere(rPos, attrMask, TRUE, 0.01f + (dist + bigRadius));

    while (maxAngle >= minAngle) {
        RPGolUtlVec::Move(rPos, rDir, &pos, dist, maxAngle);
        i++;
        Start(pos, bigRadius);
        if (i > SLOPE_STEP_MAX) {
            break;
        }

        if (FindDeepest(&depth, &normal, &attr) && normal.y != 0.0f) {
            // Turn back by the depth, but at most one step
            f32 back = depth / dist;
            step = back > step ? step : back;
            maxAngle += step;
            break;
        }

        maxAngle -= step;
    }

    // Second pass, with the real sphere
    if (maxAngle >= minAngle) {
        step = radius / dist;
        step = step > maxStep ? maxStep : step;

        while (maxAngle >= minAngle) {
            RPGolUtlVec::Move(rPos, rDir, &pos, dist, maxAngle);
            i++;
            Start(pos, radius);
            if (i > SLOPE_STEP_MAX) {
                break;
            }

            if (FindDeepest(&depth, &normal, &attr) && normal.y != 0.0f) {
                f32 back = depth / dist;
                maxAngle += back > step ? step : back;
                found = TRUE;
                break;
            }

            maxAngle -= step;
        }
    }

    if (found) {
        if (pPos != NULL) {
            RPGolUtlVec::Move(rPos, rDir, pPos, dist, maxAngle);
        }
        if (pNormal != NULL) {
            *pNormal = normal;
        }
        if (pAttr != NULL) {
            *pAttr = attr;
        }
        if (pAngle != NULL) {
            *pAngle = maxAngle;
        }
        return TRUE;
    }

    if (pPos != NULL) {
        RPGolUtlVec::Move(rPos, rDir, pPos, dist, minAngle);
    }

    return FALSE;
}

/**
 * @brief Collects the prisms above and below a point, and starts a walk
 * @details This is for prisms that face up, see MakeOutline.
 *
 * @param rPos Point, seen from above
 * @param radius Largest distance of the point from the outline of a prism
 */
void RPGolKCol::StartColumn(const RPGolVec2& rPos, f32 radius) {
    mListType = EListType_Column;
    mpBufferEnd = mBuffer;
    mSearchColumn = rPos;
    mSearchRadius = radius;
    VisitColumn(rPos);
    *mpBufferEnd = 0;

    mColumnPos = rPos;
    mRadius = radius;
    mpList = mpBufferList;
}

/**
 * @brief Collects the prisms of the root blocks above and below a point
 */
void RPGolKCol::VisitColumn(const RPGolVec2& rPos) {
    u32 x = static_cast<s32>(rPos.x - mKcl.areaMin.x);
    if (x & mKcl.maskX) {
        return;
    }

    u32 z = static_cast<s32>(rPos.y - mKcl.areaMin.z);
    if (z & mKcl.maskZ) {
        return;
    }

    u8* pBlocks = mKcl.pBlocks;
    u32 shift = mKcl.blockShift;
    u32 blockX = x >> shift;
    u32 blockZ = z >> shift;
    u32 lastY = ~mKcl.maskY >> shift;

    for (u32 y = 0; y <= lastY; y++) {
        u32 offset =
            (blockZ << mKcl.zShift | y << mKcl.yShift | blockX) * 4;
        VisitColumn(pBlocks, offset, shift, x, z);
    }
}

/**
 * @brief Collects the prisms of a block above and below a point
 *
 * @param pBlock Node of the octree
 * @param offset Offset of the entry in the node
 * @param shift Log2 of the size of the block
 * @param x X position in the collision area
 * @param z Z position in the collision area
 */
void RPGolKCol::VisitColumn(u8* pBlock, u32 offset, u32 shift, u32 x, u32 z) {
    // MATCH: The copy of `shift` has to be a local that is declared before
    // `next`. Otherwise the saved registers change in one of the inlined copies
    // of this function.
    u32 childShift = shift;
    u32 next =
        *reinterpret_cast<s32*>(reinterpret_cast<u32>(pBlock) + offset);
    if (next & 0x80000000) {
        CollectColumnList(
            reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF)));
        return;
    }

    pBlock += next;
    childShift--;
    // The lower and the upper block at this place
    next = (((z >> childShift) & 1) << 2 | ((x >> childShift) & 1)) * 4;
    VisitColumn(pBlock, next, childShift, x, z);
    VisitColumn(pBlock, next + 2 * 4, childShift, x, z);
}

/**
 * @brief Puts the prisms of a list above and below a point in the buffer
 * @details The same test as in TestSphere, but on the XZ plane. When the buffer
 * is full, further prisms are lost.
 */
void RPGolKCol::CollectColumnList(u16* pList) {
    f32 radius = mSearchRadius;
    f32 radiusSq = Sq(radius);
    const RPGolVec2& rPos = mSearchColumn;

    while (*++pList != 0) {
        RPGolKclPrism* pPrism = &mKcl.pPrisms[*pList];
        const RPGolKclOutline* pOutline = &mpOutlines[*pList];
        RPGolVec2 edge0;
        RPGolVec2 edge1;
        RPGolVec2 edge2;
        edge0 = pOutline->edge0;
        edge1 = pOutline->edge1;
        edge2 = pOutline->edge2;

        RPGolVec2 diff;
        RPGolMath::SubXZ(&diff, mKcl.pPositions[pPrism->posIndex], rPos);

        // Distances of the point to the edges, positive outside the outline
        f32 dist0 = diff.Dot(edge0);
        if (dist0 >= radius) {
            continue;
        }
        f32 dist1 = diff.Dot(edge1);
        if (dist1 >= radius) {
            continue;
        }
        f32 dist2 = diff.Dot(edge2) - pOutline->height;
        if (dist2 >= radius) {
            continue;
        }

        // Look at the edge that the point is the farthest outside of. The
        // distance to it is short enough, only a corner needs one more test
        f32 dot;

        if (dist0 > dist1) {
            if (!(dist0 > dist2)) {
                goto max2;
            }
            goto max0;
        } else {
            if (!(dist1 > dist2)) {
                goto max2;
            }
            goto max1;
        }

    max0:
        if (dist0 <= 0.0f) {
            goto add;
        }
        if (dist1 > dist2) {
            dot = edge0.Dot(edge1);
            if (!(dot * dist0 > dist1)) {
                goto corner01;
            }
            goto add;
        } else {
            dot = edge0.Dot(edge2);
            if (!(dot * dist0 > dist2)) {
                goto corner20;
            }
            goto add;
        }

    max1:
        if (dist1 <= 0.0f) {
            goto add;
        }
        if (dist2 > dist0) {
            dot = edge1.Dot(edge2);
            if (!(dot * dist1 > dist2)) {
                goto corner12;
            }
            goto add;
        } else {
            dot = edge1.Dot(edge0);
            if (!(dot * dist1 > dist0)) {
                goto corner01;
            }
            goto add;
        }

    max2:
        if (dist2 <= 0.0f) {
            goto add;
        }
        if (dist0 > dist1) {
            dot = edge2.Dot(edge0);
            if (!(dot * dist2 > dist0)) {
                goto corner20;
            }
            goto add;
        } else {
            dot = edge2.Dot(edge1);
            if (!(dot * dist2 > dist1)) {
                goto corner12;
            }
            goto add;
        }

    {
        f32 lenSq;

    corner01:
        if (radiusSq <= diff.LenSq()) {
            continue;
        }
        goto add;

    corner12:
        lenSq = CornerLenSq(edge1, edge2, dot, dist2, dist1);
        if (radiusSq <= lenSq) {
            continue;
        }
        goto add;

    corner20:
        lenSq = CornerLenSq(edge2, edge0, dot, dist0, dist2);
        if (radiusSq <= lenSq) {
            continue;
        }
    }

        // The prism can be in the lists of several blocks. Add it only once
    add:
        u16* pIt = mpBufferEnd;
        while (--pIt >= mBuffer) {
            if (*pList == *pIt) {
                break;
            }
        }
        if (pIt >= mBuffer) {
            continue;
        }

        *mpBufferEnd++ = *pList;
        if (mpBufferEnd >= mBuffer + LIST_MAX) {
            mpBufferEnd--;
            return;
        }
    }
}

/**
 * @brief Goes to the next prism of the walk
 *
 * @return Whether there is one
 */
BOOL RPGolKCol::NextColumn() {
    return *++mpList != 0;
}

/**
 * @brief Gets the end of an edge that starts at the corner of a prism
 *
 * @param rVertex Corner of the prism
 * @param rFace Normal of the prism
 * @param rEdge2 Normal of edge 2
 * @param rEdge Normal of the edge (0 or 1)
 * @param height Distance from the corner to edge 2
 */
RPGolVec3 RPGolKCol::GetCorner(const RPGolVec3& rVertex, const RPGolVec3& rFace,
                               const RPGolVec3& rEdge2, const RPGolVec3& rEdge,
                               f32 height) {
    nw4r::math::VEC3 corner;
    nw4r::math::VEC3Cross(&corner, &rFace, &rEdge);
    corner *= height / nw4r::math::VEC3Dot(&corner, &rEdge2);
    corner += rVertex;
    return corner;
}

/**
 * @brief Calculates two corners of the current prism, but does not use them
 * @details It most likely drew the prism in a debug build.
 */
void RPGolKCol::CalcCorners() {
    RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
    const RPGolVec3& rFace = mKcl.pNormals[pPrism->faceIndex];
    const RPGolVec3& rEdge0 = mKcl.pNormals[pPrism->edge0];
    const RPGolVec3& rEdge1 = mKcl.pNormals[pPrism->edge1];
    const RPGolVec3& rEdge2 = mKcl.pNormals[pPrism->edge2];
    const RPGolVec3& rVertex = mKcl.pPositions[pPrism->posIndex];

    RPGolVec3 end0 = GetCorner(rVertex, rFace, rEdge2, rEdge0, pPrism->height);
    RPGolVec3 end1 = GetCorner(rVertex, rFace, rEdge2, rEdge1, pPrism->height);
}

/**
 * @brief Tests whether the point of the column is inside the current prism
 *
 * @param margin Distance that the point must have from each edge
 */
BOOL RPGolKCol::IsInside(f32 margin) {
    RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
    const RPGolKclOutline* pOutline = &mpOutlines[*mpList];
    RPGolVec2 edge0;
    RPGolVec2 edge1;
    RPGolVec2 edge2;
    edge0 = pOutline->edge0;
    edge1 = pOutline->edge1;
    edge2 = pOutline->edge2;

    RPGolVec2 diff;
    RPGolMath::SubXZ(&diff, mKcl.pPositions[pPrism->posIndex], mColumnPos);

    if (diff.Dot(edge0) >= -margin) {
        return FALSE;
    }
    if (diff.Dot(edge1) >= -margin) {
        return FALSE;
    }
    if (diff.Dot(edge2) - pOutline->height >= -margin) {
        return FALSE;
    }

    return TRUE;
}

/**
 * @brief Gets the point of the column on the plane of the current prism
 */
RPGolVec3 RPGolKCol::GetGroundPos() {
    RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
    return GetPlanePos(mColumnPos, mKcl.pPositions[pPrism->posIndex],
                       mKcl.pNormals[pPrism->faceIndex]);
}

/**
 * @brief Gets the point of a plane above or below a point
 *
 * @param rPos Point, seen from above
 * @param rVertex Any point of the plane. Its height is the result when the
 * plane is vertical
 * @param rNormal Normal of the plane
 */
RPGolVec3 RPGolKCol::GetPlanePos(const RPGolVec2& rPos,
                                 const RPGolVec3& rVertex,
                                 const RPGolVec3& rNormal) {
    if (0.0f == rNormal.y) {
        return RPGolVec3(rPos.x, rVertex.y, rPos.y);
    }

    f32 dx = rPos.x - rVertex.x;
    f32 dz = rPos.y - rVertex.z;
    return RPGolVec3(rPos.x,
                     rVertex.y + -(rNormal.x * dx + rNormal.z * dz) / rNormal.y,
                     rPos.y);
}

const RPGolVec3& RPGolKCol::GetNormal() {
    return mKcl.pNormals[mKcl.pPrisms[*mpList].faceIndex];
}

u16 RPGolKCol::GetAttribute() {
    return mKcl.pPrisms[*mpList].attribute;
}

/**
 * @brief Raises a maximum
 *
 * @return Whether the new value is higher
 */
static inline BOOL UpdateMax(f32* pMax, f32 x) {
    if (x > *pMax) {
        *pMax = x;
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Finds the highest ground at a point
 *
 * @param rPos Point, seen from above
 * @param[out] pPos Point on the ground, or NULL
 * @param[out] pNormal Normal of the ground, or NULL
 * @param[out] pAttr Attribute of the ground, or NULL
 * @param[out] pAttrMask Attributes of all prisms above and below the point, one
 * bit each, or NULL
 * @return Whether there is ground. If not, only pAttrMask is set
 */
BOOL RPGolKCol::FindGround(const RPGolVec2& rPos, RPGolVec3* pPos,
                           RPGolVec3* pNormal, u16* pAttr, u32* pAttrMask) {
    StartColumn(rPos, RPGolGlobal::KCOL_DISTANCE);

    f32 maxY = mKcl.areaMin.y;
    BOOL found = FALSE;
    if (pAttrMask != NULL) {
        *pAttrMask = 0;
    }

    while (NextColumn()) {
        if (UpdateMax(&maxY, GetGroundPos().y)) {
            found = TRUE;
            if (pPos != NULL) {
                *pPos = GetGroundPos();
            }
            if (pNormal != NULL) {
                *pNormal = GetNormal();
            }
            if (pAttr != NULL) {
                *pAttr = GetAttribute();
            }
        }

        if (pAttrMask != NULL) {
            *pAttrMask |= 1 << GetAttribute();
        }
    }

    return found;
}
