#include <Pack/RPSports/RPGolScene/RPGolKCol.h>

#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <egg/gfx/eggColor.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

extern "C" {

f32 fn_8029683C(f32 x, f32 min, f32 max); // clamp
}

//! Most steps that FindSlope takes
static const int SLOPE_STEP_MAX = 64;

//! Color of the prisms in the debug display, which is not in the retail game
static EGG::Color sPrismColor(0xFF, 0xFF, 0xFF, 0xEE);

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

void RPGolKCol::MakeOutline(RPGolKclPrism* pPrism,
                            RPGolKclOutline* pOutline) {
    const RPGolVec3& rFace = mKcl.pNormals[pPrism->faceIndex];
    const RPGolVec3& rEdge0 = mKcl.pNormals[pPrism->edge0];
    const RPGolVec3& rEdge1 = mKcl.pNormals[pPrism->edge1];
    const RPGolVec3& rEdge2 = mKcl.pNormals[pPrism->edge2];
    const RPGolVec3& rVertex = mKcl.pPositions[pPrism->posIndex];

    RPGolVec3 a = GetCorner(rVertex, rFace, rEdge2, rEdge0, pPrism->height);
    RPGolVec3 b = GetCorner(rVertex, rFace, rEdge2, rEdge1, pPrism->height);
    b.y = a.y = rVertex.y;

    pOutline->edge0.Set(a.x - rVertex.x, a.z - rVertex.z);
    pOutline->edge1.Set(b.x - rVertex.x, b.z - rVertex.z);
    pOutline->edge2.Set(b.x - a.x, b.z - a.z);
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

    pOutline->height = pOutline->edge2.x * (a.x - rVertex.x) +
                       pOutline->edge2.y * (a.z - rVertex.z);
}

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

    // Position inside the block, in the top bits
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

void RPGolKCol::VisitBox(u8* pBlock, u32 offset, ListFunc pFunc,
                         u32 minX, u32 minY, u32 minZ, u32 maxX, u32 maxY,
                         u32 maxZ) {
    if ((minX | minY | minZ) == 0 && (maxX & maxY & maxZ) == 0xFFFFFFFF) {
        VisitAll(pBlock, offset, pFunc);
        return;
    }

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

    // Limits of the low and the high half of the block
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

// Squared length of a sum of two scaled vectors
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

// Squared distance to the corner between two edges, from the distances to them
// and the dot product of their normals
static inline f32 CornerLenSq(const RPGolVec3& rA, const RPGolVec3& rB, f32 c,
                              f32 distB, f32 distA) {
    f32 t = (c * distB - distA) / (c * c - 1.0f);
    return SumLenSq(rA, t, rB, distB - t * c);
}

static inline f32 CornerLenSq(const RPGolVec2& rA, const RPGolVec2& rB, f32 c,
                              f32 distB, f32 distA) {
    f32 t = (c * distB - distA) / (c * c - 1.0f);
    return SumLenSq(rA, t, rB, distB - t * c);
}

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
        RPGolVec3 d = rPos - mKcl.pPositions[pPrism->posIndex];

        const RPGolVec3& rEdge0 = pNormals[pPrism->edge0];
        f32 dist0 = RPGolUtlVec::Dot(d, rEdge0);
        if (dist0 >= radius) {
            continue;
        }

        const RPGolVec3& rEdge1 = pNormals[pPrism->edge1];
        f32 dist1 = RPGolUtlVec::Dot(d, rEdge1);
        if (dist1 >= radius) {
            continue;
        }

        const RPGolVec3& rEdge2 = pNormals[pPrism->edge2];
        f32 dist2 = RPGolUtlVec::Dot(d, rEdge2) - pPrism->height;
        if (dist2 >= radius) {
            continue;
        }

        RPGolVec3 normal = pNormals[pPrism->faceIndex];
        f32 dist = RPGolUtlVec::Dot(d, normal);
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

        f32 c;
        f32 sq;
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
            c = RPGolUtlVec::Dot(rEdge0, rEdge1);
            if (!(c * dist0 > dist1)) {
                goto corner01;
            }
            goto edge0;
        } else {
            c = RPGolUtlVec::Dot(rEdge0, rEdge2);
            if (!(c * dist0 > dist2)) {
                goto corner20;
            }
            goto edge0;
        }

    max1:
        if (dist1 <= 0.0f) {
            goto inside;
        }
        if (dist2 > dist0) {
            c = RPGolUtlVec::Dot(rEdge1, rEdge2);
            if (!(c * dist1 > dist2)) {
                goto corner12;
            }
            goto edge1;
        } else {
            c = RPGolUtlVec::Dot(rEdge1, rEdge0);
            if (!(c * dist1 > dist0)) {
                goto corner01;
            }
            goto edge1;
        }

    max2:
        if (dist2 <= 0.0f) {
            goto inside;
        }
        if (dist0 > dist1) {
            c = RPGolUtlVec::Dot(rEdge2, rEdge0);
            if (!(c * dist2 > dist0)) {
                goto corner20;
            }
            goto edge2;
        } else {
            c = RPGolUtlVec::Dot(rEdge2, rEdge1);
            if (!(c * dist2 > dist1)) {
                goto corner12;
            }
            goto edge2;
        }

    edge0:
        if (dist0 > dist && exact) {
            continue;
        }
        sq = radiusSq - dist0 * dist0;
        goto calc;

    edge1:
        if (dist1 > dist && exact) {
            continue;
        }
        sq = radiusSq - dist1 * dist1;
        goto calc;

    edge2:
        if (dist2 > dist && exact) {
            continue;
        }
        sq = radiusSq - dist2 * dist2;
        goto calc;

    {
        f32 lenSq;

    corner01:
        lenSq = CornerLenSq(rEdge0, rEdge1, c, dist1, dist0);
        goto corner;

    corner12:
        lenSq = CornerLenSq(rEdge1, rEdge2, c, dist2, dist1);
        goto corner;

    corner20:
        lenSq = CornerLenSq(rEdge2, rEdge0, c, dist0, dist2);

    corner:
        if (lenSq < 0.0f) {
            continue;
        }
        if (lenSq > dist * dist && exact) {
            continue;
        }
        sq = radiusSq - lenSq;
        if (sq <= 0.0f) {
            continue;
        }
    }

    calc:
        if (sq < dist * dist) {
            continue;
        }
        depth = nw4r::math::FSqrt(sq) - dist;
        goto hit;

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

void RPGolKCol::SetCup(const RPGolVec3& rPos, f32 radius, f32 depth) {
    mpCupPrism = &mKcl.pPrisms[*mpList];
    mCupPos = rPos;
    mCupRadius = radius;
    mCupDepth = depth;
}

void RPGolKCol::ClearCup() {
    mpCupPrism = NULL;
}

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

BOOL RPGolKCol::TestCup(const RPGolVec3& rPos, f32* pDepth, RPGolVec3* pNormal,
                        u16* pAttr, f32 radius) {
    RPGolVec3 dir(rPos.x - mCupPos.x, 0.0f, rPos.z - mCupPos.z);

    RPGolVec3 edge;
    RPGolVec3 d;
    RPGolVec2 edgeXZ;
    f32 distFace;
    f32 distSide;
    f32 c;
    f32 bottom;

    if (RPGolUtlVec::Normalize(dir, &dir) != 0.0f) {
        // Edge of the hole
        Offset(&edge, mCupPos, dir, mCupRadius);

        RPGolMath::GetXZ(&edgeXZ, edge);
        edge = GetPlanePos(edgeXZ, mCupPos, *pNormal);

        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
        d = rPos;
        d -= edge;

        distFace = RPGolUtlVec::Dot(d, *pNormal);
        if (distFace >= radius) {
            return FALSE;
        }

        distSide = RPGolUtlVec::Dot(d, dir);
        if (!(distSide >= radius)) {
            if (distFace > distSide) {
                if (distFace <= 0.0f) {
                    goto inside;
                }
                c = RPGolUtlVec::Dot(*pNormal, dir);
                if (!(c * distFace > distSide)) {
                    goto corner;
                }
                goto inside;
            } else {
                if (distSide <= 0.0f) {
                    goto inside;
                }
                c = RPGolUtlVec::Dot(dir, *pNormal);
                if (c * distSide > distFace) {
                    goto side;
                }
            }

        corner:
            if (IsLonger(d, radius)) {
                return FALSE;
            }

            *pAttr = 10;
            *pDepth = radius - RPGolUtlVec::Normalize(d, pNormal);
            if (*pDepth == radius) {
                pNormal->x = 0.0f;
                pNormal->y = 1.0f;
                pNormal->z = 0.0f;
            }

            return TRUE;

        side:
            bottom = radius + (mCupPos.y - rPos.y - mCupDepth);
            if (bottom >= 0.0f) {
                RPGolVec3 push = dir * (radius - distSide);
                push.y += bottom;
                *pAttr = 11;
                *pDepth = RPGolUtlVec::Normalize(push, pNormal);
                if (0.0f == *pDepth) {
                    pNormal->x = 0.0f;
                    pNormal->y = 1.0f;
                    pNormal->z = 0.0f;
                }
            } else {
                *pNormal = dir;
                *pAttr = 10;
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
        *pAttr = 11;
        *pDepth = bottom;
        return TRUE;
    }

    return FALSE;

inside:
    f32 rate = fn_8029683C(
        RPGolUtlInline::MapBias(0.01f, 0.0f, 0.5f, -radius, 0.0f, distSide),
        0.0f, 0.5f);
    if (rate > 0.1f) {
        *pAttr = 10;
    }

    pNormal->x += dir.x * rate;
    pNormal->y += dir.y * rate;
    pNormal->z += dir.z * rate;
    RPGolUtlVec::Normalize(*pNormal, pNormal);
    return TRUE;
}

void RPGolKCol::StartBlock(const RPGolVec3& rPos, f32 radius) {
    mpList = FindBlock(rPos);
    mPos = rPos;
    mRadius = radius;
}

void RPGolKCol::CollectSphere(const RPGolVec3& rPos, u32 attrMask,
                              BOOL /* unused */, f32 radius) {
    mListType = EListType_Sphere;
    mpBufferEnd = mBuffer;
    mSearchPos = rPos;
    mSearchRadius = radius;
    mSearchMask = attrMask;

    if (radius > mKcl.sphereRadius) {
        VisitSphere(rPos, &RPGolKCol::CollectList, radius);
    } else {
        CollectList(FindBlock(rPos));
    }

    *mpBufferEnd = 0;
}

void RPGolKCol::Start(const RPGolVec3& rPos, f32 radius) {
    mPos = rPos;
    mRadius = radius;
    mpList = mpBufferList;
}

BOOL RPGolKCol::Next(f32* pDepth, RPGolVec3* pNormal, u16* pAttr,
                     BOOL testCup) {
    return TestSphere(mPos, mRadius, FALSE, 0xFFFFFFFF, pDepth, pNormal, pAttr,
                      testCup);
}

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

    // Turn in large steps first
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
            f32 back = depth / dist;
            step = back > step ? step : back;
            maxAngle += step;
            break;
        }

        maxAngle -= step;
    }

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

// TODO: 40 lines differ, all in the registers of one inlined level. Reusing
// `next` for the child offset and adding the offset as an integer matter; about
// 65 other forms were worse or equal.
// About 35 more: inline helpers for the read or the offset change how deep the
// calls are inlined, other forms of the statements change nothing.
// The types matter: `s32 next` or `pBlock + offset` gives 74 lines, a second
// local for the child offset about 700, a loop over both children is not inlined
// as deep. Signed parameters give 40 or 74.
// Three full permute searches (28,000 forms, two starts) found nothing better.
// Reusing the offset parameter for the child offset gives about 1200 lines, a
// local for the child block 864, a local for the new shift 1266. Helpers with an
// out pointer, which fixed RPBowKCol, give 1000 and more. No other KCol unit has
// a recursive walk like this one.
// About 14,000 more forms, built from lists: only the operand order of the read
// and of the list address moves the registers (pBlock + offset gives 74 lines,
// offset + pBlock 106, the mask first in the list address 118). Other integer
// types, const parameters, inline helpers for the leaf or for the two children,
// a returned BOOL and other branch forms are equal or worse.
// Round 5: the nine lines that differ are all in one inlined copy, the second
// child of the first child of the second child at the third level: its shift,
// block and offset take r21, r14 and r20, the original r14, r20 and r21.
// gleeemp/ogws-ai-fork has the same structure for this function and does not
// match it either. Helpers that return a named local (for the read, the child
// offset, the list or the child block; 72 mixes) change the inline depth; a
// const member function gives the same code, a const block pointer 44 lines.
// Round 6: the size of the function (745 instructions, four inlined levels)
// stays the same for most forms, so compare with the registers masked. That one
// copy needs its shift coloured before its block. A named local for the child
// block (`u8* pChild = pBlock + next;`) does that and gives the original's
// registers there, but then the block of the outer level is coloured before the
// shift, x and z parameters (r19 against r16) and the shift comes first in two
// other copies as well: 172 lines. Every form with a local, a const local or a
// local assigned inside the first call is in one of these two classes. A helper
// for the two children, with any mix of by-value and const reference
// parameters, is inlined only two levels deep (about 280 instructions).
void RPGolKCol::VisitColumn(u8* pBlock, u32 offset, u32 shift, u32 x, u32 z) {
    u32 next =
        *reinterpret_cast<s32*>(reinterpret_cast<u32>(pBlock) + offset);
    if (next & 0x80000000) {
        CollectColumnList(
            reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF)));
        return;
    }

    pBlock += next;
    shift--;
    next = (((z >> shift) & 1) << 2 | ((x >> shift) & 1)) * 4;
    VisitColumn(pBlock, next, shift, x, z);
    VisitColumn(pBlock, next + 2 * 4, shift, x, z);
}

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

        RPGolVec2 d;
        RPGolMath::SubXZ(&d, mKcl.pPositions[pPrism->posIndex], rPos);

        f32 dist0 = d.Dot(edge0);
        if (dist0 >= radius) {
            continue;
        }
        f32 dist1 = d.Dot(edge1);
        if (dist1 >= radius) {
            continue;
        }
        f32 dist2 = d.Dot(edge2) - pOutline->height;
        if (dist2 >= radius) {
            continue;
        }

        f32 c;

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
            c = edge0.Dot(edge1);
            if (!(c * dist0 > dist1)) {
                goto corner01;
            }
            goto add;
        } else {
            c = edge0.Dot(edge2);
            if (!(c * dist0 > dist2)) {
                goto corner20;
            }
            goto add;
        }

    max1:
        if (dist1 <= 0.0f) {
            goto add;
        }
        if (dist2 > dist0) {
            c = edge1.Dot(edge2);
            if (!(c * dist1 > dist2)) {
                goto corner12;
            }
            goto add;
        } else {
            c = edge1.Dot(edge0);
            if (!(c * dist1 > dist0)) {
                goto corner01;
            }
            goto add;
        }

    max2:
        if (dist2 <= 0.0f) {
            goto add;
        }
        if (dist0 > dist1) {
            c = edge2.Dot(edge0);
            if (!(c * dist2 > dist0)) {
                goto corner20;
            }
            goto add;
        } else {
            c = edge2.Dot(edge1);
            if (!(c * dist2 > dist1)) {
                goto corner12;
            }
            goto add;
        }

    {
        f32 lenSq;

    corner01:
        if (radiusSq <= d.LenSq()) {
            continue;
        }
        goto add;

    corner12:
        lenSq = CornerLenSq(edge1, edge2, c, dist2, dist1);
        if (radiusSq <= lenSq) {
            continue;
        }
        goto add;

    corner20:
        lenSq = CornerLenSq(edge2, edge0, c, dist0, dist2);
        if (radiusSq <= lenSq) {
            continue;
        }
    }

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

BOOL RPGolKCol::NextColumn() {
    return *++mpList != 0;
}

RPGolVec3 RPGolKCol::GetCorner(const RPGolVec3& rVertex, const RPGolVec3& rFace,
                               const RPGolVec3& rEdge2, const RPGolVec3& rEdge,
                               f32 height) {
    nw4r::math::VEC3 corner;
    nw4r::math::VEC3Cross(&corner, &rFace, &rEdge);
    corner *= height / nw4r::math::VEC3Dot(&corner, &rEdge2);
    corner += rVertex;
    return corner;
}

// NOTE: This most likely drew the current prism in the debug build
void RPGolKCol::fn_802A4194() {
    RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
    const RPGolVec3& rFace = mKcl.pNormals[pPrism->faceIndex];
    const RPGolVec3& rEdge0 = mKcl.pNormals[pPrism->edge0];
    const RPGolVec3& rEdge1 = mKcl.pNormals[pPrism->edge1];
    const RPGolVec3& rEdge2 = mKcl.pNormals[pPrism->edge2];
    const RPGolVec3& rVertex = mKcl.pPositions[pPrism->posIndex];

    RPGolVec3 a = GetCorner(rVertex, rFace, rEdge2, rEdge0, pPrism->height);
    RPGolVec3 b = GetCorner(rVertex, rFace, rEdge2, rEdge1, pPrism->height);
}

BOOL RPGolKCol::IsInside(f32 margin) {
    RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
    const RPGolKclOutline* pOutline = &mpOutlines[*mpList];
    RPGolVec2 edge0;
    RPGolVec2 edge1;
    RPGolVec2 edge2;
    edge0 = pOutline->edge0;
    edge1 = pOutline->edge1;
    edge2 = pOutline->edge2;

    RPGolVec2 d;
    RPGolMath::SubXZ(&d, mKcl.pPositions[pPrism->posIndex], mColumnPos);

    if (d.Dot(edge0) >= -margin) {
        return FALSE;
    }
    if (d.Dot(edge1) >= -margin) {
        return FALSE;
    }
    if (d.Dot(edge2) - pOutline->height >= -margin) {
        return FALSE;
    }

    return TRUE;
}

RPGolVec3 RPGolKCol::GetGroundPos() {
    RPGolKclPrism* pPrism = &mKcl.pPrisms[*mpList];
    return GetPlanePos(mColumnPos, mKcl.pPositions[pPrism->posIndex],
                       mKcl.pNormals[pPrism->faceIndex]);
}

RPGolVec3 RPGolKCol::GetPlanePos(const RPGolVec2& rPos,
                                 const RPGolVec3& rVertex,
                                 const RPGolVec3& rNormal) {
    if (0.0f == rNormal.y) {
        return RPGolVec3(rPos.x, rVertex.y, rPos.y);
    }

    f32 dx = rPos.x - rVertex.x; f32 dz = rPos.y - rVertex.z;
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

static inline BOOL UpdateMax(f32* pMax, f32 x) {
    if (x > *pMax) {
        *pMax = x;
        return TRUE;
    }

    return FALSE;
}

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
