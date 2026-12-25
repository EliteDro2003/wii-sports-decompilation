#include <Pack/RPSports/RPGolScene/RPGolTreeWater.h>

#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolString.h>

/**
 * @brief Creates the model
 *
 * @param pPlacement Placement in the map data
 * @param unused Unused
 * @param no Number of the tree file (1-5)
 */
void RPGolTreeWater::Create(Placement* pPlacement, int unused, int no) {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        RPGolString::GetInstance()->FormatFixed(0, "G3D/glf_tree%d.brres", no),
        RPGolResourceManager::EArchive_GameCommon);

    Construct(pPlacement, unused, handle,
              RPGolString::GetInstance()->FormatFixed(0, "glf_tree%d_env", no),
              0, 0, 1, 0, 0);
}

void RPGolTreeWater::Calc() {
    RPGolModel::Calc();
}
