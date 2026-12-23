#ifndef RP_SPORTS_BOX_POSITION_H
#define RP_SPORTS_BOX_POSITION_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Start positions of the boxers
 */
class RPBoxPosition {
private:
    char unk0[0x1CC];

public:
    RPBoxPosition();
    virtual ~RPBoxPosition() {} // at 0x8

    void Reset();
    void Calc();
};

//! @}

#endif
