#ifndef RP_SPORTS_GOL_DEBUG_OBJECT_H
#define RP_SPORTS_GOL_DEBUG_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

//! @addtogroup rp_gol
//! @{

// NOTE: No official symbols exist for this class. The name is a guess. The
// destructor is inline, so derived destructors test `this` twice
// before they call ~RP_DEBUG_STUB_1.

/**
 * @brief Base of almost every golf class
 */
class RPGolDebugObject : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPGolDebugObject() {} // at 0x8
};

//! @}

#endif
