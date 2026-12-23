#ifndef RP_UTILITY_LYT_OBJECT_H
#define RP_UTILITY_LYT_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Every name is a guess. The
// Boxing layouts derive from it, and the guide layouts of Baseball share its
// empty functions: the copies that the linker kept are in the unit of
// RPBsbSequenceBase (0x802734AC for VF_0x10).

/**
 * @brief Interface of the scene layouts
 */
class RPUtlLytObject : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPUtlLytObject() {} // at 0x8

    virtual void Configure() = 0;                      // at 0xC
    virtual void VF_0x10() {}                          // at 0x10
    virtual void LoadResource(const char* pName) = 0;  // at 0x14
    virtual void Reset() = 0;                          // at 0x18
    virtual void UserDraw() = 0;                       // at 0x1C
    virtual void Calc() = 0;                           // at 0x20
    virtual void Exit() = 0;                           // at 0x24
};

//! @}

#endif
