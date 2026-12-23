#include <Pack/types_pack.h>
#include <Pack/RPKernel.h>
#include <math.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: fn_803349E0 does not match yet.

// A resource header whose first four words are offsets from its start
struct RPBowResHeader {
    u32 offset0;  // at 0x0
    u32 offset1;  // at 0x4
    u32 offset2;  // at 0x8
    u32 offset3;  // at 0xC
    f32 value10;  // at 0x10
    struct {
        u32 a, b;
    } pair14;     // at 0x14
    u32 word1C;   // at 0x1C
    u32 word20;   // at 0x20
    u32 word24;   // at 0x24
    u32 word28;   // at 0x28
    u32 word2C;   // at 0x2C
    u32 word30;   // at 0x30
    u32 word34;   // at 0x34
    f32 value38;  // at 0x38
};

// A resource and its resolved header
struct RPBowResHolder {
    RPBowResHeader* pHeader; // at 0x0
    RPBowResHeader header;   // at 0x4
};

// The collision header, as the octree search reads it
struct RPBowKclHeader {
    u8* pPositions;  // at 0x0
    u8* pNormals;    // at 0x4
    u8* pPrisms;     // at 0x8
    u8* pBlocks;     // at 0xC
    f32 thickness;   // at 0x10
    f32 minX;        // at 0x14
    f32 minY;        // at 0x18
    f32 minZ;        // at 0x1C
    int maskX;       // at 0x20
    int maskY;       // at 0x24
    int maskZ;       // at 0x28
    u32 blockShift;  // at 0x2C
    u32 yShift;      // at 0x30
    u32 zShift;      // at 0x34
};

// One prism found by the search
struct RPBowKclHit {
    u8 _00[0x20];
    u8* pPrism; // at 0x20
};

typedef nw4r::math::VEC3 RPBowKclPoint;

// One collision prism
struct RPBowKclPrism {
    f32 height;    // at 0x0
    u16 posIndex;  // at 0x4
    u16 faceIndex; // at 0x6
    u16 edge0;     // at 0x8
    u16 edge1;     // at 0xA
    u16 edge2;     // at 0xC
    u16 attribute; // at 0xE
};

// One prism found by the search, as the sphere test writes it
struct RPBowKclContact {
    RPBowKclPoint pos;  // at 0x0
    RPBowKclPoint face; // at 0xC
    f32 dist;           // at 0x18
    u16 attribute;      // at 0x1C
    RPBowKclPrism* pPrism; // at 0x20
};

static inline f32 KclDot(const RPBowKclPoint* pA, const RPBowKclPoint* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline u16 GetPrismAttribute(RPBowKclPrism* pPrism) {
    return pPrism->attribute;
}

static inline f32 GetPrismNormalX(const RPBowResHolder* pHolder, RPBowKclPrism* pPrism) {
    u8* pNormals = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader)->pNormals;
    return *reinterpret_cast<f32*>(pNormals + pPrism->faceIndex * 0xC);
}

extern "C" {

BOOL fn_80334EFC(const RPBowResHolder* pHolder, RPBowKclContact* pHits, int* pNum,
                 int maxHits, RPBowKclPrism* pPrism, RPBowKclPoint* pPos,
                 f32 radius);

/**
 * @brief Copies a resource header once and turns its offsets into pointers
 */
void fn_80335CE4(RPBowResHolder* pHolder, RPBowResHeader* pSrc) {
    if (pSrc == NULL) {
        return;
    }

    if (pHolder->pHeader != NULL) {
        return;
    }

    pHolder->pHeader = pSrc;
    pHolder->header = *pSrc;
    pHolder->pHeader = &pHolder->header;

    RPBowResHeader* pHdr = pHolder->pHeader;
    pHdr->offset0 = reinterpret_cast<u32>(pSrc) + pSrc->offset0;
    pHdr->offset1 = reinterpret_cast<u32>(pSrc) + pSrc->offset1;
    pHdr->offset2 = reinterpret_cast<u32>(pSrc) + pSrc->offset2;
    pHdr->offset3 = reinterpret_cast<u32>(pSrc) + pSrc->offset3;
}

/**
 * @brief Finds the prisms near a sphere that face the right way, with a one-unit margin
 */
int fn_803358B4(const RPBowResHolder* pHolder, RPBowKclHit* pHits, int maxHits,
                const RPBowKclPoint* pPos, f32 radius) {
    nw4r::math::_VEC3 pos;
    nw4r::math::_VEC3 min;
    nw4r::math::_VEC3 max;
    RPBowKclHeader* pHeader;
    int num;
    nw4r::math::VEC3* pPoint;
    int minX;
    int minY;
    int minZ;
    int maxX;
    int maxY;
    int maxZ;
    u32 x;
    u32 y;
    u32 z;
    int lenX;
    int stepY;
    int stepZ;
    int bestLen;
    u16* pList;
    u16* pBest;
    u16* pPrev;
    pos.x = pPos->x;
    pos.y = pPos->y;
    pos.z = pPos->z;
    num = 0;
    pBest = NULL;
    pPrev = NULL;
    pPoint = static_cast<nw4r::math::VEC3*>(&pos);
    pHeader = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader);
    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    minX = (int)(min.x - pHeader->minX);
    minX -= 1;
    if (minX < 0) {
        minX = 0;
    }
    minY = (int)(min.y - pHeader->minY);
    minY -= 1;
    if (minY < 0) {
        minY = 0;
    }
    minZ = (int)(min.z - pHeader->minZ);
    minZ -= 1;
    if (minZ < 0) {
        minZ = 0;
    }

    maxX = (int)(max.x - pHeader->minX);
    maxX += 1;
    if (maxX > ~pHeader->maskX) {
        maxX = ~pHeader->maskX;
    }
    maxY = (int)(max.y - pHeader->minY);
    maxY += 1;
    if (maxY > ~pHeader->maskY) {
        maxY = ~pHeader->maskY;
    }
    maxZ = (int)(max.z - pHeader->minZ);
    maxZ += 1;
    if (maxZ > ~pHeader->maskZ) {
        maxZ = ~pHeader->maskZ;
    }

    if (minX >= maxX || minY >= maxY || minZ >= maxZ) {
        return 0;
    }

    z = minZ;
    do {
        stepZ = 1000000;
        y = minY;
        do {
            stepY = 1000000;
            bestLen = 0;
            x = minX;
            do {
                u8* pBlock = pHeader->pBlocks;
                u32 shift = pHeader->blockShift;
                u32 index = (((z >> shift) << pHeader->zShift) |
                             ((y >> shift) << pHeader->yShift) | (x >> shift)) *
                            4;

                s32 offset;
                while ((offset = *reinterpret_cast<s32*>(pBlock + index)) >= 0) {
                    shift--;
                    pBlock += offset;
                    index = ((((z >> shift) & 1) << 2) |
                             (((y >> shift) & 1) << 1) | ((x >> shift) & 1)) *
                            4;
                }

                int size = 1 << shift;
                int mask = size - 1;
                pList = reinterpret_cast<u16*>(pBlock + (offset & 0x7FFFFFFF));
                int lenZ = size - (z & mask);
                lenX = size - (x & mask);
                int lenY = size - (y & mask);

                if (lenZ < stepZ) {
                    stepZ = lenZ;
                }
                if (lenY < stepY) {
                    stepY = lenY;
                }
                if (lenY > bestLen && pList[1] != 0) {
                    bestLen = lenY;
                    pBest = pList;
                }

                if (pList != pPrev) {
                    while (*++pList != 0) {
                        RPBowKclPrism* pPrism = reinterpret_cast<RPBowKclPrism*>(
                            pHeader->pPrisms + *pList * 0x10);
                        if (GetPrismAttribute(pPrism) == 8) {
                            if (pPos->x < 8.75682f) {
                                if (GetPrismNormalX(pHolder, pPrism) > 0.0f) {
                                    continue;
                                }
                            } else {
                                if (GetPrismNormalX(pHolder, pPrism) < 0.0f) {
                                    continue;
                                }
                            }
                        }

                        BOOL found = FALSE;
                        for (int i = 0; i < num; i++) {
                            if (reinterpret_cast<RPBowKclPrism*>(pHits[i].pPrism) == pPrism) {
                                found = TRUE;
                                break;
                            }
                        }

                        if (!found) {
                            fn_80334EFC(pHolder, reinterpret_cast<RPBowKclContact*>(pHits),
                                        &num, maxHits, pPrism, pPoint, radius);
                        }
                    }
                }

                x += lenX;
            } while (x <= maxX);

            y += stepY;
            pPrev = pBest;
        } while (y <= maxY);

        z += stepZ;
    } while (z <= maxZ);

    return num;
}

/**
 * @brief Finds every prism near a sphere and collects the hits
 */
int fn_8033554C(const RPBowResHolder* pHolder, RPBowKclHit* pHits, int maxHits,
                const RPBowKclPoint* pPos, f32 radius) {
    nw4r::math::_VEC3 pos;
    nw4r::math::_VEC3 min;
    nw4r::math::_VEC3 max;
    RPBowKclHeader* pHeader;
    int num;
    nw4r::math::VEC3* pPoint;
    int minX;
    int minY;
    int minZ;
    int maxX;
    int maxY;
    int maxZ;
    u32 x;
    u32 y;
    u32 z;
    int lenX;
    int stepY;
    int stepZ;
    int bestLen;
    u16* pList;
    u16* pBest;
    u16* pPrev;
    pos.x = pPos->x;
    pos.y = pPos->y;
    pos.z = pPos->z;
    num = 0;
    pBest = NULL;
    pPrev = NULL;
    pPoint = static_cast<nw4r::math::VEC3*>(&pos);
    pHeader = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader);
    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    minX = (int)(min.x - pHeader->minX);
    if (minX < 0) {
        minX = 0;
    }
    minY = (int)(min.y - pHeader->minY);
    if (minY < 0) {
        minY = 0;
    }
    minZ = (int)(min.z - pHeader->minZ);
    if (minZ < 0) {
        minZ = 0;
    }

    maxX = (int)(max.x - pHeader->minX);
    if (maxX > ~pHeader->maskX) {
        maxX = ~pHeader->maskX;
    }
    maxY = (int)(max.y - pHeader->minY);
    if (maxY > ~pHeader->maskY) {
        maxY = ~pHeader->maskY;
    }
    maxZ = (int)(max.z - pHeader->minZ);
    if (maxZ > ~pHeader->maskZ) {
        maxZ = ~pHeader->maskZ;
    }

    if (minX >= maxX || minY >= maxY || minZ >= maxZ) {
        return 0;
    }

    z = minZ;
    do {
        stepZ = 1000000;
        y = minY;
        do {
            stepY = 1000000;
            bestLen = 0;
            x = minX;
            do {
                u8* pBlock = pHeader->pBlocks;
                u32 shift = pHeader->blockShift;
                u32 index = (((z >> shift) << pHeader->zShift) |
                             ((y >> shift) << pHeader->yShift) | (x >> shift)) *
                            4;

                s32 offset;
                while ((offset = *reinterpret_cast<s32*>(pBlock + index)) >= 0) {
                    shift--;
                    pBlock += offset;
                    index = ((((z >> shift) & 1) << 2) |
                             (((y >> shift) & 1) << 1) | ((x >> shift) & 1)) *
                            4;
                }

                int size = 1 << shift;
                int mask = size - 1;
                pList = reinterpret_cast<u16*>(pBlock + (offset & 0x7FFFFFFF));
                int lenZ = size - (z & mask);
                lenX = size - (x & mask);
                int lenY = size - (y & mask);

                if (lenZ < stepZ) {
                    stepZ = lenZ;
                }
                if (lenY < stepY) {
                    stepY = lenY;
                }
                if (lenY > bestLen && pList[1] != 0) {
                    bestLen = lenY;
                    pBest = pList;
                }

                if (pList != pPrev) {
                    while (*++pList != 0) {
                        RPBowKclPrism* pPrism = reinterpret_cast<RPBowKclPrism*>(
                            pHeader->pPrisms + *pList * 0x10);
                        BOOL found = FALSE;
                        for (int i = 0; i < num; i++) {
                            if (reinterpret_cast<RPBowKclPrism*>(pHits[i].pPrism) == pPrism) {
                                found = TRUE;
                                break;
                            }
                        }

                        if (!found) {
                            fn_80334EFC(pHolder, reinterpret_cast<RPBowKclContact*>(pHits),
                                        &num, maxHits, pPrism, pPoint, radius);
                        }
                    }
                }

                x += lenX;
            } while (x <= maxX);

            y += stepY;
            pPrev = pBest;
        } while (y <= maxY);

        z += stepZ;
    } while (z <= maxZ);

    return num;
}

/**
 * @brief Tests a sphere against one prism and records the contact
 */
BOOL fn_80334EFC(const RPBowResHolder* pHolder, RPBowKclContact* pHits, int* pNum,
                 int maxHits, RPBowKclPrism* pPrism, RPBowKclPoint* pPos,
                 f32 radius) {
    RPBowKclHeader* pHeader = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader);
    f32 radiusSq = radius * radius;
    RPBowKclPoint* pVertex =
        reinterpret_cast<RPBowKclPoint*>(pHeader->pPositions) + pPrism->posIndex;

    RPBowKclPoint rel;
    f32 d[4];
    f32 dist;
    f32 cos;
    f32 sq;

    f32 relX = pPos->x - pVertex->x;
    rel.x = relX;
    rel.y = pPos->y - pVertex->y;
    rel.z = pPos->z - pVertex->z;

    RPBowKclPoint* pEdge0 = reinterpret_cast<RPBowKclPoint*>(pHeader->pNormals) + pPrism->edge0;
    d[1] = KclDot(&rel, pEdge0);
    if (d[1] >= radius) {
        return FALSE;
    }

    RPBowKclPoint* pEdge1 = reinterpret_cast<RPBowKclPoint*>(pHeader->pNormals) + pPrism->edge1;
    d[2] = KclDot(&rel, pEdge1);
    if (d[2] >= radius) {
        return FALSE;
    }

    RPBowKclPoint* pEdge2 = reinterpret_cast<RPBowKclPoint*>(pHeader->pNormals) + pPrism->edge2;
    d[3] = KclDot(&rel, pEdge2) - pPrism->height;
    if (d[3] >= radius) {
        return FALSE;
    }

    const RPBowKclPoint* pFace = reinterpret_cast<RPBowKclPoint*>(pHeader->pNormals) + pPrism->faceIndex;
    d[0] = KclDot(&rel, pFace);
    dist = radius - d[0];
    if (pFace->y > 0.1f) {
        if (dist < 0.0f || dist > 1.8f * pHeader->thickness) {
            return FALSE;
        }
    } else {
        if (dist < 0.0f || dist > pHeader->thickness) {
            return FALSE;
        }
    }

    if (d[1] > d[2]) {
        if (!(d[1] > d[3])) {
            goto max2;
        }
        goto max0;
    } else {
        if (!(d[2] > d[3])) {
            goto max2;
        }
        goto max1;
    }

max0:
    if (d[1] <= 0.0f) {
        goto hit;
    }
    if (d[2] > d[3]) {
        cos = KclDot(pEdge0, pEdge1);
        if (!(cos * d[1] > d[2])) {
            goto edge01;
        }
        goto corner0;
    } else {
        cos = KclDot(pEdge0, pEdge2);
        if (!(cos * d[1] > d[3])) {
            goto edge20;
        }
        goto corner0;
    }

max1:
    if (d[2] <= 0.0f) {
        goto hit;
    }
    if (d[3] > d[1]) {
        cos = KclDot(pEdge1, pEdge2);
        if (!(cos * d[2] > d[3])) {
            goto edge12;
        }
        goto corner1;
    } else {
        cos = KclDot(pEdge1, pEdge0);
        if (!(cos * d[2] > d[1])) {
            goto edge01;
        }
        goto corner1;
    }

max2:
    if (d[3] <= 0.0f) {
        goto hit;
    }
    if (d[1] > d[2]) {
        cos = KclDot(pEdge2, pEdge0);
        if (!(cos * d[3] > d[1])) {
            goto edge20;
        }
        goto corner2;
    } else {
        cos = KclDot(pEdge2, pEdge1);
        if (!(cos * d[3] > d[2])) {
            goto edge12;
        }
        goto corner2;
    }

corner0:
    if (d[1] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[1] * d[1];
    goto check;

corner1:
    if (d[2] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[2] * d[2];
    goto check;

corner2:
    if (d[3] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[3] * d[3];
    goto check;

edge01: {
    f32 t = (cos * d[2] - d[1]) / (cos * cos - 1.0f);
    f32 s = d[2] - t * cos;
    rel.x = t * pEdge0->x + s * pEdge1->x;
    rel.y = t * pEdge0->y + s * pEdge1->y;
    rel.z = t * pEdge0->z + s * pEdge1->z;
    goto edge;
}

edge12: {
    f32 t = (cos * d[3] - d[2]) / (cos * cos - 1.0f);
    f32 s = d[3] - t * cos;
    rel.x = t * pEdge1->x + s * pEdge2->x;
    rel.y = t * pEdge1->y + s * pEdge2->y;
    rel.z = t * pEdge1->z + s * pEdge2->z;
    goto edge;
}

edge20: {
    f32 t = (cos * d[1] - d[3]) / (cos * cos - 1.0f);
    f32 s = d[1] - t * cos;
    rel.x = t * pEdge2->x + s * pEdge0->x;
    rel.y = t * pEdge2->y + s * pEdge0->y;
    rel.z = t * pEdge2->z + s * pEdge0->z;
}

edge: {
    f32 lenSq = rel.x * rel.x + rel.y * rel.y + rel.z * rel.z;
    f32 len = sqrtf(lenSq);
    if (len > d[0] || len >= radius) {
        return FALSE;
    }
    sq = radiusSq - lenSq;
}

check:
    dist = sqrtf(sq) - d[0];
    if (dist < 0.0f) {
        return FALSE;
    }

hit:
    if (*pNum < maxHits) {
        pHits[*pNum].pos.x = pVertex->x;
        pHits[*pNum].pos.y = pVertex->y;
        pHits[*pNum].pos.z = pVertex->z;
        pHits[*pNum].face.x = pFace->x;
        pHits[*pNum].face.y = pFace->y;
        pHits[*pNum].face.z = pFace->z;
        pHits[*pNum].dist = dist;
        pHits[*pNum].attribute = pPrism->attribute;
        pHits[*pNum].pPrism = pPrism;
    }

    (*pNum)++;
    return TRUE;
}

// TODO: The code is equal; the float registers differ. The original keeps rel.x
// in f5 and the second edge in f27 to f29; here they are in f26 and f11 to f13.
// About 70 forms tried: locals for rel, the lengths and the edge factors,
// declaration orders, forms of the dot product, a subtract helper, a function
// after this one. This is the closest.
/**
 * @brief Tests a sphere against a prism given by its vectors
 */
BOOL fn_803349E0(RPBowKclContact* pHit, const RPBowKclPoint* pPos,
                 const RPBowKclPoint* pVertex, const RPBowKclPoint* pFace,
                 const RPBowKclPoint* pEdge0, const RPBowKclPoint* pEdge2,
                 const RPBowKclPoint* pEdge1, f32 radius, f32 height) {
    f32 radiusSq = radius * radius;

    RPBowKclPoint rel;
    f32 d[4];
    f32 dist;
    f32 cos;
    f32 sq;

    rel.x = pPos->x - pVertex->x;
    rel.y = pPos->y - pVertex->y;
    f32 relZ = pPos->z - pVertex->z;
    rel.z = relZ;

    d[1] = KclDot(&rel, pEdge0);
    if (d[1] >= radius) {
        return FALSE;
    }

    d[2] = KclDot(&rel, pEdge1);
    if (d[2] >= radius) {
        return FALSE;
    }

    d[3] = KclDot(&rel, pEdge2) - height;
    if (d[3] >= radius) {
        return FALSE;
    }

    d[0] = KclDot(&rel, pFace);
    dist = radius - d[0];
    if (dist < 0.0f || dist > 1.8f) {
        return FALSE;
    }

    if (d[1] > d[2]) {
        if (!(d[1] > d[3])) {
            goto max2;
        }
        goto max0;
    } else {
        if (!(d[2] > d[3])) {
            goto max2;
        }
        goto max1;
    }

max0:
    if (d[1] <= 0.0f) {
        goto hit;
    }
    if (d[2] > d[3]) {
        cos = KclDot(pEdge0, pEdge1);
        if (!(cos * d[1] > d[2])) {
            goto edge01;
        }
        goto corner0;
    } else {
        cos = KclDot(pEdge0, pEdge2);
        if (!(cos * d[1] > d[3])) {
            goto edge20;
        }
        goto corner0;
    }

max1:
    if (d[2] <= 0.0f) {
        goto hit;
    }
    if (d[3] > d[1]) {
        cos = KclDot(pEdge1, pEdge2);
        if (!(cos * d[2] > d[3])) {
            goto edge12;
        }
        goto corner1;
    } else {
        cos = KclDot(pEdge1, pEdge0);
        if (!(cos * d[2] > d[1])) {
            goto edge01;
        }
        goto corner1;
    }

max2:
    if (d[3] <= 0.0f) {
        goto hit;
    }
    if (d[1] > d[2]) {
        cos = KclDot(pEdge2, pEdge0);
        if (!(cos * d[3] > d[1])) {
            goto edge20;
        }
        goto corner2;
    } else {
        cos = KclDot(pEdge2, pEdge1);
        if (!(cos * d[3] > d[2])) {
            goto edge12;
        }
        goto corner2;
    }

corner0:
    if (d[1] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[1] * d[1];
    goto check;

corner1:
    if (d[2] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[2] * d[2];
    goto check;

corner2:
    if (d[3] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[3] * d[3];
    goto check;

edge01: {
    f32 t = (cos * d[2] - d[1]) / (cos * cos - 1.0f);
    f32 s = d[2] - t * cos;
    rel.x = t * pEdge0->x + s * pEdge1->x;
    rel.y = t * pEdge0->y + s * pEdge1->y;
    rel.z = t * pEdge0->z + s * pEdge1->z;
    goto edge;
}

edge12: {
    f32 t = (cos * d[3] - d[2]) / (cos * cos - 1.0f);
    f32 s = d[3] - t * cos;
    rel.x = t * pEdge1->x + s * pEdge2->x;
    rel.y = t * pEdge1->y + s * pEdge2->y;
    rel.z = t * pEdge1->z + s * pEdge2->z;
    goto edge;
}

edge20: {
    f32 t = (cos * d[1] - d[3]) / (cos * cos - 1.0f);
    f32 s = d[1] - t * cos;
    rel.x = t * pEdge2->x + s * pEdge0->x;
    rel.y = t * pEdge2->y + s * pEdge0->y;
    rel.z = t * pEdge2->z + s * pEdge0->z;
}

edge: {
    f32 lenSq = rel.x * rel.x + rel.y * rel.y + rel.z * rel.z;
    f32 len = sqrtf(lenSq);
    if (len > d[0] || len >= radius) {
        return FALSE;
    }
    sq = radiusSq - lenSq;
}

check:
    dist = sqrtf(sq) - d[0];
    if (dist < 0.0f) {
        return FALSE;
    }

hit:
    pHit->pos.x = pVertex->x;
    pHit->pos.y = pVertex->y;
    pHit->pos.z = pVertex->z;
    pHit->face.x = pFace->x;
    pHit->face.y = pFace->y;
    pHit->face.z = pFace->z;
    pHit->dist = dist;
    pHit->attribute = 0;
    return TRUE;
}

} // extern "C"
