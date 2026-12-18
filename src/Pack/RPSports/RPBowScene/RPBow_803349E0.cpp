#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: The relocation helper and the sphere searches fn_8033554C and
// fn_803358B4 are decompiled. The large functions fn_803349E0,
// fn_80334EFC and fn_80335DB0 are left.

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

static inline u16 GetPrismAttribute(u8* pPrism) {
    return *reinterpret_cast<u16*>(pPrism + 0xE);
}

static inline f32 GetPrismNormalX(RPBowResHolder* pHolder, u8* pPrism) {
    u8* pNormals = reinterpret_cast<RPBowKclHeader*>(pHolder->pHeader)->pNormals;
    return *reinterpret_cast<f32*>(pNormals + *reinterpret_cast<u16*>(pPrism + 0x6) * 0xC);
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


void fn_80334EFC(RPBowResHolder* pHolder, RPBowKclHit* pHits, int* pNum,
                 int maxHits, u8* pPrism, RPBowKclPoint* pPos, f32 radius);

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
                        u8* pPrism = pHeader->pPrisms + *pList * 0x10;
                        BOOL found = FALSE;
                        for (int i = 0; i < num; i++) {
                            if (pHits[i].pPrism == pPrism) {
                                found = TRUE;
                                break;
                            }
                        }

                        if (!found) {
                            fn_80334EFC(pHolder, pHits, &num, maxHits, pPrism,
                                        pPoint, radius);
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
                        u8* pPrism = pHeader->pPrisms + *pList * 0x10;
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
                            if (pHits[i].pPrism == pPrism) {
                                found = TRUE;
                                break;
                            }
                        }

                        if (!found) {
                            fn_80334EFC(pHolder, pHits, &num, maxHits, pPrism,
                                        pPoint, radius);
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

} // extern "C"
