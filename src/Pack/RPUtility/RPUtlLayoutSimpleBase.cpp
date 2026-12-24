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

/**
 * @brief Mounts a layout archive that is a file of another archive
 *
 * @param pArchive Archive that contains the layout archive
 * @param pName File name of the layout archive
 * @param pAccessor Resource accessor to mount it on
 */
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor) {
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, pName, NULL), NULL);
}
