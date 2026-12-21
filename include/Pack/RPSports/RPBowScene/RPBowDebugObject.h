#ifndef RP_SPORTS_BOW_DEBUG_OBJECT_H
#define RP_SPORTS_BOW_DEBUG_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. The name is a placeholder.

/**
 * @brief Base of many Bowling objects
 * @details The original has a class with an inline destructor between
 * RP_DEBUG_STUB_1 and these objects: their destructors test `this` twice
 * before calling ~RP_DEBUG_STUB_1.
 */
class RPBowDebugObject : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPBowDebugObject() {}
};

//! @}

#endif
