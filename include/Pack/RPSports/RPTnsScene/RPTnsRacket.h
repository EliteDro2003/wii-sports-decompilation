#ifndef RP_SPORTS_TNS_RACKET_H
#define RP_SPORTS_TNS_RACKET_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlModel.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis racket
 */
class RPTnsRacket : public RPUtlModel {
public:
    RPTnsRacket();
    virtual ~RPTnsRacket(); // at 0x8

    void LoadResource();
    /**
     * @brief Updates the models. Keeps the head out of the court and the net
     *
     * @param pBasePos Position of the player, where the head is always free
     */
    void Calc(const nw4r::math::VEC3* pBasePos);
    void Entry();

public:
    RPUtlModel* mpShadowModel;  // at 0x44
    RPUtlModel* mpColorModel;   // at 0x48
    BOOL mIsColor;              // at 0x4C, shows mpColorModel
    nw4r::math::VEC3 mHeadPos;  // at 0x50

private:
    static const nw4r::math::VEC3 sHeadOffset;
};

//! @}

#endif
