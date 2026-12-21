#include <Pack/RPSystem.h>
#include <RPSports/RPSportsCommon/RPSportsAppMiiManager.h>

#include <cstring>

/**
 * @brief Constructor
 *
 * @param pHeap Heap to use for allocations
 */
RPSportsAppMiiManager::RPSportsAppMiiManager(EGG::Heap* pHeap)
    : RPSysAppMiiManager(60, pHeap) {}

/**
 * @brief Destructor
 */
RPSportsAppMiiManager::~RPSportsAppMiiManager() {}

/**
 * @brief Loads the Mii data resources
 */
void RPSportsAppMiiManager::LoadResource() {
    EGG::Archive* pArchive =
        RPSysResourceManager::GetInstance()->GetStaticCommonArchive();

    for (u16 i = 0; i < mNumData; i++) {
        char number[4];
        char path[64];

        number[0] = '0';

        if (i / 10 == 0) {
            number[1] = '0';
        } else {
            number[1] = '0' + (i % 100) / 10;
        }

        number[2] = '0' + i % 10;
        number[3] = '\0';

        std::strcpy(path, "CPUMii/cpu_mii_");
        std::strcat(path, number);
        std::strcat(path, ".rcd");

        mppCharData[i] = static_cast<RFLCharData*>(
            RPSysResourceManager::GetFileFromArchive(pArchive, path));
    }
}
