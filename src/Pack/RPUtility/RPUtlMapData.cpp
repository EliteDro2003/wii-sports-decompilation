#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlMapData.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

inline RPUtlMapData::Object* RPUtlMapData::FindObject(u16 idx) const {
    u16 i;
    Object* pResult = NULL;
    u16 found = 0;

    for (i = 0; i < mpHeader->objectNum; i++) {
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

    u16 objectNum = mpHeader->objectNum;
    for (u16 i = 0; i < objectNum; i++) {
        Object* pObject = FindObject(i);
        if (pObject == NULL) {
            continue;
        }

        Path* pPaths = mpHeader->pPaths;
        u32 pathIdx = reinterpret_cast<u32>(pObject->pPath);
        if (pathIdx == 0xFFFFFFFF) {
            pObject->pPath = NULL;
        } else {
            pObject->pPath = &pPaths[pathIdx];
        }
    }

    Header* pHeader = mpHeader;
    u16 pathNum = pHeader->pathNum;
    u16 i = 0;
    if (i < pathNum) {
        for (; i < pathNum; i++) {
            mpHeader->pPaths[i].pPoints = &mpHeader->pPoints[reinterpret_cast<u32>(
                mpHeader->pPaths[i].pPoints)];
        }
        pHeader = mpHeader;
    }

    pHeader->flags |= EFlag_Relocated;
}

RPUtlMapData* RPUtlMapData::Create(void* pData, u16 group, EGG::Heap* pHeap) {
    RPUtlMapData* pMapData = new (pHeap, 4) RPUtlMapData(pData, group);
    pMapData->Relocate();
    return pMapData;
}

u16 RPUtlMapData::GetObjectNum() const {
    u16 num = 0;

    for (u16 i = 0; i < mpHeader->objectNum; i++) {
        if (mpHeader->pObjects[i].IsInGroup(mGroup)) {
            num++;
        }
    }

    return num;
}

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
