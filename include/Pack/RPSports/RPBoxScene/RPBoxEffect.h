#ifndef RP_SPORTS_BOX_EFFECT_H
#define RP_SPORTS_BOX_EFFECT_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. This header has what RPBoxBoxer needs.

/**
 * @brief Effects and sounds of a boxer
 */
class RPBoxEffect {
public:
    RPBoxEffect(RPBoxBoxer* pBoxer);

    void LoadResource();
    void Reset();
    void Calc();
    void CalcMtx();
    void Entry();
    void UserDraw(u8 viewID);

    /**
     * @brief Tests whether unk3148 is 0
     */
    BOOL IsEnd() const;

public:
    RPBoxBoxer* mpBoxer; // at 0x0
    char unk4[0x3148 - 0x4];
    int unk3148; // at 0x3148
    char unk314C[0x316C - 0x314C];
};

//! @}

#endif
