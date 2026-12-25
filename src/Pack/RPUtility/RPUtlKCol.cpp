#include <Pack/RPUtility/RPUtlCollisionModel.h>

#include <math.h>

// NOTE: No official symbols exist for this class. Names are guesses.

static inline f32 Dot(const nw4r::math::VEC3* pA,
                      const nw4r::math::VEC3* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline void Dot(f32* pOut, const nw4r::math::VEC3* pA,
                       const nw4r::math::VEC3* pB) {
    *pOut = pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

/**
 * @brief Copies the KCL header and turns the offsets of the copy into pointers
 * @details Only the first call has an effect.
 *
 * @param pFile KCL file. It must stay in memory.
 */
void RPUtlCollisionModel::Init(RPUtlKclHeader* pFile) {
    if (pFile == NULL) {
        return;
    }

    if (mpKcl != NULL) {
        return;
    }

    mpKcl = pFile;
    mKcl = *pFile;
    mpKcl = &mKcl;

    RPUtlKclHeader* pKcl = mpKcl;
    pKcl->pPositions = reinterpret_cast<nw4r::math::VEC3*>(
        reinterpret_cast<u32>(pFile) +
        reinterpret_cast<u32>(pFile->pPositions));
    pKcl->pNormals = reinterpret_cast<nw4r::math::VEC3*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(pFile->pNormals));
    pKcl->pPrisms = reinterpret_cast<RPUtlKclPrism*>(
        reinterpret_cast<u32>(pFile) + reinterpret_cast<u32>(pFile->pPrisms));
    pKcl->pBlocks = reinterpret_cast<u8*>(reinterpret_cast<u32>(pFile) +
                                         reinterpret_cast<u32>(pFile->pBlocks));
}

/**
 * @brief Collects every prism that a sphere touches
 * @details It searches all octree blocks that the bounding cube of the sphere
 * touches. A prism that lies in several blocks can be recorded more than once.
 *
 * @param pContacts Output array
 * @param maxContacts Size of the output array
 * @param pPos Sphere center
 * @param radius Sphere radius
 * @return Number of contacts found (may exceed maxContacts)
 */
int RPUtlCollisionModel::CheckSphere(Contact* pContacts, int maxContacts,
                                     const nw4r::math::VEC3* pPos,
                                     f32 radius) const {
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
    // Bounding cube of the sphere, cut to the collision area
    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    pKcl = mpKcl;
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

    // Walk through the blocks in rows along X. The steps along Y and Z go to
    // the border of the smallest block found.
    z = minZ;
    do {
        stepZ = 1000000;
        y = minY;
        do {
            stepY = 1000000;
            bestLen = 0;
            x = minX;
            do {
                // Go down the octree to the prism list of this block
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

                // Distance to the end of the block on each axis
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
                // Remember the list that reaches furthest along Y
                if (lenY > bestLen && pList[1] != 0) {
                    bestLen = lenY;
                    pBest = pList;
                }

                // The remembered list of the last row is already tested
                if (pList != pPrev) {
                    while (*++pList != 0) {
                        TestPrism(pContacts, &num, maxContacts,
                                  &pKcl->pPrisms[*pList], pPoint, radius);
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
 *
 * @param pContacts Output array
 * @param pNum Number of contacts so far (counts past maxContacts)
 * @param maxContacts Size of the output array
 * @param pPrism Prism to test
 * @param pPos Sphere center
 * @param radius Sphere radius
 * @return Whether the sphere touches the prism
 */
BOOL RPUtlCollisionModel::TestPrism(Contact* pContacts, int* pNum,
                                    int maxContacts, RPUtlKclPrism* pPrism,
                                    nw4r::math::VEC3* pPos, f32 radius) const {
    RPUtlKclHeader* pKcl = mpKcl;
    f32 r2 = radius * radius;
    nw4r::math::VEC3* pVertex = &pKcl->pPositions[pPrism->posIndex];
    nw4r::math::VEC3 d;
    d.x = pPos->x - pVertex->x;
    d.y = pPos->y - pVertex->y;
    d.z = pPos->z - pVertex->z;
    // Distances of the center: [0] above the face, [1] to [3] beyond the three
    // edges
    f32 dist[4];
    nw4r::math::VEC3* pNormals = pKcl->pNormals;

    nw4r::math::VEC3* pN0 = &pNormals[pPrism->edge0];
    Dot(&dist[1], &d, pN0);
    if (dist[1] >= radius) {
        return 0;
    }

    nw4r::math::VEC3* pN1 = &pNormals[pPrism->edge1];
    Dot(&dist[2], &d, pN1);
    if (dist[2] >= radius) {
        return 0;
    }

    nw4r::math::VEC3* pN2 = &pNormals[pPrism->edge2];
    Dot(&dist[3], &d, pN2);
    dist[3] -= pPrism->height;
    if (dist[3] >= radius) {
        return 0;
    }

    nw4r::math::VEC3* pFace = &pNormals[pPrism->faceIndex];
    Dot(&dist[0], &d, pFace);

    f32 depth = radius - dist[0];
    if (depth < 0.0f || depth > pKcl->thickness) {
        return 0;
    }

    // Find the edge that the center is furthest beyond
    f32 c;
    f32 sq;

    if (dist[1] > dist[2]) {
        if (!(dist[1] > dist[3])) {
            goto edge2;
        }
        goto edge0;
    } else {
        if (!(dist[2] > dist[3])) {
            goto edge2;
        }
        goto edge1;
    }

// Beyond no edge: the face itself is nearest. Otherwise compare with the second
// furthest edge (c is the cosine between both edge normals): the nearest point
// is on one edge (single) or in the corner between both (pair).
edge0:
    if (dist[1] <= 0.0f) {
        goto inside;
    }
    if (dist[2] > dist[3]) {
        c = Dot(pN0, pN1);
        if (!(c * dist[1] > dist[2])) {
            goto pair01;
        }
        goto single0;
    } else {
        c = Dot(pN0, pN2);
        if (!(c * dist[1] > dist[3])) {
            goto pair20;
        }
        goto single0;
    }

edge1:
    if (dist[2] <= 0.0f) {
        goto inside;
    }
    if (dist[3] > dist[1]) {
        c = Dot(pN1, pN2);
        if (!(c * dist[2] > dist[3])) {
            goto pair12;
        }
        goto single1;
    } else {
        c = Dot(pN1, pN0);
        if (!(c * dist[2] > dist[1])) {
            goto pair01;
        }
        goto single1;
    }

edge2:
    if (dist[3] <= 0.0f) {
        goto inside;
    }
    if (dist[1] > dist[2]) {
        c = Dot(pN2, pN0);
        if (!(c * dist[3] > dist[1])) {
            goto pair20;
        }
        goto single2;
    } else {
        c = Dot(pN2, pN1);
        if (!(c * dist[3] > dist[2])) {
            goto pair12;
        }
        goto single2;
    }

// Nearest to an edge. It counts only when the center is at least as far above
// the face as it is beyond the edge.
single0:
    if (dist[1] > dist[0]) {
        return 0;
    }
    sq = r2 - dist[1] * dist[1];
    goto calc;

single1:
    if (dist[2] > dist[0]) {
        return 0;
    }
    sq = r2 - dist[2] * dist[2];
    goto calc;

single2:
    if (dist[3] > dist[0]) {
        return 0;
    }
    sq = r2 - dist[3] * dist[3];
    goto calc;

// Nearest to a corner: d becomes the vector from the corner to the center,
// within the plane of the face
{
    f32 t;
    f32 s;

pair01:
    t = (c * dist[2] - dist[1]) / (c * c - 1.0f);
    s = dist[2] - t * c;
    d.x = t * pN0->x + s * pN1->x;
    d.y = t * pN0->y + s * pN1->y;
    d.z = t * pN0->z + s * pN1->z;
    goto pair;

pair12:
    t = (c * dist[3] - dist[2]) / (c * c - 1.0f);
    s = dist[3] - t * c;
    d.x = t * pN1->x + s * pN2->x;
    d.y = t * pN1->y + s * pN2->y;
    d.z = t * pN1->z + s * pN2->z;
    goto pair;

pair20:
    t = (c * dist[1] - dist[3]) / (c * c - 1.0f);
    s = dist[1] - t * c;
    d.x = t * pN2->x + s * pN0->x;
    d.y = t * pN2->y + s * pN0->y;
    d.z = t * pN2->z + s * pN0->z;
}

pair: {
    f32 lenSq = d.x * d.x + d.y * d.y + d.z * d.z;
    f32 len = sqrtf(lenSq);
    if (len > dist[0] || len >= radius) {
        return 0;
    }
    sq = r2 - lenSq;
}

// Depth of the sphere below the face at that edge or corner
calc:
    depth = sqrtf(sq) - dist[0];
    if (depth < 0.0f) {
        return 0;
    }

// Record the contact
inside:
    if (*pNum < maxContacts) {
        pContacts[*pNum].pos.x = pVertex->x;
        pContacts[*pNum].pos.y = pVertex->y;
        pContacts[*pNum].pos.z = pVertex->z;
        pContacts[*pNum].normal.x = pFace->x;
        pContacts[*pNum].normal.y = pFace->y;
        pContacts[*pNum].normal.z = pFace->z;
        pContacts[*pNum].depth = depth;
        pContacts[*pNum].attribute = pPrism->attribute;
    }

    (*pNum)++;
    return TRUE;
}
