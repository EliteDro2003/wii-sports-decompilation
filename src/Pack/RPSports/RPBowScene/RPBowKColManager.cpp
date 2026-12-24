#include <Pack/RPSports/RPBowScene/RPBowLaneCollision.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

// Tests spheres against the two collision meshes of a Bowling lane. The search
// itself is in RPBowKCol.cpp.

//! Most prisms that one search returns
static const int PRISM_HIT_MAX = 64;

extern "C" {
void RPBowKColInit(BvhEntryHeader* pMesh, void* pFile);
int RPBowKColCheckSphere(const BvhEntryHeader* pMesh, RPBowWallContact* pHits,
                         int maxHits, const nw4r::math::VEC3* pPos, f32 radius);
int RPBowKColCheckSphereWide(const BvhEntryHeader* pMesh,
                             RPBowWallContact* pHits, int maxHits,
                             const nw4r::math::VEC3* pPos, f32 radius);
}

/**
 * @brief Creates the two collision meshes of a lane
 *
 * @param pBvhData Meshes of the lane
 * @param pLaneFile File of the normal alley (bwg_field_col.kcl)
 * @param pPowerThrowsFile File of the Power Throws alley
 * (bwg_field_91_col.kcl)
 */
void RPBowKColManagerInit(LaneBvhData* pBvhData, void* pLaneFile,
                          void* pPowerThrowsFile) {
    pBvhData->pLaneMesh = new BvhEntryHeader();
    RPBowKColInit(pBvhData->pLaneMesh, pLaneFile);

    pBvhData->pPowerThrowsMesh = new BvhEntryHeader();
    RPBowKColInit(pBvhData->pPowerThrowsMesh, pPowerThrowsFile);
}

extern "C" {

/**
 * @brief Finds the contacts of a sphere with the mesh of the Power Throws
 * alley
 *
 * @param pBvhData Meshes of the lane
 * @param[out] pOut Contacts
 * @param maxHits Size of the output array
 * @param pPos Center of the sphere
 * @param radius Radius of the sphere
 * @return Number of contacts
 */
int RPBowKColManagerCheckPowerThrows(LaneBvhData* pBvhData, RPBowLaneHit* pOut,
                                     int maxHits, const nw4r::math::VEC3* pPos,
                                     f32 radius, f32 /* width */) {
    RPBowWallContact hits[PRISM_HIT_MAX];

    int num = RPBowKColCheckSphere(pBvhData->pPowerThrowsMesh, hits,
                                   PRISM_HIT_MAX, pPos, radius);
    if (num > maxHits) {
        num = maxHits;
    }

    for (int i = 0; i < num; i++) {
        pOut[i].type = hits[i].attribute;
        pOut[i].normal.x = hits[i].normal.x;
        pOut[i].normal.y = hits[i].normal.y;
        pOut[i].normal.z = hits[i].normal.z;
        pOut[i].depth = hits[i].depth;
        pOut[i].pos.x = hits[i].pos.x;
        pOut[i].pos.y = hits[i].pos.y;
        pOut[i].pos.z = hits[i].pos.z;
    }

    return num;
}

/**
 * @brief Finds the contacts of a sphere with the mesh of the normal alley
 *
 * The back wall only counts for a sphere whose top reaches
 * LaneBvhData::backWallMinHeight. Contacts of the type EType_BackSlope are
 * dropped, but the mesh has none: the lane tests its slope by itself.
 *
 * @param pBvhData Meshes of the lane
 * @param[out] pOut Contacts
 * @param maxHits Size of the output array
 * @param pPos Center of the sphere
 * @param useBackWall Whether the back wall counts at all
 * @param isWide Whether to search with RPBowKColCheckSphereWide
 * @param radius Radius of the sphere
 * @return Number of contacts
 */
int RPBowKColManagerCheckLane(LaneBvhData* pBvhData, RPBowLaneHit* pOut,
                              int maxHits, const nw4r::math::VEC3* pPos,
                              BOOL useBackWall, BOOL isWide, f32 radius) {
    RPBowWallContact hits[PRISM_HIT_MAX];
    int num;

    if (isWide) {
        num = RPBowKColCheckSphereWide(pBvhData->pLaneMesh, hits, PRISM_HIT_MAX,
                                       pPos, radius);
    } else {
        num = RPBowKColCheckSphere(pBvhData->pLaneMesh, hits, PRISM_HIT_MAX,
                                   pPos, radius);
    }

    if (num > maxHits) {
        num = maxHits;
    }

    RPBowWallContact* pHit = hits;
    int skipped = 0;
    for (int i = 0; i < num; i++, pHit++) {
        int type = pHit->attribute;
        pOut->type = type;

        if (type == RPBowLaneHit::EType_BackWall &&
            (pPos->y + radius < pBvhData->backWallMinHeight || !useBackWall)) {
            skipped++;
        } else if (type == RPBowLaneHit::EType_BackSlope) {
            skipped++;
        } else {
            pOut->normal.x = pHit->normal.x;
            pOut->normal.y = pHit->normal.y;
            pOut->normal.z = pHit->normal.z;
            pOut->depth = pHit->depth;
            pOut->pos.x = pHit->pos.x;
            pOut->pos.y = pHit->pos.y;
            pOut->pos.z = pHit->pos.z;
            pOut++;
        }
    }

    return num - skipped;
}

/**
 * @brief Does nothing
 *
 * RPBowLane::DebugDraw and the same function of Power Throws call it first, so
 * it may have drawn the meshes. The callers pass the LaneBvhData.
 */
void fn_80329350() {}

} // extern "C"
