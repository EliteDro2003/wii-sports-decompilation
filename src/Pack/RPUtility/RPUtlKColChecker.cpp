#include <Pack/RPUtility/RPUtlCollisionChecker.h>

// NOTE: No official symbols exist for this class. Names are guesses.

static inline f32 Dot(const nw4r::math::_VEC3* pA,
                      const nw4r::math::_VEC3* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

RPUtlCollisionChecker::RPUtlCollisionChecker() : mpKcl(NULL) {}

/**
 * @brief Turns the offsets in a KCL header into pointers, in place
 *
 * @param pFile KCL file
 */
void RPUtlCollisionChecker::Init(RPUtlKclHeader* pFile) {
    mpKcl = pFile;
    mpKcl->pPositions = reinterpret_cast<nw4r::math::VEC3*>(
        reinterpret_cast<u32>(mpKcl) +
        reinterpret_cast<u32>(mpKcl->pPositions));
    mpKcl->pNormals = reinterpret_cast<nw4r::math::VEC3*>(
        reinterpret_cast<u32>(mpKcl) + reinterpret_cast<u32>(mpKcl->pNormals));
    mpKcl->pPrisms = reinterpret_cast<RPUtlKclPrism*>(
        reinterpret_cast<u32>(mpKcl) + reinterpret_cast<u32>(mpKcl->pPrisms));
    mpKcl->pBlocks = reinterpret_cast<u8*>(
        reinterpret_cast<u32>(mpKcl) + reinterpret_cast<u32>(mpKcl->pBlocks));
}

/**
 * @brief Finds the prism list of the octree block that holds a position
 * @details The list pointer starts one entry before the first prism.
 *
 * @return Whether the position is inside the collision area
 */
BOOL RPUtlCollisionChecker::FindBlock(const nw4r::math::VEC3* pPos) {
    RPUtlKclHeader* pKcl = mpKcl;

    u32 x = (s32)(pPos->x - pKcl->areaMin.x);
    if (x & pKcl->maskX) {
        return FALSE;
    }

    u32 y = (s32)(pPos->y - pKcl->areaMin.y);
    if (y & pKcl->maskY) {
        return FALSE;
    }

    u32 z = (s32)(pPos->z - pKcl->areaMin.z);
    if (z & pKcl->maskZ) {
        return FALSE;
    }

    // Go down from the root block. A negative entry marks a prism list, any
    // other entry is the offset of eight smaller blocks.
    u32 shift = pKcl->blockShift;
    u8* pBlock = pKcl->pBlocks;
    u32 offset = ((z >> shift) << pKcl->zShift | (y >> shift) << pKcl->yShift |
                  x >> shift) *
                 4;

    s32 next;
    while ((next = *reinterpret_cast<s32*>(pBlock + offset)) >= 0) {
        shift--;
        pBlock += next;
        offset = (((z >> shift) & 1) << 2 | ((y >> shift) & 1) << 1 |
                  ((x >> shift) & 1)) *
                 4;
    }

    mpPrismList = reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF));
    return TRUE;
}

/**
 * @brief Tests whether a point is inside the current prism
 *
 * @param pPoint Point
 * @param[out] pHit Hit information. The depth can change without a hit.
 */
BOOL RPUtlCollisionChecker::TestPoint(nw4r::math::_VEC3* pPoint,
                                      Hit* pHit) {
    RPUtlKclHeader* pKcl = mpKcl;
    RPUtlKclPrism* pPrism = &pKcl->pPrisms[*mpPrismList];
    nw4r::math::VEC3* pVertex = &pKcl->pPositions[pPrism->posIndex];
    nw4r::math::VEC3 d;
    d.x = pPoint->x - pVertex->x;
    d.y = pPoint->y - pVertex->y;
    d.z = pPoint->z - pVertex->z;
    nw4r::math::VEC3* pNormals = pKcl->pNormals;

    // Outside one of the three edges
    if (Dot(&d, &pNormals[pPrism->edge0]) > 0.0f) {
        return FALSE;
    }

    if (Dot(&d, &pNormals[pPrism->edge1]) > 0.0f) {
        return FALSE;
    }

    if (Dot(&d, &pNormals[pPrism->edge2]) > pPrism->height) {
        return FALSE;
    }

    // Above the face or too deep
    nw4r::math::VEC3* pFace = &pNormals[pPrism->faceIndex];
    pHit->depth = -d.x * pFace->x - d.y * pFace->y - d.z * pFace->z;
    if (pHit->depth < 0.0f || pHit->depth > mpKcl->thickness) {
        return FALSE;
    }

    pHit->normal.x = pFace->x;
    pHit->normal.y = pFace->y;
    pHit->normal.z = pFace->z;
    pHit->attribute = pPrism->attribute;
    pHit->pos.x = pPoint->x;
    pHit->pos.y = pPoint->y;
    pHit->pos.z = pPoint->z;
    return TRUE;
}

/**
 * @brief Finds the next prism whose face the sphere touches
 *
 * @param[out] pHit Hit information. The contact point stays unset. The depth
 * can change without a hit.
 * @return Whether a prism was found
 */
BOOL RPUtlCollisionChecker::NextSphere(Hit* pHit) {
    while (*++mpPrismList != 0) {
        RPUtlKclPrism* pPrism = &mpKcl->pPrisms[*mpPrismList];
        nw4r::math::VEC3* pVertex = &mpKcl->pPositions[pPrism->posIndex];
        nw4r::math::VEC3 d;
        d.x = mSpherePos.x - pVertex->x;
        d.y = mSpherePos.y - pVertex->y;
        d.z = mSpherePos.z - pVertex->z;
        // Distances of the center: [0] above the face, [1] to [3] beyond the
        // three edges
        f32 dist[4];
        nw4r::math::VEC3* pNormals = mpKcl->pNormals;

        nw4r::math::VEC3* pN0 = &pNormals[pPrism->edge0];
        dist[1] = d.x * pN0->x + d.y * pN0->y + d.z * pN0->z;
        if (dist[1] >= mRadius) {
            continue;
        }

        nw4r::math::VEC3* pN1 = &pNormals[pPrism->edge1];
        dist[2] = d.x * pN1->x + d.y * pN1->y + d.z * pN1->z;
        if (dist[2] >= mRadius) {
            continue;
        }

        nw4r::math::VEC3* pN2 = &pNormals[pPrism->edge2];
        dist[3] = d.x * pN2->x + d.y * pN2->y + d.z * pN2->z - pPrism->height;
        if (dist[3] >= mRadius) {
            continue;
        }

        nw4r::math::VEC3* pFace = &pNormals[pPrism->faceIndex];
        dist[0] = d.x * pFace->x + d.y * pFace->y + d.z * pFace->z;

        pHit->depth = mRadius - dist[0];
        if (pHit->depth < 0.0f || pHit->depth > mpKcl->thickness) {
            continue;
        }

        // Find the edge that the center is furthest beyond
        f32 c;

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

        // Beyond no edge: the face itself is nearest. Otherwise compare with
        // the second furthest edge (c is the cosine between both edge normals):
        // the nearest point is on one edge (single) or in the corner between
        // both (pair).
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

        // Nearest to an edge. It counts only when the center is at least as far
        // above the face as it is beyond the edge.
    single0:
        if (dist[1] > dist[0]) {
            continue;
        }
        pHit->depth = mRadiusSq - dist[1] * dist[1];
        goto calc;

    single1:
        if (dist[2] > dist[0]) {
            continue;
        }
        pHit->depth = mRadiusSq - dist[2] * dist[2];
        goto calc;

    single2:
        if (dist[3] > dist[0]) {
            continue;
        }
        pHit->depth = mRadiusSq - dist[3] * dist[3];
        goto calc;

        // Nearest to a corner: d becomes the vector from the corner to the
        // center, within the plane of the face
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
        f32 len = nw4r::math::FSqrt(lenSq);
        if (len > dist[0] || len >= mRadius) {
            continue;
        }
        pHit->depth = mRadiusSq - lenSq;
    }

        // Depth of the sphere below the face at that edge or corner
    calc:
        pHit->depth = nw4r::math::FSqrt(pHit->depth) - dist[0];
        if (pHit->depth < 0.0f) {
            continue;
        }

    inside:
        pHit->normal.x = pFace->x;
        pHit->normal.y = pFace->y;
        pHit->normal.z = pFace->z;
        pHit->attribute = pPrism->attribute;
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Finds the next prism whose face the segment crosses
 */
BOOL RPUtlCollisionChecker::NextSegment(Hit* pHit) {
    while (*++mpPrismList != 0) {
        if (TestSegment(&mSegment, pHit)) {
            return TRUE;
        }
    }

    return FALSE;
}

/**
 * @brief Tests whether a segment crosses the face of the current prism
 * @details The direction of the crossing does not matter.
 *
 * @param pSegment Segment
 * @param[out] pHit Hit information. The position is the crossing point.
 */
BOOL RPUtlCollisionChecker::TestSegment(Segment* pSegment, Hit* pHit) {
    RPUtlKclHeader* pKcl = mpKcl;
    RPUtlKclPrism* pPrism = &pKcl->pPrisms[*mpPrismList];
    nw4r::math::VEC3* pVertex = &pKcl->pPositions[pPrism->posIndex];
    nw4r::math::VEC3* pFace = &pKcl->pNormals[pPrism->faceIndex];

    // Both ends relative to the first corner of the prism
    f32 depth;
    nw4r::math::VEC3 a;
    a.x = pSegment->start.x - pVertex->x;
    a.y = pSegment->start.y - pVertex->y;
    a.z = pSegment->start.z - pVertex->z;
    nw4r::math::VEC3 b;
    b.x = a.x + pSegment->dir.x;
    b.y = a.y + pSegment->dir.y;
    b.z = a.z + pSegment->dir.z;

    nw4r::math::VEC3* pA = &a;
    nw4r::math::VEC3* pB = &b;
    f32 da = a.x * pFace->x + a.y * pFace->y + a.z * pFace->z;
    f32 db = b.x * pFace->x + b.y * pFace->y + b.z * pFace->z;

    // Make a the lower end
    if (da > db) {
        nw4r::math::VEC3 tmp = *pA;
        *pA = *pB;
        *pB = tmp;

        f32 t = da;
        da = db;
        db = t;
    }

    // Both ends are on the same side of the face
    if (da >= 0.0f) {
        return FALSE;
    }

    if (db <= 0.0f) {
        return FALSE;
    }

    // Crossing point, which must be inside the three edges
    f32 t = -da / (db - da);
    f32 len = db - da;
    nw4r::math::VEC3 p;
    p.x = a.x + t * (b.x - a.x);
    p.y = a.y + t * (b.y - a.y);
    p.z = a.z + t * (b.z - a.z);

    nw4r::math::VEC3* pEdge0 = &pKcl->pNormals[pPrism->edge0];
    if ((p.x * pEdge0->x + p.y * pEdge0->y + p.z * pEdge0->z) > 0.0f) {
        return FALSE;
    }

    nw4r::math::VEC3* pEdge1 = &pKcl->pNormals[pPrism->edge1];
    if ((p.x * pEdge1->x + p.y * pEdge1->y + p.z * pEdge1->z) > 0.0f) {
        return FALSE;
    }

    nw4r::math::VEC3* pEdge2 = &pKcl->pNormals[pPrism->edge2];
    if ((p.x * pEdge2->x + p.y * pEdge2->y + p.z * pEdge2->z) - pPrism->height >
        0.0f) {
        return FALSE;
    }

    // Depth of the lower end. When that end is beyond an edge, take the depth
    // at the place where the segment leaves the prism over this edge. The first
    // such edge counts.
    depth = -da;
    f32 da2;
    if ((da2 = (a.x * pEdge0->x + a.y * pEdge0->y + a.z * pEdge0->z)) > 0.0f) {
        f32 db2 = (b.x * pEdge0->x + b.y * pEdge0->y + b.z * pEdge0->z);
        depth = -db - db2 * len / (da2 - db2);
    } else if ((da2 = (a.x * pEdge1->x + a.y * pEdge1->y + a.z * pEdge1->z)) >
               0.0f) {
        f32 db2 = (b.x * pEdge1->x + b.y * pEdge1->y + b.z * pEdge1->z);
        depth = -db - db2 * len / (da2 - db2);
    } else if ((da2 = (a.x * pEdge2->x + a.y * pEdge2->y + a.z * pEdge2->z) -
                      pPrism->height) > 0.0f) {
        f32 db2 = (b.x * pEdge2->x + b.y * pEdge2->y + b.z * pEdge2->z) -
                  pPrism->height;
        depth = -db - db2 * len / (da2 - db2);
    }

    pHit->depth = depth;
    pHit->normal.x = pFace->x;
    pHit->normal.y = pFace->y;
    pHit->normal.z = pFace->z;
    pHit->attribute = pPrism->attribute;
    pHit->pos.x = p.x + pVertex->x;
    pHit->pos.y = p.y + pVertex->y;
    pHit->pos.z = p.z + pVertex->z;
    return TRUE;
}

/**
 * @brief Starts a search for the prisms near a sphere
 * @details Only the block that holds the center is searched.
 *
 * @param pPos Sphere center
 * @param radius Sphere radius
 * @return Whether the center is inside the collision area
 */
BOOL RPUtlCollisionChecker::SetSphere(const nw4r::math::VEC3* pPos,
                                      f32 radius) {
    if (!FindBlock(pPos)) {
        return FALSE;
    }

    mSpherePos.x = pPos->x;
    mSpherePos.y = pPos->y;
    mSpherePos.z = pPos->z;
    mRadius = radius;
    mRadiusSq = radius * radius;
    mType = EType_Sphere;
    return TRUE;
}

/**
 * @brief Starts a search for the prisms that hold a corner of a box
 * @details Only the block that holds the center is searched.
 *
 * @param pPos Box center
 * @param pAxes Box axes (three vectors)
 * @param pSize Full size of the box along each axis
 * @return Whether the center is inside the collision area
 */
BOOL RPUtlCollisionChecker::SetBox(const nw4r::math::VEC3* pPos,
                                   const nw4r::math::VEC3* pAxes,
                                   const nw4r::math::VEC3* pSize) {
    if (!FindBlock(pPos)) {
        return FALSE;
    }

    nw4r::math::VEC3 half;
    half.x = pSize->x * 0.5f;
    half.y = pSize->y * 0.5f;
    half.z = pSize->z * 0.5f;

    f32 axX = pAxes[0].x * half.x;
    f32 axY = pAxes[0].y * half.x;
    f32 axZ = pAxes[0].z * half.x;
    f32 ayX = pAxes[1].x * half.y;
    f32 ayY = pAxes[1].y * half.y;
    f32 ayZ = pAxes[1].z * half.y;
    f32 azX = pAxes[2].x * half.z;
    f32 azY = pAxes[2].y * half.z;
    f32 azZ = pAxes[2].z * half.z;

    mBoxCorners[0].start.x = pPos->x - axX + ayX + azX;
    mBoxCorners[0].start.y = pPos->y - axY + ayY + azY;
    mBoxCorners[0].start.z = pPos->z - axZ + ayZ + azZ;
    mBoxCorners[1].start.x = pPos->x + axX + ayX + azX;
    mBoxCorners[1].start.y = pPos->y + axY + ayY + azY;
    mBoxCorners[1].start.z = pPos->z + axZ + ayZ + azZ;
    mBoxCorners[2].start.x = pPos->x + axX + ayX - azX;
    mBoxCorners[2].start.y = pPos->y + axY + ayY - azY;
    mBoxCorners[2].start.z = pPos->z + axZ + ayZ - azZ;
    mBoxCorners[3].start.x = pPos->x - axX + ayX - azX;
    mBoxCorners[3].start.y = pPos->y - axY + ayY - azY;
    mBoxCorners[3].start.z = pPos->z - axZ + ayZ - azZ;
    mBoxCorners[4].start.x = pPos->x - axX - ayX + azX;
    mBoxCorners[4].start.y = pPos->y - axY - ayY + azY;
    mBoxCorners[4].start.z = pPos->z - axZ - ayZ + azZ;
    mBoxCorners[5].start.x = pPos->x + axX - ayX + azX;
    mBoxCorners[5].start.y = pPos->y + axY - ayY + azY;
    mBoxCorners[5].start.z = pPos->z + axZ - ayZ + azZ;
    mBoxCorners[6].start.x = pPos->x + axX - ayX - azX;
    mBoxCorners[6].start.y = pPos->y + axY - ayY - azY;
    mBoxCorners[6].start.z = pPos->z + axZ - ayZ - azZ;
    mBoxCorners[7].start.x = pPos->x - axX - ayX - azX;
    mBoxCorners[7].start.y = pPos->y - axY - ayY - azY;
    mBoxCorners[7].start.z = pPos->z - axZ - ayZ - azZ;

    mType = EType_Box;
    mpPrismList++;
    mCornerIdx = 7;
    return TRUE;
}

/**
 * @brief Finds the next prism that the shape touches
 * @details A box gives one hit per corner and prism.
 *
 * @param[out] pHit Hit information
 * @return Whether a prism was found
 */
BOOL RPUtlCollisionChecker::Next(Hit* pHit) {
    switch (mType) {
    case EType_Sphere: {
        return NextSphere(pHit);
    }
    case EType_Point: {
        while (*++mpPrismList != 0) {
            if (TestPoint(&mPoint, pHit)) {
                return TRUE;
            }
        }
        return FALSE;
    }
    case EType_Segment: {
        return NextSegment(pHit);
    }
    case EType_Box: {
        while (*mpPrismList != 0) {
            while (mCornerIdx >= 0) {
                mPoint = mBoxCorners[mCornerIdx].start;
                BOOL hit = TestPoint(&mPoint, pHit);
                mCornerIdx--;
                if (hit) {
                    return TRUE;
                }
            }

            mCornerIdx = 7;
            mpPrismList++;
        }
        return FALSE;
    }
    }

    return FALSE;
}
