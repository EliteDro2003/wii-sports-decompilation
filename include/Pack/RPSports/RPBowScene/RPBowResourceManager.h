#ifndef RP_SPORTS_BOW_RESOURCE_MANAGER_H
#define RP_SPORTS_BOW_RESOURCE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>

namespace EGG {
class Archive;
}

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. It is named after its
// unit, which holds its vtable and its instance pointer.

/**
 * @brief Holds the Bowling archives and the global parameter file
 * @details RPBowScene creates it, loads it with RPBowResourceManagerLoad and
 * destroys it when the scene exits.
 */
class RPBowResourceManager : public IRPSysHostIOSocket {
public:
    static void CreateInstance();
    static void DestroyInstance();

    RPBowResourceManager() : pGlobalFile(NULL) {}
    virtual ~RPBowResourceManager();

    void* GetGlobalFile() {
        return pGlobalFile;
    }

    void* pGlobalFile;         // at 0x4 (BowExcelGlobal.bin, tuning values)
    EGG::Archive* pCommonArc;  // at 0x8
    EGG::Archive* pLocalArc;   // at 0xC (files that depend on the language)

    static RPBowResourceManager* sInstance;
};

//! @}

#endif
