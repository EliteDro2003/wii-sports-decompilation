#include <Pack/types_pack.h>
#include <Pack/RPKernel.h>
#include <Pack/RPUtility/RPUtlKcl.h>
#include <math.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

// Tests spheres against KCL collision meshes. It is a copy of
// RPUtlCollisionModel with small changes for Bowling. RPBowKColManager.cpp
// calls the searches. The lanes call RPBowKColTestTriangle for the triangles
// that they build themselves.
//
// A KCL prism is a triangle, stored as one corner, the normal of its face, the
// normals of its three edges (in the plane of the face, pointing outward) and
// its height. The height is the distance from the corner to edge 2, which is
// opposite.

//! In the lane mesh a ridge fills the gap between the player's lane and the
//! next lane on the right. The prisms of the ridge have this type.
static const int ATTRIBUTE_RIDGE = 8;
//! X of the middle of the ridge
static const f32 RIDGE_CENTER_X = 8.75682f;

typedef nw4r::math::VEC3 RPBowKclPoint;

/**
 * @brief A collision mesh. The callers know it as BvhEntryHeader.
 */
struct RPBowKclMesh {
    RPUtlKclHeader* pKcl; // at 0x0 (points to the copy below)
    RPUtlKclHeader kcl;   // at 0x4 (the header of the file, with pointers)
};

/**
 * @brief A prism that touches the sphere. The callers know it as
 * RPBowWallContact.
 */
struct RPBowKclContact {
    RPBowKclPoint pos;     // at 0x0 (the corner of the prism)
    RPBowKclPoint face;    // at 0xC (normal)
    f32 depth;             // at 0x18
    u16 attribute;         // at 0x1C
    RPUtlKclPrism* pPrism; // at 0x20
};

static inline f32 KclDot(const RPBowKclPoint* pA, const RPBowKclPoint* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline void KclDot(f32* pOut, const RPBowKclPoint* pA,
                          const RPBowKclPoint* pB) {
    *pOut = pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline u16 GetPrismAttribute(RPUtlKclPrism* pPrism) {
    return pPrism->attribute;
}

static inline f32 GetPrismNormalX(const RPBowKclMesh* pMesh,
                                  RPUtlKclPrism* pPrism) {
    return pMesh->pKcl->pNormals[pPrism->faceIndex].x;
}

extern "C" {

BOOL RPBowKColTestPrism(const RPBowKclMesh* pMesh, RPBowKclContact* pHits,
                        int* pNum, int maxHits, RPUtlKclPrism* pPrism,
                        RPBowKclPoint* pPos, f32 radius);

/**
 * @brief Sets a mesh up from a KCL file, unless it is set up already
 *
 * The mesh gets a copy of the header, in which the offsets are pointers. The
 * file itself does not change.
 */
void RPBowKColInit(RPBowKclMesh* pMesh, RPUtlKclHeader* pFile) {
    if (pFile == NULL) {
        return;
    }

    if (pMesh->pKcl != NULL) {
        return;
    }

    pMesh->pKcl = pFile;
    pMesh->kcl = *pFile;
    pMesh->pKcl = &pMesh->kcl;

    RPUtlKclHeader* pKcl = pMesh->pKcl;
    pKcl->pPositions = reinterpret_cast<nw4r::math::VEC3*>(
        reinterpret_cast<u32>(pFile) +
        reinterpret_cast<u32>(pFile->pPositions));
    pKcl->pNormals = reinterpret_cast<nw4r::math::VEC3*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(pFile->pNormals));
    pKcl->pPrisms = reinterpret_cast<RPUtlKclPrism*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(pFile->pPrisms));
    pKcl->pBlocks = reinterpret_cast<u8*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(pFile->pBlocks));
}

/**
 * @brief Finds the prisms of the lane mesh that a sphere touches, also with
 * the blocks up to one unit around it
 *
 * This is RPBowKColCheckSphere with a wider search, and with a filter for the
 * ridge beside the player's lane: a sphere on one side of the ridge does not
 * touch the faces that point to the other side.
 *
 * @param pMesh Mesh
 * @param[out] pHits Contacts
 * @param maxHits Size of the output array
 * @param pPos Center of the sphere
 * @param radius Radius of the sphere
 * @return Number of contacts, see RPBowKColCheckSphere
 */
int RPBowKColCheckSphereWide(const RPBowKclMesh* pMesh, RPBowKclContact* pHits,
                             int maxHits, const RPBowKclPoint* pPos,
                             f32 radius) {
    nw4r::math::_VEC3 pos;
    nw4r::math::_VEC3 min;
    nw4r::math::_VEC3 max;
    RPUtlKclHeader* pKcl;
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
    pKcl = pMesh->pKcl;
    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    // Get the blocks to search, one unit more on every side
    minX = (int)(min.x - pKcl->areaMin.x);
    minX -= 1;
    if (minX < 0) {
        minX = 0;
    }
    minY = (int)(min.y - pKcl->areaMin.y);
    minY -= 1;
    if (minY < 0) {
        minY = 0;
    }
    minZ = (int)(min.z - pKcl->areaMin.z);
    minZ -= 1;
    if (minZ < 0) {
        minZ = 0;
    }

    maxX = (int)(max.x - pKcl->areaMin.x);
    maxX += 1;
    if (maxX > (int)~pKcl->maskX) {
        maxX = ~pKcl->maskX;
    }
    maxY = (int)(max.y - pKcl->areaMin.y);
    maxY += 1;
    if (maxY > (int)~pKcl->maskY) {
        maxY = ~pKcl->maskY;
    }
    maxZ = (int)(max.z - pKcl->areaMin.z);
    maxZ += 1;
    if (maxZ > (int)~pKcl->maskZ) {
        maxZ = ~pKcl->maskZ;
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
                // Go down the octree. A set top bit marks the offset of a
                // list, else it is the offset of the next eight blocks.
                u8* pBlock = pKcl->pBlocks;
                u32 shift = pKcl->blockShift;
                u32 index = (((z >> shift) << pKcl->zShift) |
                             ((y >> shift) << pKcl->yShift) | (x >> shift)) *
                            4;

                s32 offset;
                while ((offset = *reinterpret_cast<s32*>(pBlock + index)) >=
                       0) {
                    shift--;
                    pBlock += offset;
                    index = ((((z >> shift) & 1) << 2) |
                             (((y >> shift) & 1) << 1) | ((x >> shift) & 1)) *
                            4;
                }

                // The next step goes to the nearest end of a block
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

                // The list that reached farthest in Y in an earlier row is
                // done already. The first entry of a list is not used.
                if (pList != pPrev) {
                    while (*++pList != 0) {
                        RPUtlKclPrism* pPrism = &pKcl->pPrisms[*pList];
                        if (GetPrismAttribute(pPrism) == ATTRIBUTE_RIDGE) {
                            if (pPos->x < RIDGE_CENTER_X) {
                                if (GetPrismNormalX(pMesh, pPrism) > 0.0f) {
                                    continue;
                                }
                            } else {
                                if (GetPrismNormalX(pMesh, pPrism) < 0.0f) {
                                    continue;
                                }
                            }
                        }

                        BOOL found = FALSE;
                        for (int i = 0; i < num; i++) {
                            if (pHits[i].pPrism == pPrism) {
                                found = TRUE;
                                break;
                            }
                        }

                        if (!found) {
                            RPBowKColTestPrism(pMesh, pHits, &num, maxHits,
                                               pPrism, pPoint, radius);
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
 * @brief Finds the prisms of a mesh that a sphere touches
 *
 * The mesh covers a box. An octree of blocks divides it, and each block has a
 * list of the prisms near it. The search visits every block that the sphere's
 * bounding box overlaps.
 *
 * @param pMesh Mesh
 * @param[out] pHits Contacts
 * @param maxHits Size of the output array
 * @param pPos Center of the sphere
 * @param radius Radius of the sphere
 * @return Number of contacts. It counts on past maxHits, but only maxHits are
 * written. The test for a repeated prism would then read past the end of the
 * array. The game should not get there: the callers have room for 64, and a
 * search over random places in the two lane meshes found at most 39 contacts.
 *
 * @bug A sphere that lies within one unit on any axis gets no contacts, because
 * the search ends when its first and last unit are the same. This happens to
 * the spheres at the foot, neck and head of a pin, which are less than one unit
 * wide. RPBowKColCheckSphereWide does not have the bug.
 */
int RPBowKColCheckSphere(const RPBowKclMesh* pMesh, RPBowKclContact* pHits,
                         int maxHits, const RPBowKclPoint* pPos, f32 radius) {
    nw4r::math::_VEC3 pos;
    nw4r::math::_VEC3 min;
    nw4r::math::_VEC3 max;
    RPUtlKclHeader* pKcl;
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
    pKcl = pMesh->pKcl;
    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    // Get the blocks to search. A mask has the bits of a coordinate that are
    // outside of the box.
    minX = (int)(min.x - pKcl->areaMin.x);
    if (minX < 0) {
        minX = 0;
    }
    minY = (int)(min.y - pKcl->areaMin.y);
    if (minY < 0) {
        minY = 0;
    }
    minZ = (int)(min.z - pKcl->areaMin.z);
    if (minZ < 0) {
        minZ = 0;
    }

    maxX = (int)(max.x - pKcl->areaMin.x);
    if (maxX > (int)~pKcl->maskX) {
        maxX = ~pKcl->maskX;
    }
    maxY = (int)(max.y - pKcl->areaMin.y);
    if (maxY > (int)~pKcl->maskY) {
        maxY = ~pKcl->maskY;
    }
    maxZ = (int)(max.z - pKcl->areaMin.z);
    if (maxZ > (int)~pKcl->maskZ) {
        maxZ = ~pKcl->maskZ;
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
                // Go down the octree. A set top bit marks the offset of a
                // list, else it is the offset of the next eight blocks.
                u8* pBlock = pKcl->pBlocks;
                u32 shift = pKcl->blockShift;
                u32 index = (((z >> shift) << pKcl->zShift) |
                             ((y >> shift) << pKcl->yShift) | (x >> shift)) *
                            4;

                s32 offset;
                while ((offset = *reinterpret_cast<s32*>(pBlock + index)) >=
                       0) {
                    shift--;
                    pBlock += offset;
                    index = ((((z >> shift) & 1) << 2) |
                             (((y >> shift) & 1) << 1) | ((x >> shift) & 1)) *
                            4;
                }

                // The next step goes to the nearest end of a block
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

                // The list that reached farthest in Y in an earlier row is
                // done already. The first entry of a list is not used.
                if (pList != pPrev) {
                    while (*++pList != 0) {
                        RPUtlKclPrism* pPrism = &pKcl->pPrisms[*pList];
                        BOOL found = FALSE;
                        for (int i = 0; i < num; i++) {
                            if (pHits[i].pPrism == pPrism) {
                                found = TRUE;
                                break;
                            }
                        }

                        if (!found) {
                            RPBowKColTestPrism(pMesh, pHits, &num, maxHits,
                                               pPrism, pPoint, radius);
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
 * @brief Tests a sphere against one prism and adds the contact
 *
 * The depth of a contact is how far the sphere reaches through the face,
 * measured along the normal.
 *
 * @param pMesh Mesh of the prism
 * @param[out] pHits Contacts
 * @param[in,out] pNum Number of contacts so far. It counts on past maxHits.
 * @param maxHits Size of the output array
 * @param pPrism Prism
 * @param pPos Center of the sphere
 * @param radius Radius of the sphere
 * @return Whether the sphere touches the prism
 */
BOOL RPBowKColTestPrism(const RPBowKclMesh* pMesh, RPBowKclContact* pHits,
                        int* pNum, int maxHits, RPUtlKclPrism* pPrism,
                        RPBowKclPoint* pPos, f32 radius) {
    RPUtlKclHeader* pKcl = pMesh->pKcl;
    f32 radiusSq = radius * radius;
    RPBowKclPoint* pVertex = &pKcl->pPositions[pPrism->posIndex];

    RPBowKclPoint rel;
    // Height above the face, then the distance outside of each edge
    f32 d[4];
    f32 depth;
    f32 cos;
    f32 sq;

    f32 relX = pPos->x - pVertex->x;
    rel.x = relX;
    rel.y = pPos->y - pVertex->y;
    rel.z = pPos->z - pVertex->z;

    RPBowKclPoint* pEdge0 = &pKcl->pNormals[pPrism->edge0];
    d[1] = KclDot(&rel, pEdge0);
    if (d[1] >= radius) {
        return FALSE;
    }

    RPBowKclPoint* pEdge1 = &pKcl->pNormals[pPrism->edge1];
    d[2] = KclDot(&rel, pEdge1);
    if (d[2] >= radius) {
        return FALSE;
    }

    RPBowKclPoint* pEdge2 = &pKcl->pNormals[pPrism->edge2];
    d[3] = KclDot(&rel, pEdge2) - pPrism->height;
    if (d[3] >= radius) {
        return FALSE;
    }

    const RPBowKclPoint* pFace = &pKcl->pNormals[pPrism->faceIndex];
    d[0] = KclDot(&rel, pFace);
    depth = radius - d[0];
    // A floor may be deeper in the sphere than a wall
    if (pFace->y > 0.1f) {
        if (depth < 0.0f || depth > 1.8f * pKcl->thickness) {
            return FALSE;
        }
    } else {
        if (depth < 0.0f || depth > pKcl->thickness) {
            return FALSE;
        }
    }

    // Take the edge that the center is farthest outside of. Outside of none,
    // the sphere touches the face itself.
    if (d[1] > d[2]) {
        if (!(d[1] > d[3])) {
            goto outer2;
        }
        goto outer0;
    } else {
        if (!(d[2] > d[3])) {
            goto outer2;
        }
        goto outer1;
    }

outer0:
    if (d[1] <= 0.0f) {
        goto hit;
    }
    // The center can be nearest to this edge, or to the corner between it and
    // the second farthest edge
    if (d[2] > d[3]) {
        cos = KclDot(pEdge0, pEdge1);
        if (!(cos * d[1] > d[2])) {
            goto corner01;
        }
        goto edge0;
    } else {
        cos = KclDot(pEdge0, pEdge2);
        if (!(cos * d[1] > d[3])) {
            goto corner20;
        }
        goto edge0;
    }

outer1:
    if (d[2] <= 0.0f) {
        goto hit;
    }
    if (d[3] > d[1]) {
        cos = KclDot(pEdge1, pEdge2);
        if (!(cos * d[2] > d[3])) {
            goto corner12;
        }
        goto edge1;
    } else {
        cos = KclDot(pEdge1, pEdge0);
        if (!(cos * d[2] > d[1])) {
            goto corner01;
        }
        goto edge1;
    }

outer2:
    if (d[3] <= 0.0f) {
        goto hit;
    }
    if (d[1] > d[2]) {
        cos = KclDot(pEdge2, pEdge0);
        if (!(cos * d[3] > d[1])) {
            goto corner20;
        }
        goto edge2;
    } else {
        cos = KclDot(pEdge2, pEdge1);
        if (!(cos * d[3] > d[2])) {
            goto corner12;
        }
        goto edge2;
    }

    // The sphere touches an edge between its corners. It does not count when
    // the center is farther outside of the edge than above the face.
edge0:
    if (d[1] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[1] * d[1];
    goto check;

edge1:
    if (d[2] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[2] * d[2];
    goto check;

edge2:
    if (d[3] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[3] * d[3];
    goto check;

    // The sphere touches a corner. rel becomes the way from the corner to the
    // center, in the plane of the face.
corner01: {
    f32 t = (cos * d[2] - d[1]) / (cos * cos - 1.0f);
    f32 s = d[2] - t * cos;
    rel.x = t * pEdge0->x + s * pEdge1->x;
    rel.y = t * pEdge0->y + s * pEdge1->y;
    rel.z = t * pEdge0->z + s * pEdge1->z;
    goto corner;
}

corner12: {
    f32 t = (cos * d[3] - d[2]) / (cos * cos - 1.0f);
    f32 s = d[3] - t * cos;
    rel.x = t * pEdge1->x + s * pEdge2->x;
    rel.y = t * pEdge1->y + s * pEdge2->y;
    rel.z = t * pEdge1->z + s * pEdge2->z;
    goto corner;
}

corner20: {
    f32 t = (cos * d[1] - d[3]) / (cos * cos - 1.0f);
    f32 s = d[1] - t * cos;
    rel.x = t * pEdge2->x + s * pEdge0->x;
    rel.y = t * pEdge2->y + s * pEdge0->y;
    rel.z = t * pEdge2->z + s * pEdge0->z;
}

corner: {
    f32 lenSq = rel.x * rel.x + rel.y * rel.y + rel.z * rel.z;
    f32 len = sqrtf(lenSq);
    if (len > d[0] || len >= radius) {
        return FALSE;
    }
    sq = radiusSq - lenSq;
}

check:
    depth = sqrtf(sq) - d[0];
    if (depth < 0.0f) {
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
        pHits[*pNum].depth = depth;
        pHits[*pNum].attribute = pPrism->attribute;
        pHits[*pNum].pPrism = pPrism;
    }

    (*pNum)++;
    return TRUE;
}

/**
 * @brief Tests a sphere against one triangle that is not in a mesh
 *
 * It works like RPBowKColTestPrism. The largest depth is always 1.8.
 *
 * @param[out] pHit Contact, written only if the sphere touches the triangle.
 * The attribute is 0, and pPrism is not set.
 * @param pPos Center of the sphere
 * @param pVertex Corner of the triangle
 * @param pFace Normal of the face
 * @param pEdge0 Outward normal of an edge at the corner
 * @param pEdge2 Outward normal of the edge opposite the corner
 * @param pEdge1 Outward normal of the other edge at the corner
 * @param radius Radius of the sphere
 * @param height Distance from the corner to the opposite edge
 * @return Whether the sphere touches the triangle
 */
BOOL RPBowKColTestTriangle(RPBowKclContact* pHit, const RPBowKclPoint* pPos,
                           const RPBowKclPoint* pVertex,
                           const RPBowKclPoint* pFace,
                           const RPBowKclPoint* pEdge0,
                           const RPBowKclPoint* pEdge2,
                           const RPBowKclPoint* pEdge1, f32 radius,
                           f32 height) {
    f32 radiusSq = radius * radius;

    RPBowKclPoint rel;
    // Height above the face, then the distance outside of each edge
    f32 d[4];
    f32 depth;
    f32 cos;
    f32 sq;

    rel.x = pPos->x - pVertex->x;
    rel.y = pPos->y - pVertex->y;
    rel.z = pPos->z - pVertex->z;

    KclDot(&d[1], &rel, pEdge0);
    if (d[1] >= radius) {
        return FALSE;
    }

    KclDot(&d[2], &rel, pEdge1);
    if (d[2] >= radius) {
        return FALSE;
    }

    KclDot(&d[3], &rel, pEdge2);
    d[3] -= height;
    if (d[3] >= radius) {
        return FALSE;
    }

    KclDot(&d[0], &rel, pFace);
    depth = radius - d[0];
    if (depth < 0.0f || depth > 1.8f) {
        return FALSE;
    }

    // Take the edge that the center is farthest outside of. Outside of none,
    // the sphere touches the face itself.
    if (d[1] > d[2]) {
        if (!(d[1] > d[3])) {
            goto outer2;
        }
        goto outer0;
    } else {
        if (!(d[2] > d[3])) {
            goto outer2;
        }
        goto outer1;
    }

outer0:
    if (d[1] <= 0.0f) {
        goto hit;
    }
    // The center can be nearest to this edge, or to the corner between it and
    // the second farthest edge
    if (d[2] > d[3]) {
        cos = KclDot(pEdge0, pEdge1);
        if (!(cos * d[1] > d[2])) {
            goto corner01;
        }
        goto edge0;
    } else {
        cos = KclDot(pEdge0, pEdge2);
        if (!(cos * d[1] > d[3])) {
            goto corner20;
        }
        goto edge0;
    }

outer1:
    if (d[2] <= 0.0f) {
        goto hit;
    }
    if (d[3] > d[1]) {
        cos = KclDot(pEdge1, pEdge2);
        if (!(cos * d[2] > d[3])) {
            goto corner12;
        }
        goto edge1;
    } else {
        cos = KclDot(pEdge1, pEdge0);
        if (!(cos * d[2] > d[1])) {
            goto corner01;
        }
        goto edge1;
    }

outer2:
    if (d[3] <= 0.0f) {
        goto hit;
    }
    if (d[1] > d[2]) {
        cos = KclDot(pEdge2, pEdge0);
        if (!(cos * d[3] > d[1])) {
            goto corner20;
        }
        goto edge2;
    } else {
        cos = KclDot(pEdge2, pEdge1);
        if (!(cos * d[3] > d[2])) {
            goto corner12;
        }
        goto edge2;
    }

    // The sphere touches an edge between its corners. It does not count when
    // the center is farther outside of the edge than above the face.
edge0:
    if (d[1] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[1] * d[1];
    goto check;

edge1:
    if (d[2] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[2] * d[2];
    goto check;

edge2:
    if (d[3] > d[0]) {
        return FALSE;
    }
    sq = radiusSq - d[3] * d[3];
    goto check;

    // The sphere touches a corner. rel becomes the way from the corner to the
    // center, in the plane of the face.
corner01: {
    f32 t = (cos * d[2] - d[1]) / (cos * cos - 1.0f);
    f32 s = d[2] - t * cos;
    rel.x = t * pEdge0->x + s * pEdge1->x;
    rel.y = t * pEdge0->y + s * pEdge1->y;
    rel.z = t * pEdge0->z + s * pEdge1->z;
    goto corner;
}

corner12: {
    f32 t = (cos * d[3] - d[2]) / (cos * cos - 1.0f);
    f32 s = d[3] - t * cos;
    rel.x = t * pEdge1->x + s * pEdge2->x;
    rel.y = t * pEdge1->y + s * pEdge2->y;
    rel.z = t * pEdge1->z + s * pEdge2->z;
    goto corner;
}

corner20: {
    f32 t = (cos * d[1] - d[3]) / (cos * cos - 1.0f);
    f32 s = d[1] - t * cos;
    rel.x = t * pEdge2->x + s * pEdge0->x;
    rel.y = t * pEdge2->y + s * pEdge0->y;
    rel.z = t * pEdge2->z + s * pEdge0->z;
}

corner: {
    f32 lenSq = rel.x * rel.x + rel.y * rel.y + rel.z * rel.z;
    f32 len = sqrtf(lenSq);
    if (len > d[0] || len >= radius) {
        return FALSE;
    }
    sq = radiusSq - lenSq;
}

check:
    depth = sqrtf(sq) - d[0];
    if (depth < 0.0f) {
        return FALSE;
    }

hit:
    pHit->pos.x = pVertex->x;
    pHit->pos.y = pVertex->y;
    pHit->pos.z = pVertex->z;
    pHit->face.x = pFace->x;
    pHit->face.y = pFace->y;
    pHit->face.z = pFace->z;
    pHit->depth = depth;
    pHit->attribute = 0;
    return TRUE;
}

} // extern "C"
