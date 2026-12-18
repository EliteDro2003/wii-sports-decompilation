#include <Pack/RPSports/RPBowScene/bowling.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <math.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: The relocation helper and the sphere searches fn_8033554C and
// fn_803358B4, the sphere-prism tests fn_803349E0 and fn_80334EFC and the
// demo step fn_80335DB0 are decompiled.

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

struct RPBowKclPoint {
    f32 x, y, z;
};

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

static inline f32 GetPrismNormalX(RPBowResHolder* pHolder, RPBowKclPrism* pPrism) {
    u8* pNormals = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader)->pNormals;
    return *reinterpret_cast<f32*>(pNormals + pPrism->faceIndex * 0xC);
}

// The training flags the demo step sets. Each change also clears "pressed".
struct RPBowTrFlags {
    u8 _00[0x7];
    bool field_0x7;  // at 0x7
    u8 _08[0xF];
    bool field_0x17; // at 0x17
    u8 _18[0x2];
    bool field_0x1A; // at 0x1A
    u8 _1B[0x3];
    bool field_0x1E; // at 0x1E
    u8 _1F[0x1];
    bool field_0x20; // at 0x20
    u8 _21[0x1];
    bool pressed;    // at 0x22
};

// The camera parts the demo step touches
struct RPBowTrCamera {
    u8 _00[0x234];
    int field_0x234; // at 0x234
    u8 _238[0xF0];
    int state;        // at 0x328
    int counter;      // at 0x32C
    u8 _330[0x4];
    bool animFinished; // at 0x334
};

// A set of flags packed 30 to a word
struct RPBowTrFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

// The score parts the demo step touches
class RPBowTrScore {
public:
    virtual void VF_0x8();
    virtual void VF_0xC();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual BOOL VF_0x18(); // at 0x18

    u8 _04[0x39C];
    RPBowTrFlagSet flags; // at 0x3A0
    u8 _3B4[0x14];
    bool field_0x3C8;     // at 0x3C8
    bool field_0x3C9;     // at 0x3C9
};

// The lane parts the demo step touches
struct RPBowTrLane {
    u8 _00[0x1F50];
    u8 field_0x1F50;  // at 0x1F50
    u8 _1F51[0x53];
    u8 field_0x1FA4;  // at 0x1FA4
    u8 _1FA5[0x4C];
    u8 field_0x1FF1;  // at 0x1FF1
    u8 _1FF2[0x1];
    u8 field_0x1FF3;  // at 0x1FF3
    u8 _1FF4[0x8];
    int field_0x1FFC; // at 0x1FFC
    u8 _2000[0x950];
    u8 field_0x2950;  // at 0x2950
    u8 field_0x2951;  // at 0x2951
    u8 _2952[0x86];
    u8 field_0x29D8;  // at 0x29D8
};

// The training scene parts the demo step touches
struct RPBowTrSceneC {
    u8 _00[0x4];
    RPBowTrFlags* pFlags;    // at 0x4
    u8 _08[0x8];
    RPBowTrCamera* pCamera;  // at 0x10
    RPBowTrScore* pScore;    // at 0x14
    u8 _18[0x4];
    LaneContext* pLane;      // at 0x1C
    u8 _20[0x4];
    void* pController;       // at 0x24
    u8 _28[0xC];
    int mode;                // at 0x34
    int timer;               // at 0x38
    bool field_0x3C;         // at 0x3C
    u8 _3D[0xB];
    int field_0x48;          // at 0x48
    u8 _4C[0x5];
    bool field_0x51;         // at 0x51
    u8 _52[0xE];
    bool field_0x60;         // at 0x60
    bool field_0x61;         // at 0x61
    u8 _62[0x6];
    int field_0x68;          // at 0x68
};

static inline RPBowTrLane* GetTrLane(RPBowTrSceneC* pScene) {
    return reinterpret_cast<RPBowTrLane*>(pScene->pLane);
}

static inline void ResetTrLane(RPBowTrLane* pLane) {
    pLane->field_0x1FA4 = 1;
    pLane->field_0x1F50 = 0;
    pLane->field_0x1FFC = 0;
}

static inline void SetTrCameraState(RPBowTrCamera* pCamera, int state) {
    if (pCamera->state != state) {
        pCamera->state = state;
        pCamera->counter = -1;
        pCamera->animFinished = false;
    }
}

static inline int CountTrFlags(const RPBowTrFlagSet* pSet) {
    int i;
    int num = 0;
    for (i = 0; i < pSet->count; i++) {
        if (pSet->words[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

extern "C" {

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

    RPBowResHeader* pDst = &pHolder->header;
    pHolder->pHeader = pSrc;
    *pDst = *pSrc;
    pHolder->pHeader = pDst;

    pHolder->header.offset0 = reinterpret_cast<u32>(pSrc) + pSrc->offset0;
    pHolder->header.offset1 = reinterpret_cast<u32>(pSrc) + pSrc->offset1;
    pHolder->header.offset2 = reinterpret_cast<u32>(pSrc) + pSrc->offset2;
    pHolder->header.offset3 = reinterpret_cast<u32>(pSrc) + pSrc->offset3;
}


/**
 * @brief Tests a sphere against a prism given by its vectors
 */
BOOL fn_803349E0(RPBowKclContact* pHit, RPBowKclPoint* pPos,
                 RPBowKclPoint* pVertex, RPBowKclPoint* pFace,
                 RPBowKclPoint* pEdge0, RPBowKclPoint* pEdge2,
                 RPBowKclPoint* pEdge1, f32 radius, f32 height) {
    f32 radiusSq = radius * radius;

    RPBowKclPoint rel;
    f32 d[4];
    f32 dist;
    f32 cos;
    f32 sq;

    rel.y = pPos->y - pVertex->y;
    rel.x = pPos->x - pVertex->x;
    rel.z = pPos->z - pVertex->z;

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

/**
 * @brief Tests a sphere against one prism and records the contact
 */
BOOL fn_80334EFC(RPBowResHolder* pHolder, RPBowKclContact* pHits, int* pNum,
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

    rel.y = pPos->y - pVertex->y;
    rel.x = pPos->x - pVertex->x;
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

    RPBowKclPoint* pFace = reinterpret_cast<RPBowKclPoint*>(pHeader->pNormals) + pPrism->faceIndex;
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

/**
 * @brief Finds every prism near a sphere and collects the hits
 */
int fn_8033554C(RPBowResHolder* pHolder, RPBowKclHit* pHits, int maxHits,
                RPBowKclPoint* pPos, f32 radius) {
    f32 px = pPos->x;
    f32 py = pPos->y;
    f32 pz = pPos->z;
    RPBowKclPoint pos;
    pos.x = px;
    pos.y = py;
    pos.z = pz;
    RPBowKclPoint min;
    RPBowKclPoint max;
    RPBowKclHeader* pHeader = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader);
    int num = 0;
    RPBowKclPoint* pPoint = &pos;


    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    int minX = (int)(min.x - pHeader->minX);
    if (minX < 0) {
        minX = 0;
    }
    int minY = (int)(min.y - pHeader->minY);
    if (minY < 0) {
        minY = 0;
    }
    int minZ = (int)(min.z - pHeader->minZ);
    if (minZ < 0) {
        minZ = 0;
    }

    int maxX = (int)(max.x - pHeader->minX);
    if (maxX > ~pHeader->maskX) {
        maxX = ~pHeader->maskX;
    }
    int maxY = (int)(max.y - pHeader->minY);
    if (maxY > ~pHeader->maskY) {
        maxY = ~pHeader->maskY;
    }
    int maxZ = (int)(max.z - pHeader->minZ);
    if (maxZ > ~pHeader->maskZ) {
        maxZ = ~pHeader->maskZ;
    }

    if (minX >= maxX || minY >= maxY || minZ >= maxZ) {
        return 0;
    }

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
    pBest = NULL;
    pPrev = NULL;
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
 * @brief Finds the prisms near a sphere that face the right way, with a one-unit margin
 */
int fn_803358B4(RPBowResHolder* pHolder, RPBowKclHit* pHits, int maxHits,
                RPBowKclPoint* pPos, f32 radius) {
    f32 px = pPos->x;
    f32 py = pPos->y;
    f32 pz = pPos->z;
    RPBowKclPoint pos;
    pos.x = px;
    pos.y = py;
    pos.z = pz;
    RPBowKclPoint min;
    RPBowKclPoint max;
    RPBowKclHeader* pHeader = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader);
    int num = 0;
    RPBowKclPoint* pPoint = &pos;


    min.x = pos.x - radius;
    min.y = pos.y - radius;
    min.z = pos.z - radius;
    max.x = pos.x + radius;
    max.y = pos.y + radius;
    max.z = pos.z + radius;

    int minX = (int)(min.x - pHeader->minX);
    minX -= 1;
    if (minX < 0) {
        minX = 0;
    }
    int minY = (int)(min.y - pHeader->minY);
    minY -= 1;
    if (minY < 0) {
        minY = 0;
    }
    int minZ = (int)(min.z - pHeader->minZ);
    minZ -= 1;
    if (minZ < 0) {
        minZ = 0;
    }

    int maxX = (int)(max.x - pHeader->minX);
    maxX += 1;
    if (maxX > ~pHeader->maskX) {
        maxX = ~pHeader->maskX;
    }
    int maxY = (int)(max.y - pHeader->minY);
    maxY += 1;
    if (maxY > ~pHeader->maskY) {
        maxY = ~pHeader->maskY;
    }
    int maxZ = (int)(max.z - pHeader->minZ);
    maxZ += 1;
    if (maxZ > ~pHeader->maskZ) {
        maxZ = ~pHeader->maskZ;
    }

    if (minX >= maxX || minY >= maxY || minZ >= maxZ) {
        return 0;
    }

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
    pBest = NULL;
    pPrev = NULL;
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


bool fn_80347AC4(void* pController);
int fn_80347B0C(void* pController);

/**
 * @brief Steps the training demo and lets the player skip it
 */
void fn_80335DB0(RPBowTrSceneC* pScene) {
    if (pScene->timer == 0) {
        GetTrLane(pScene)->field_0x29D8 = 0;
        if (!pScene->field_0x61) {
            ResetTrLane(GetTrLane(pScene));
        }

        RPBowTrFlags* pFlags = pScene->pFlags;
        pFlags->field_0x7 = true;
        pFlags->pressed = false;
        pScene->field_0x60 = false;

        if (!pScene->pScore->VF_0x18()) {
            RPBowTrFlags* pFlags = pScene->pFlags;
            pFlags->field_0x20 = true;
            pFlags->pressed = false;
            pScene->field_0x60 = true;
        }

        RPBowTrLane* pLane = GetTrLane(pScene);
        pLane->field_0x2951 = 0;
        pLane->field_0x2950 = 0;
        pScene->field_0x68 = 0;
    }

    RPBowTrLane* pLane = GetTrLane(pScene);
    if ((pLane->field_0x1FF1 && pScene->timer != 0 && !pScene->field_0x60) ||
        pLane->field_0x1FFC > 90) {
        RPBowTrFlags* pFlags = pScene->pFlags;
        pFlags->field_0x20 = true;
        pFlags->pressed = false;

        if (pScene->field_0x51) {
            RPBowTrFlags* pFlags = pScene->pFlags;
            pFlags->field_0x1E = true;
            pFlags->pressed = false;
        }
    }

    pScene->pLane->ResetPinSetterState(0);

    BOOL done = FALSE;
    if (pScene->field_0x61) {
        if (pScene->timer == 0) {
            RPBowTrFlags* pFlags = pScene->pFlags;
            pFlags->field_0x1A = true;
            pFlags->pressed = false;
            SetTrCameraState(pScene->pCamera, 6);
        }

        if (pScene->timer > 180) {
            pScene->field_0x68 = 180;
        }
    } else if (CountTrFlags(&pScene->pScore->flags) == 0) {
        if (pScene->timer == 0) {
            SetTrCameraState(pScene->pCamera, 14);
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            pScene->pCamera->field_0x234 = 0;
        }

        if (pScene->timer == 120) {
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            SetTrCameraState(pScene->pCamera, 15);
            pScene->pCamera->field_0x234 = 0;
        }

        if (pScene->timer == 240) {
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            SetTrCameraState(pScene->pCamera, 13);
            pScene->pCamera->field_0x234 = 0;
        }

        if (pScene->timer > 360 && pScene->pLane->fn_80324B10() &&
            pScene->field_0x68 == 0) {
            pScene->field_0x68 = 1;
        }
    } else {
        if (pScene->timer == 0) {
            SetTrCameraState(pScene->pCamera, 13);
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
        }

        if (pScene->timer > 120 && pScene->pLane->fn_80324B10() &&
            pScene->field_0x68 == 0) {
            pScene->field_0x68 = 1;
        }
    }

    if (pScene->field_0x68 != 0) {
        if (++pScene->field_0x68 > 120) {
            done = TRUE;
        }
        GetTrLane(pScene)->field_0x1FF3 = 1;
    }

    if (pScene->field_0x3C) {
        done = FALSE;
    }

    if (pScene->timer > 5 && fn_80347AC4(pScene->pController)) {
        RPSndAudioMgr::instance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pScene->pController));
        RPSndAudioMgr::instance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pScene->pController));
        done = TRUE;
    }

    if (done) {
        if (pScene->pScore->field_0x3C8) {
            pScene->mode = 5;
            pScene->timer = -1;
        } else if (pScene->pScore->field_0x3C9) {
            pScene->mode = 1;
            pScene->timer = -1;
        } else {
            pScene->mode = 2;
            pScene->timer = -1;
        }

        pScene->field_0x48++;

        RPBowTrFlags* pFlags = pScene->pFlags;
        pFlags->field_0x7 = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x1E = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x17 = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x20 = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x1A = false;
        pFlags->pressed = false;
    }

    if (GetTrLane(pScene)->field_0x1FFC != 0) {
        RPBowTrCamera* pCamera = pScene->pCamera;
        if (pCamera->field_0x234 == 0) {
            pCamera->field_0x234 = 1;
        }
    }
}

} // extern "C"
