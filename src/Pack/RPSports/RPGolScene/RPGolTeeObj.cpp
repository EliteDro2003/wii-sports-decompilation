#include <Pack/RPSports/RPGolScene/RPGolTeeObj.h>

#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>

static const char* sResourceName = "G3D/glf_teeOBJ.brres";
static const char* sModelName = "glf_teeOBJ";

void RPGolTeeObj::Create(const Placement* pPlacement, int unused) {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(pPlacement, unused, handle, sModelName, 0, 0, 1, 0, 0);
}
