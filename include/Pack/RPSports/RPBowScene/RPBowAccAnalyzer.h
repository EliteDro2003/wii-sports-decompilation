#ifndef RP_SPORTS_BOW_ACC_ANALYZER_H
#define RP_SPORTS_BOW_ACC_ANALYZER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. It is named after its
// unit. The scene's create function allocates 0x14C bytes for it, and the
// functions of this unit read its fields. Its destructor and vtable sit in
// RPBowScene.

/**
 * @brief Analyzes the Wii Remote acceleration of a bowling swing
 */
class RPBowAccAnalyzer : public IRPSysHostIOSocket {
public:
    virtual ~RPBowAccAnalyzer();

    u8 _04[0x8];    // at 0x4
    bool active;    // at 0xC
    u8 _0D[0x3];    // at 0xD
    u8 data[0xDC];  // at 0x10
    u8 _EC[0x60];   // at 0xEC
};

//! @}

#endif
