#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlKcl.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// TODO: Collide (97.6%) differs only in float registers and scheduling. Tried:
// extents in locals (z, y, x order leaves 6 lines besides registers), Sub, Gap
// and Dot helpers that write through a pointer, and pointer locals or a separate
// scale for the sphere against sphere push.

/**
 * @brief Object that holds a KCL collision model
 */
struct RPUtlKclOwner {
    char unk0[0x44];
    RPUtlKclHeader* pKcl; // at 0x44
};

RPUtlColliderHit lbl_804A4848;
nw4r::math::VEC3 lbl_804A4868[2] = {nw4r::math::VEC3(), nw4r::math::VEC3()};

static inline f32 Dot(const nw4r::math::VEC3* pA,
                      const nw4r::math::VEC3* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline void Dot(f32* pOut, const nw4r::math::VEC3* pA,
                       const nw4r::math::VEC3* pB) {
    *pOut = pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
}

static inline void SwapPush() {
    nw4r::math::VEC3 tmp = lbl_804A4868[0];
    lbl_804A4868[0] = lbl_804A4868[1];
    lbl_804A4868[1] = tmp;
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

void RPUtlCollider::OnSeparate(nw4r::math::VEC3* /* pDiff */,
                               nw4r::math::VEC3* /* pGap */) {}

// NOTE: Name is a guess. Inlined.
static inline void CollideSphere(RPUtlCollider* pA, RPUtlCollider* pB, f32 dx,
                                 f32 dy, f32 dz) {
    f32 radius = pA->mRadius + pB->mRadius;
    f32 distSq = dx * dx + dy * dy + dz * dz;
    if (0.0f < distSq && distSq < radius * radius) {
        f32 inv = 1.0f / nw4r::math::FSqrt(distSq);
        nw4r::math::VEC3Scale(&lbl_804A4848.normal, &lbl_804A4848.diff,
                              -radius * inv + 1.0f);
        nw4r::math::VEC3Scale(&lbl_804A4868[0], &lbl_804A4848.diff, pA->mRadius * inv);
        nw4r::math::VEC3Scale(&lbl_804A4868[1], &lbl_804A4848.diff, -pB->mRadius * inv);
        lbl_804A4848.hit = TRUE;
    }
}

int RPUtlCollider::Collide(RPUtlCollider* pA, RPUtlCollider* pB, f32 step) {
    RPUtlColliderHit* pHit = &lbl_804A4848;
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

    nw4r::math::VEC3 gap(
        __fabsf(dx) - (pB->mExtent.x + pA->mExtent.x),
        __fabsf(dy) - (pB->mExtent.y + pA->mExtent.y),
        __fabsf(dz) - (pB->mExtent.z + pA->mExtent.z));

    if (gap.x > 0.0f || gap.y > 0.0f || gap.z > 0.0f) {
        pA->OnSeparate(pDiff, &gap);
        nw4r::math::VEC3 neg = -*pDiff;
        pB->OnSeparate(pDiff, &gap);
        return 3;
    }

    lbl_804A4848.hit = FALSE;
    lbl_804A4868[0].x = lbl_804A4868[0].y = lbl_804A4868[0].z =
        lbl_804A4868[1].x = lbl_804A4868[1].y = lbl_804A4868[1].z = 0.0f;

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
            SwapPush();
            break;
        }
        case EType_Plane: {
            nw4r::math::VEC3* pNormal = pA->GetPlaneNormal();
            f32 depth = -nw4r::math::VEC3Dot(pNormal, &pB->mPos) - pB->mRadius;
            if (depth < 0.0f) {
                nw4r::math::VEC3Scale(&lbl_804A4848.normal, pNormal, -depth);
                nw4r::math::VEC3Scale(&lbl_804A4868[0], pNormal, -pB->mRadius);
                lbl_804A4848.hit = TRUE;
            }
            nw4r::math::VEC3 tmp = lbl_804A4868[0];
            lbl_804A4868[0] = lbl_804A4868[1];
            lbl_804A4868[1] = tmp;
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
                nw4r::math::VEC3Scale(&lbl_804A4848.normal, pNormal, -depth);
                nw4r::math::VEC3Scale(&lbl_804A4868[0], pNormal, -pA->mRadius);
                lbl_804A4848.hit = TRUE;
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

    if (lbl_804A4848.hit == TRUE) {
        lbl_804A4848.pContactPos = &lbl_804A4868[0];
        pA->OnHit(pB, &lbl_804A4848, step);
        if (step != 0.0f) {
            pA->AddPush(&lbl_804A4848.normal, step);
        }

        lbl_804A4848.diff.x *= -1.0f;
        lbl_804A4848.diff.y *= -1.0f;
        lbl_804A4848.diff.z *= -1.0f;
        lbl_804A4848.pContactPos = &lbl_804A4868[1];
        pB->OnHit(pA, &lbl_804A4848, step - 1.0f);
        if (step - 1.0f != 0.0f) {
            pB->AddPush(&lbl_804A4848.normal, step - 1.0f);
        }
        return 1;
    }

    return 0;
}

void RPUtlCollider::OnHit(RPUtlCollider* /* pOther */,
                          const RPUtlColliderHit* /* pHit */, f32 /* step */) {}

int RPUtlCollider::OnKclHit(RPUtlKclOwner* /* pOwner */,
                            RPUtlKclPrism* /* pPrism */,
                            nw4r::math::VEC3* /* pNormal */, f32 /* depth */) {
    return 0;
}

void RPUtlCollider::CollideKcl(const nw4r::math::VEC3& rPos,
                               const f32& rRadius, RPUtlKclOwner* pOwner) {
    nw4r::math::VEC3 bounds[2];
    RPUtlKclHeader* pKcl = pOwner->pKcl;
    nw4r::math::VEC3 pos(-rPos.x, -rPos.y, -rPos.z);
    nw4r::math::VEC3* pPos = &pos;
    nw4r::math::VEC3* pNormal;
    f32 depth;

    bounds[0].x = bounds[0].y = bounds[0].z = bounds[1].x = bounds[1].y =
        bounds[1].z = 0.0f;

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

            lbl_804A4848.hit = TRUE;
        }

        if (result == 2 || result == 3) {
            break;
        }
    }

    if (lbl_804A4848.hit == TRUE) {
        lbl_804A4848.normal.x = bounds[0].x + bounds[1].x;
        lbl_804A4848.normal.y = bounds[0].y + bounds[1].y;
        lbl_804A4848.normal.z = bounds[0].z + bounds[1].z;

        f32 len = nw4r::math::VEC3Len(&lbl_804A4848.normal);
        if (len > 0.0f) {
            nw4r::math::VEC3Scale(&lbl_804A4868[0], &lbl_804A4848.normal,
                                  -rRadius / len);
            lbl_804A4868[1] = lbl_804A4868[0];
        }
    }
}
