#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlMapData.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Whether a view of a group shows an object
 */
// MATCH: Same as Object::IsInGroup, but the group is an int.
static inline bool InGroup(const RPUtlMapData::Object& o, int g) {
    bool in = false;
    if (o.group == 0 || o.group == g) {
        in = true;
    }
    return in;
}

/**
 * @brief Gets an object of the view by index
 *
 * @param pHeader File header
 * @param num Number of objects in the file
 * @param idx Index among the objects of the view
 * @return NULL if the index is too high
 */
// MATCH: Same as GetObject, but the caller reads the header.
inline RPUtlMapData::Object*
RPUtlMapData::FindObjectIn(Header* pHeader, u16 num, u16 idx) const {
    Object* pResult = NULL;
    u16 found = 0;

    for (u16 i = 0; i < num; i++) {
        if (InGroup(pHeader->pObjects[i], mGroup)) {
            if (found == idx) {
                pResult = &pHeader->pObjects[i];
                break;
            }

            found++;
        }
    }

    return pResult;
}

/**
 * @brief Turns the offsets and indices in the file into pointers, once per file
 * @details The objects of other groups keep their path index. Golf makes only
 * one view of a file, so that has no effect.
 */
void RPUtlMapData::Relocate() {
    if (mpHeader->flags & EFlag_Relocated) {
        return;
    }

    if (mpHeader->objectNum != 0) {
        mpHeader->pObjects = reinterpret_cast<Object*>(
            reinterpret_cast<u32>(mpHeader) +
            reinterpret_cast<u32>(mpHeader->pObjects));
    } else {
        mpHeader->pObjects = NULL;
    }

    if (mpHeader->pathNum != 0) {
        mpHeader->pPaths = reinterpret_cast<Path*>(
            reinterpret_cast<u32>(mpHeader) +
            reinterpret_cast<u32>(mpHeader->pPaths));
    } else {
        mpHeader->pPaths = NULL;
    }

    if (mpHeader->pointNum != 0) {
        mpHeader->pPoints = reinterpret_cast<Point*>(
            reinterpret_cast<u32>(mpHeader) +
            reinterpret_cast<u32>(mpHeader->pPoints));
    } else {
        mpHeader->pPoints = NULL;
    }

    // Path index of each object to a pointer
    u16 objectNum = mpHeader->objectNum;
    u16 num;
    Header* pH;
    for (u16 i = 0; i < objectNum; i++) {
        pH = mpHeader;
        num = pH->objectNum;
        Object* pObject = FindObjectIn(pH, num, i);
        if (pObject == NULL) {
            continue;
        }

        Path* pPaths = pH->pPaths;
        u32 pathIdx = reinterpret_cast<u32>(pObject->pPath);
        if (pathIdx == 0xFFFFFFFF) {
            pObject->pPath = NULL;
        } else {
            pObject->pPath = &pPaths[pathIdx];
        }
    }

    // First point of each path to a pointer
    Header* pHeader = mpHeader;
    u16 pathNum = pHeader->pathNum;
    u16 i = 0;
    if (i < pathNum) {
        for (; i < pathNum; i++) {
            mpHeader->pPaths[i].pPoints =
                &mpHeader->pPoints[reinterpret_cast<u32>(
                    mpHeader->pPaths[i].pPoints)];
        }
        pHeader = mpHeader;
    }

    pHeader->flags |= EFlag_Relocated;
}

/**
 * @brief Creates a view of a map file
 *
 * @param pData Map file, which this changes and which must stay in memory
 * @param group Object group to view
 * @param pHeap Heap for the view
 */
RPUtlMapData* RPUtlMapData::Create(void* pData, u16 group, EGG::Heap* pHeap) {
    RPUtlMapData* pMapData = new (pHeap, 4) RPUtlMapData(pData, group);
    pMapData->Relocate();
    return pMapData;
}

/**
 * @brief Gets the number of objects in the view
 */
u16 RPUtlMapData::GetObjectNum() const {
    u16 num = 0;

    for (u16 i = 0; i < mpHeader->objectNum; i++) {
        if (mpHeader->pObjects[i].IsInGroup(mGroup)) {
            num++;
        }
    }

    return num;
}

/**
 * @brief Gets an object of the view by index
 *
 * @param idx Index among the objects of the view
 * @return NULL if the index is too high
 */
RPUtlMapData::Object* RPUtlMapData::GetObject(u16 idx) const {
    Object* pResult = NULL;
    u16 found = 0;

    for (u16 i = 0; i < mpHeader->objectNum; i++) {
        if (mpHeader->pObjects[i].IsInGroup(mGroup)) {
            if (found == idx) {
                pResult = &mpHeader->pObjects[i];
                break;
            }

            found++;
        }
    }

    return pResult;
}
