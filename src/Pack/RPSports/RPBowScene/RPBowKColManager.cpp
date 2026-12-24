#include <Pack/RPSports/RPBowScene/RPBowLane.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

/**
 * @brief One hit returned by a BVH query
 */
struct BvhHit {
    // total size: 0x24
    f32 posX;   // offset 0x0, size 0x4
    f32 posY;   // offset 0x4, size 0x4
    f32 posZ;   // offset 0x8, size 0x4
    f32 v0;     // offset 0xC, size 0x4
    f32 v1;     // offset 0x10, size 0x4
    f32 v2;     // offset 0x14, size 0x4
    f32 v3;     // offset 0x18, size 0x4
    u16 type;   // offset 0x1C, size 0x2
    u8 pad[6];  // offset 0x1E, size 0x6
};

/**
 * @brief One lane collision result, in the layout the callers use
 */
struct LaneHit {
    // total size: 0x20
    f32 v0;    // offset 0x0, size 0x4
    f32 v1;    // offset 0x4, size 0x4
    f32 v2;    // offset 0x8, size 0x4
    f32 v3;    // offset 0xC, size 0x4
    u32 type;  // offset 0x10, size 0x4
    f32 posX;  // offset 0x14, size 0x4
    f32 posY;  // offset 0x18, size 0x4
    f32 posZ;  // offset 0x1C, size 0x4
};

extern "C" {
int fn_8033554C(BvhEntryHeader* pTree, BvhHit* pHits, int maxHits);
int fn_803358B4(BvhEntryHeader* pTree, BvhHit* pHits, int maxHits);
void fn_80335CE4(BvhEntryHeader* pTree, void* pData);
}

/**
 * @brief Builds the two collision trees of a lane
 *
 * @param pBvhData Lane collision data
 * @param pArg1 Source data for the first tree
 * @param pArg2 Source data for the second tree
 */
void fn_803295D0(LaneBvhData* pBvhData, void* pArg1, void* pArg2) {
    pBvhData->pLaneMesh = new BvhEntryHeader();
    fn_80335CE4(pBvhData->pLaneMesh, pArg1);

    pBvhData->pPowerThrowsMesh = new BvhEntryHeader();
    fn_80335CE4(pBvhData->pPowerThrowsMesh, pArg2);
}

extern "C" {

/**
 * @brief Queries the second lane tree and copies every hit
 *
 * @param pBvhData Lane collision data
 * @param pOut Output hits
 * @param maxHits Size of the output array
 * @return Number of hits written
 */
int fn_80329480(LaneBvhData* pBvhData, LaneHit* pOut, int maxHits) {
    BvhHit hits[64];

    int num = fn_8033554C(pBvhData->pPowerThrowsMesh, hits, 64);
    if (num > maxHits) {
        num = maxHits;
    }

    for (int i = 0; i < num; i++) {
        pOut[i].type = hits[i].type;
        pOut[i].v0 = hits[i].v0;
        pOut[i].v1 = hits[i].v1;
        pOut[i].v2 = hits[i].v2;
        pOut[i].v3 = hits[i].v3;
        pOut[i].posX = hits[i].posX;
        pOut[i].posY = hits[i].posY;
        pOut[i].posZ = hits[i].posZ;
    }

    return num;
}

/**
 * @brief Queries the first lane tree and copies the hits that apply
 * @details Type 6 hits are always skipped. Type 3 hits are skipped
 * unless the flag is set and the point is high enough.
 *
 * @param pBvhData Lane collision data
 * @param pOut Output hits
 * @param maxHits Size of the output array
 * @param pPos Query position
 * @param allowType3 Whether type 3 hits may be kept
 * @param useAltQuery Whether to use the other query function
 * @param offsetY Height added to the position for the type 3 test
 * @return Number of hits written
 */
int fn_80329354(LaneBvhData* pBvhData, LaneHit* pOut, int maxHits,
                const nw4r::math::VEC3* pPos, BOOL allowType3,
                BOOL useAltQuery, f32 offsetY) {
    BvhHit hits[64];
    int num;

    if (useAltQuery) {
        num = fn_803358B4(pBvhData->pLaneMesh, hits, 64);
    } else {
        num = fn_8033554C(pBvhData->pLaneMesh, hits, 64);
    }

    if (num > maxHits) {
        num = maxHits;
    }

    BvhHit* pHit = hits;
    int skipped = 0;
    for (int i = 0; i < num; i++, pHit++) {
        int type = pHit->type;
        pOut->type = type;

        if (type == 3 &&
            (pPos->y + offsetY < pBvhData->backWallMinHeight || !allowType3)) {
            skipped++;
        } else if (type == 6) {
            skipped++;
        } else {
            pOut->v0 = pHit->v0;
            pOut->v1 = pHit->v1;
            pOut->v2 = pHit->v2;
            pOut->v3 = pHit->v3;
            pOut->posX = pHit->posX;
            pOut->posY = pHit->posY;
            pOut->posZ = pHit->posZ;
            pOut++;
        }
    }

    return num - skipped;
}

/**
 * @brief Empty function
 */
void fn_80329350() {}

} // extern "C"
