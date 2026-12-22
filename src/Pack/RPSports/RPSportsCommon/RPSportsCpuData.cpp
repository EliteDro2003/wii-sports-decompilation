#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysMiddleDB.h>
#include <Pack/RPKernel/RPSysMiddleDBGenInfo.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <RPSports/RPSportsCommon/RPSportsAppMiiManager.h>
#include <RPSports/RPSportsCommon/RPSportsCpuData.h>

// TODO: Stand-in for RPSportsBaseScene, whose members are not known yet.
struct UnkSceneObj {
    u8 _00[0x60];
    RPSysMessage* pMessage; // at 0x60
};

extern "C" UnkSceneObj* lbl_804BF730;

// The functions are written in reverse address order (-inline deferred).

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
    return lbl_804BF730->pMessage->GetMsg(19000, mIndex);
}
