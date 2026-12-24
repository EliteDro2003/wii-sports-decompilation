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
 * @brief Racket of a player
 *
 * @details RPTnsPlayer owns it. RPTnsAvatar puts it in the hand of the player
 * and then calls Calc. It has two more models: one for the shadow, and one in a
 * single color for a player that is drawn as a shade.
 */
class RPTnsRacket : public RPUtlModel {
public:
    RPTnsRacket();
    virtual ~RPTnsRacket(); // at 0x8

    void LoadResource();
    void Calc(const nw4r::math::VEC3* pBasePos);
    void Entry();

public:
    RPUtlModel* mpShadowModel; // at 0x44
    RPUtlModel* mpColorModel;  // at 0x48, in a single color
    BOOL mIsColor;             // at 0x4C, draws mpColorModel instead
    nw4r::math::VEC3 mHeadPos; // at 0x50, before Calc moves the racket out

private:
    //! Center of the head, from the hand
    static const nw4r::math::VEC3 sHeadOffset;
};

//! @}

#endif
