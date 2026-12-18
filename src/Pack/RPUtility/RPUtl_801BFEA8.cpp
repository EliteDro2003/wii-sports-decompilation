#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// TODO: RPUtlCollider::Collide (0x801C01C8) and the empty static initializer
// are not decompiled yet. TestPrism differs only in float register allocation.

/**
 * @brief One KCL collision prism
 */
struct RPUtlKclPrism {
    f32 height;    // at 0x0
    u16 posIndex;  // at 0x4
    u16 faceIndex; // at 0x6
    u16 edge0;     // at 0x8
    u16 edge1;     // at 0xA
    u16 edge2;     // at 0xC
    u16 attribute; // at 0xE
};

/**
 * @brief KCL collision header
 */
struct RPUtlKclHeader {
    nw4r::math::VEC3* pPositions; // at 0x0
    nw4r::math::VEC3* pNormals;   // at 0x4
    RPUtlKclPrism* pPrisms;       // at 0x8
    u8* pBlocks;                  // at 0xC
    f32 thickness;                // at 0x10
    nw4r::math::_VEC3 areaMin;    // at 0x14
    u32 maskX;                    // at 0x20
    u32 maskY;                    // at 0x24
    u32 maskZ;                    // at 0x28
    u32 blockShift;               // at 0x2C
    u32 yShift;                   // at 0x30
    u32 zShift;                   // at 0x34
};

/**
 * @brief Object that holds a KCL collision model
 */
struct RPUtlKclOwner {
    char unk0[0x44];
    RPUtlKclHeader* pKcl; // at 0x44
};

struct RPUtlKclHitData {
    BOOL hit;              // at 0x0
    char unk4[0x10 - 0x4]; // at 0x4
    nw4r::math::VEC3 sum;  // at 0x10
    char unk1C[0x20 - 0x1C]; // at 0x1C
};

RPUtlKclHitData lbl_804A4848;
nw4r::math::VEC3 lbl_804A4868[2];

static inline f32 Dot(const nw4r::math::VEC3* pA,
                      const nw4r::math::VEC3* pB) {
    return pA->x * pB->x + pA->y * pB->y + pA->z * pB->z;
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
static int TestPrism(RPUtlKclHeader* pKcl, RPUtlKclPrism* pPrism,
                     const nw4r::math::VEC3* pCenter, f32 radius,
                     f32* pDepth, nw4r::math::VEC3** ppNormal) {
    f32 r2 = radius * radius;
    nw4r::math::VEC3* pPos = &pKcl->pPositions[pPrism->posIndex];
    nw4r::math::VEC3 d(pCenter->x - pPos->x, pCenter->y - pPos->y, pCenter->z - pPos->z);
    f32 dist[4];
    nw4r::math::VEC3* pNormals = pKcl->pNormals;

    nw4r::math::VEC3* pN0 = &pNormals[pPrism->edge0];
    dist[1] = Dot(&d, pN0);
    if (dist[1] >= radius) {
        return 0;
    }

    nw4r::math::VEC3* pN1 = &pNormals[pPrism->edge1];
    dist[2] = Dot(&d, pN1);
    if (dist[2] >= radius) {
        return 0;
    }

    nw4r::math::VEC3* pN2 = &pNormals[pPrism->edge2];
    dist[3] = Dot(&d, pN2) - pPrism->height;
    if (dist[3] >= radius) {
        return 0;
    }

    nw4r::math::VEC3* pFace = &pNormals[pPrism->faceIndex];
    dist[0] = Dot(&d, pFace);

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

void RPUtlCollider::VF_0x14() {}

void RPUtlCollider::VF_0x1C() {}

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
        lbl_804A4848.sum.x = bounds[0].x + bounds[1].x;
        lbl_804A4848.sum.y = bounds[0].y + bounds[1].y;
        lbl_804A4848.sum.z = bounds[0].z + bounds[1].z;

        f32 len = nw4r::math::VEC3Len(&lbl_804A4848.sum);
        if (len > 0.0f) {
            nw4r::math::VEC3Scale(&lbl_804A4868[0], &lbl_804A4848.sum,
                                  -rRadius / len);
            lbl_804A4868[1] = lbl_804A4868[0];
        }
    }
}
