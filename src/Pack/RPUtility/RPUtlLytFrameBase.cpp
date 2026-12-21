#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

void RPUtlLytFrameBase::Draw() {}

void RPUtlLytFrameBase::Calc() {}

void RPUtlLytFrameBase::Reset() {}

RPUtlLytFrameBase::RPUtlLytFrameBase() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
}

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor) {
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, pName, NULL), NULL);
}
