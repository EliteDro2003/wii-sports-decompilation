#include <Pack/RPSports/RPGolScene/RPGolSky.h>

#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>

static const char* sResourceName = "G3D/glf_sky.brres";
static const char* sModelName = "glf_sky";
static const char* sModelName2 = "glf_sky2";

/**
 * @brief Loads the sky of the current hole, and starts its animation
 *
 * @param pPlacement Place of the sky in the map data
 */
void RPGolSky::Create(Placement* pPlacement, int unused) {
    const char* pName;
    if (RPGolConfig::IsSky2Field()) {
        pName = sModelName2;
    } else {
        pName = sModelName;
    }

    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(pPlacement, unused, handle, pName, 0, 0, 1, 0, 0);
    RegistAnim(handle, RPGrpModelAnm::Anm_Chr, pName, true);
    mpModel->SetPriorityXlu(RPGolDrawManager::XLU_SKY);
}
