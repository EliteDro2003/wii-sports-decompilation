#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlKcl.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// Collision tests of Boxing between spheres, planes and KCL models.

/**
 * @brief Object that holds a KCL collision model
 */
struct RPUtlKclOwner {
    char unk0[0x44];      // at 0x0, not used here
    RPUtlKclHeader* pKcl; // at 0x44
};

//! Result of the current test, passed to OnHit of both colliders
RPUtlColliderHit gColliderHit;
//! Contact point relative to the center of each collider (0: A, 1: B)
nw4r::math::VEC3 gColliderContactPos[2] = {nw4r::math::VEC3(),
                                           nw4r::math::VEC3()};

static inline f32 Dot(const nw4r::math::VEC3* pA,
                      const nw4r::math::VEC3* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline void Dot(f32* pOut, const nw4r::math::VEC3* pA,
                       const nw4r::math::VEC3* pB) {
    *pOut = pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

/**
 * @brief Swaps the contact points of both colliders
 */
static inline void SwapContactPos() {
    nw4r::math::VEC3 tmp = gColliderContactPos[0];
    gColliderContactPos[0] = gColliderContactPos[1];
    gColliderContactPos[1] = tmp;
}

/**
 * @brief Tests a sphere against one prism
 *
 * @param pKcl Collision header
 * @param pPrism Prism to test
 * @param pCenter Sphere center
 * @param radius Sphere radius
 * @param[out] pDepth Penetration depth
 * @param[out] ppNormal Face normal
 * @return Whether the sphere touches the prism
 */
static int TestPrism(const RPUtlKclHeader* pKcl, RPUtlKclPrism* pPrism,
                     nw4r::math::VEC3* pCenter, f32 radius,
                     f32* pDepth, nw4r::math::VEC3** ppNormal) {
    f32 r2 = radius * radius;
    nw4r::math::VEC3* pPos = &pKcl->pPositions[pPrism->posIndex];
    nw4r::math::VEC3 d;
    d.x = pCenter->x - pPos->x;
    d.y = pCenter->y - pPos->y;
    d.z = pCenter->z - pPos->z;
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
    f32 len = nw4r::math::FSqrt(lenSq);
    if (len > dist[0] || len >= radius) {
        return 0;
    }
    sq = r2 - lenSq;
}

// Depth of the sphere below the face at that edge or corner
calc:
    depth = nw4r::math::FSqrt(sq) - dist[0];
    if (depth < 0.0f) {
        return 0;
    }

inside:
    *pDepth = depth;
    *ppNormal = pFace;
    return 1;
}

/**
 * @brief Called when two colliders are too far apart for a test
 *
 * @param pDiff Vector from the first to the second collider
 * @param pGap Distance between their extents per axis (negative: overlap)
 */
void RPUtlCollider::OnSeparate(nw4r::math::VEC3* /* pDiff */,
                               nw4r::math::VEC3* /* pGap */) {}

/**
 * @brief Tests two spheres against each other
 * @note Name is a guess. Inlined.
 *
 * @param pA First sphere
 * @param pB Second sphere
 * @param dx, dy, dz Vector from pA to pB
 */
static inline void CollideSphere(RPUtlCollider* pA, RPUtlCollider* pB, f32 dx,
                                 f32 dy, f32 dz) {
    f32 radius = pA->mRadius + pB->mRadius;
    f32 distSq = dx * dx + dy * dy + dz * dz;
    if (0.0f < distSq && distSq < radius * radius) {
        f32 inv = 1.0f / nw4r::math::FSqrt(distSq);
        nw4r::math::VEC3Scale(&gColliderHit.normal, &gColliderHit.diff,
                              -radius * inv + 1.0f);
        nw4r::math::VEC3Scale(&gColliderContactPos[0], &gColliderHit.diff,
                              pA->mRadius * inv);
        nw4r::math::VEC3Scale(&gColliderContactPos[1], &gColliderHit.diff,
                              -pB->mRadius * inv);
        gColliderHit.hit = TRUE;
    }
}

/**
 * @brief Tests two colliders against each other and pushes them apart
 * @details On a hit it calls OnHit of both colliders. The stored normal is the
 * whole push that moves A out of B, not a unit vector.
 *
 * Boxing passes planes only as B, and it has no KCL colliders. The cases for a
 * plane or a KCL model as A do not look right (the signs differ from those for
 * B), but the game never reaches them.
 *
 * @param pA First collider
 * @param pB Second collider
 * @param step Share of the push that A takes. B takes the rest: 1 moves only A,
 * 0 moves only B.
 * @return 1 on a hit, 0 without a hit, 3 when the extents do not overlap
 */
int RPUtlCollider::Collide(RPUtlCollider* pA, RPUtlCollider* pB, f32 step) {
    RPUtlColliderHit* pHit = &gColliderHit;
    nw4r::math::VEC3* pDiff = &pHit->diff;

    f32 dz;
    f32 dy;
    f32 dx;
    dx = pB->mPos.x - pA->mPos.x;
    pDiff->x = dx;
    dy = pB->mPos.y - pA->mPos.y;
    pDiff->y = dy;
    dz = pB->mPos.z - pA->mPos.z;
    pDiff->z = dz;

    // Compare the bounding boxes first
    nw4r::math::VEC3 gap(
        __fabsf(dx) - (pB->mExtent.x + pA->mExtent.x),
        __fabsf(dy) - (pB->mExtent.y + pA->mExtent.y),
        __fabsf(dz) - (pB->mExtent.z + pA->mExtent.z));

    if (gap.x > 0.0f || gap.y > 0.0f || gap.z > 0.0f) {
        pA->OnSeparate(pDiff, &gap);
        // MATCH: neg is never used, but the original computes it. B gets the
        // vector from A to B as well.
        nw4r::math::VEC3 neg = -*pDiff;
        pB->OnSeparate(pDiff, &gap);
        return 3;
    }

    gColliderHit.hit = FALSE;
    gColliderContactPos[0].x = gColliderContactPos[0].y =
        gColliderContactPos[0].z = gColliderContactPos[1].x =
            gColliderContactPos[1].y = gColliderContactPos[1].z = 0.0f;

    // Exact test for each pair of shapes. It fills gColliderHit and
    // gColliderContactPos.
    switch (pB->mType) {
    case EType_Sphere: {
        switch (pA->mType) {
        case EType_Sphere: {
            CollideSphere(pA, pB, dx, dy, dz);
            break;
        }
        case EType_Kcl: {
            pB->CollideKcl(*pDiff, pB->mRadius,
                           reinterpret_cast<RPUtlKclOwner*>(pA));
            SwapContactPos();
            break;
        }
        case EType_Plane: {
            nw4r::math::VEC3* pNormal = pA->GetPlaneNormal();
            f32 depth = -nw4r::math::VEC3Dot(pNormal, &pB->mPos) - pB->mRadius;
            if (depth < 0.0f) {
                nw4r::math::VEC3Scale(&gColliderHit.normal, pNormal, -depth);
                nw4r::math::VEC3Scale(&gColliderContactPos[0], pNormal,
                                      -pB->mRadius);
                gColliderHit.hit = TRUE;
            }
            nw4r::math::VEC3 tmp = gColliderContactPos[0];
            gColliderContactPos[0] = gColliderContactPos[1];
            gColliderContactPos[1] = tmp;
            break;
        }
        }
        break;
    }
    case EType_Kcl: {
        switch (pA->mType) {
        case EType_Sphere:
            pA->CollideKcl(*pDiff, pA->mRadius,
                           reinterpret_cast<RPUtlKclOwner*>(pB));
            break;
        case EType_Kcl:
            break;
        case EType_Plane:
            break;
        }
        break;
    }
    case EType_Plane: {
        switch (pA->mType) {
        case EType_Sphere: {
            nw4r::math::VEC3* pNormal = pB->GetPlaneNormal();
            f32 depth = -nw4r::math::VEC3Dot(pNormal, pDiff) - pA->mRadius;
            if (depth < 0.0f) {
                nw4r::math::VEC3Scale(&gColliderHit.normal, pNormal, -depth);
                nw4r::math::VEC3Scale(&gColliderContactPos[0], pNormal,
                                      -pA->mRadius);
                gColliderHit.hit = TRUE;
            }
            break;
        }
        case EType_Kcl:
            break;
        case EType_Plane:
            break;
        }
        break;
    }
    }

    // Report the hit to both sides and share out the push
    if (gColliderHit.hit == TRUE) {
        gColliderHit.pContactPos = &gColliderContactPos[0];
        pA->OnHit(pB, &gColliderHit, step);
        if (step != 0.0f) {
            pA->AddPush(&gColliderHit.normal, step);
        }

        gColliderHit.diff.x *= -1.0f;
        gColliderHit.diff.y *= -1.0f;
        gColliderHit.diff.z *= -1.0f;
        gColliderHit.pContactPos = &gColliderContactPos[1];
        pB->OnHit(pA, &gColliderHit, step - 1.0f);
        if (step - 1.0f != 0.0f) {
            pB->AddPush(&gColliderHit.normal, step - 1.0f);
        }
        return 1;
    }

    return 0;
}

/**
 * @brief Called on both colliders after a hit, before the push is added
 *
 * @param pOther Other collider
 * @param pHit Result of the test. The vector diff points to the other collider.
 * @param step Share of the push for this collider. It is negative or 0 for the
 * second collider, because the push points away from it to the first one.
 */
void RPUtlCollider::OnHit(RPUtlCollider* /* pOther */,
                          const RPUtlColliderHit* /* pHit */, f32 /* step */) {}

/**
 * @brief Called for each KCL prism that the sphere touches
 *
 * @return 0 or 2 to count the push, 2 or 3 to stop the search
 */
int RPUtlCollider::OnKclHit(RPUtlKclOwner* /* pOwner */,
                            RPUtlKclPrism* /* pPrism */,
                            nw4r::math::VEC3* /* pNormal */, f32 /* depth */) {
    return 0;
}

/**
 * @brief Tests the sphere against a KCL collision model
 * @details Only the octree block that holds the center is searched. The push
 * combines the strongest ones in each direction. The game never calls it,
 * because it has no KCL collider.
 *
 * @param rPos Vector from the sphere to the model
 * @param rRadius Sphere radius
 * @param pOwner Object that holds the collision model
 */
void RPUtlCollider::CollideKcl(const nw4r::math::VEC3& rPos,
                               const f32& rRadius, RPUtlKclOwner* pOwner) {
    // Lowest and highest push per axis
    nw4r::math::VEC3 bounds[2];
    RPUtlKclHeader* pKcl = pOwner->pKcl;
    nw4r::math::VEC3 pos(-rPos.x, -rPos.y, -rPos.z);
    nw4r::math::VEC3* pPos = &pos;
    nw4r::math::VEC3* pNormal;
    f32 depth;

    bounds[0].x = bounds[0].y = bounds[0].z = bounds[1].x = bounds[1].y =
        bounds[1].z = 0.0f;

    // Find the prism list of the block. Positions outside the area hit nothing.
    u32 x = (s32)(pPos->x - pKcl->areaMin.x);
    if (x & pKcl->maskX) {
        return;
    }

    u32 y = (s32)(pPos->y - pKcl->areaMin.y);
    if (y & pKcl->maskY) {
        return;
    }

    u32 z = (s32)(pPos->z - pKcl->areaMin.z);
    if (z & pKcl->maskZ) {
        return;
    }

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

    u16* pList = reinterpret_cast<u16*>(pBlock + (next & 0x7FFFFFFF));

    // Test the prisms and collect their pushes
    while (*++pList != 0) {
        RPUtlKclPrism* pPrism = &pKcl->pPrisms[*pList];

        if (!TestPrism(pKcl, pPrism, pPos, rRadius, &depth, &pNormal)) {
            continue;
        }

        int result = OnKclHit(pOwner, pPrism, pNormal, depth);

        if (result == 0 || result == 2) {
            f32 px = depth * pNormal->x;
            f32 pz = depth * pNormal->z;
            f32 py = depth * pNormal->y;

            if (px < bounds[0].x) {
                bounds[0].x = px;
            } else if (px > bounds[1].x) {
                bounds[1].x = px;
            }

            if (py < bounds[0].y) {
                bounds[0].y = py;
            } else if (py > bounds[1].y) {
                bounds[1].y = py;
            }

            if (pz < bounds[0].z) {
                bounds[0].z = pz;
            } else if (pz > bounds[1].z) {
                bounds[1].z = pz;
            }

            gColliderHit.hit = TRUE;
        }

        if (result == 2 || result == 3) {
            break;
        }
    }

    // Combine the pushes and derive the contact point from their direction
    if (gColliderHit.hit == TRUE) {
        gColliderHit.normal.x = bounds[0].x + bounds[1].x;
        gColliderHit.normal.y = bounds[0].y + bounds[1].y;
        gColliderHit.normal.z = bounds[0].z + bounds[1].z;

        f32 len = nw4r::math::VEC3Len(&gColliderHit.normal);
        if (len > 0.0f) {
            nw4r::math::VEC3Scale(&gColliderContactPos[0], &gColliderHit.normal,
                                  -rRadius / len);
            gColliderContactPos[1] = gColliderContactPos[0];
        }
    }
}
