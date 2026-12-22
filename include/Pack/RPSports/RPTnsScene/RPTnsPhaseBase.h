#ifndef RP_SPORTS_TNS_PHASE_BASE_H
#define RP_SPORTS_TNS_PHASE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the phases of RPTnsSequenceManager
 */
class RPTnsPhaseBase : public RP_DEBUG_STUB_2 {
public:
    RPTnsPhaseBase();
    virtual ~RPTnsPhaseBase() {} // at 0x8

    /**
     * @brief Updates the phase
     */
    virtual void Calc() {} // at 0xC
};

//! @}

#endif
