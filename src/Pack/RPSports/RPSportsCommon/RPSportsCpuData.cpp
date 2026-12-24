#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysMiddleDB.h>
#include <Pack/RPKernel/RPSysMiddleDBGenInfo.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsAppMiiManager.h>
#include <RPSports/RPSportsCommon/RPSportsCpuData.h>

//! Message group with the names of the CPU players
static const int MSG_CPU_NAME = 19000;

// MATCH: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Constructor
 * @details Also creates the database with the Miis of the players.
 */
RPSportsCpuData::RPSportsCpuData() : mpParams(NULL) {
    mpCpus = new Cpu[CPU_NUM];

    RPSportsAppMiiManager* pMiiManager =
        RP_GET_INSTANCE(RPSysResourceManager)->GetAppMiiManager();

    RPSysMiddleDBGenInfo info;
    info.SetType(RFLMiddleDBType_UserSet);
    info.SetNum(CPU_NUM);
    info.SetMiiManager(pMiiManager);

    mpMiddleDB = new RPSysMiddleDB(&info);
}

/**
 * @brief Gets cpuData.bin and gives each player its entry
 *
 * @param pArchive Archive with the file
 */
void RPSportsCpuData::LoadResource(EGG::Archive* pArchive) {
    mpParams = static_cast<Param*>(
        RPSysResourceManager::GetFileFromArchive(pArchive, "cpuData.bin"));

    int i = CPU_NUM - 1;

    do {
        mpCpus[i].mpParam = &mpParams[i];
        mpCpus[i].mIndex = i;
    } while (--i >= 0);
}

RPSportsCpuData::Cpu* RPSportsCpuData::GetCpu(int idx) {
    return &mpCpus[idx];
}

/**
 * @brief Finds a player by its position in the order of tennis
 *
 * @param id Position. The champion is 0
 * @return Player, or NULL if there is none
 */
RPSportsCpuData::Cpu* RPSportsCpuData::FindTns(s32 id) {
    Cpu* pCpu = &mpCpus[CPU_NUM - 1];

    do {
        if (id == pCpu->GetTnsId()) {
            return pCpu;
        }

        pCpu--;
    } while (pCpu >= mpCpus);

    return NULL;
}

/**
 * @brief Finds a player by its position in the order of baseball
 *
 * @param id Position. The champion is 0
 * @return Player, or NULL if there is none
 */
RPSportsCpuData::Cpu* RPSportsCpuData::FindBsb(s32 id) {
    Cpu* pCpu = &mpCpus[CPU_NUM - 1];

    do {
        if (id == pCpu->GetBsbId()) {
            return pCpu;
        }

        pCpu--;
    } while (pCpu >= mpCpus);

    return NULL;
}

/**
 * @brief Finds a player by its position in the order of boxing
 *
 * @param id Position. The champion is 0
 * @return Player, or NULL if there is none
 */
RPSportsCpuData::Cpu* RPSportsCpuData::FindBox(s32 id) {
    Cpu* pCpu = &mpCpus[CPU_NUM - 1];

    do {
        if (id == pCpu->GetBoxId()) {
            return pCpu;
        }

        pCpu--;
    } while (pCpu >= mpCpus);

    return NULL;
}

s32 RPSportsCpuData::GetNum() {
    return CPU_NUM;
}

RPSportsCpuData::Cpu::Cpu() : mpParam(NULL), mIndex(0) {}

s32 RPSportsCpuData::Cpu::GetIndex() {
    return mIndex;
}

s32 RPSportsCpuData::Cpu::GetTnsHand() {
    return mpParam->tnsHand;
}

s32 RPSportsCpuData::Cpu::GetBsbBatHand() {
    return mpParam->bsbBatHand;
}

s32 RPSportsCpuData::Cpu::GetBsbPitchHand() {
    return mpParam->bsbPitchType & 1;
}

/**
 * @brief Gets how the player pitches in baseball
 *
 * @return 0 for the normal throw, anything else for a side throw
 */
s32 RPSportsCpuData::Cpu::GetBsbPitchForm() {
    return mpParam->bsbPitchType >> 1;
}

s32 RPSportsCpuData::Cpu::GetBoxHand() {
    return mpParam->boxHand;
}

s32 RPSportsCpuData::Cpu::GetTnsId() {
    return mpParam->tnsId;
}

s32 RPSportsCpuData::Cpu::GetBsbId() {
    return mpParam->bsbId;
}

s32 RPSportsCpuData::Cpu::GetBoxId() {
    return mpParam->boxId;
}

const wchar_t* RPSportsCpuData::Cpu::GetName() {
    return RPSportsBaseScene::GetInstance()->GetMessage()->GetMsg(MSG_CPU_NAME,
                                                                mIndex);
}
