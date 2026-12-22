#ifndef RP_SPORTS_TNS_AVATAR_BASE_H
#define RP_SPORTS_TNS_AVATAR_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsPlayer;
class RPTnsRacket;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the body of a player
 */
class RPTnsAvatarBase : public RP_DEBUG_STUB_2 {
public:
    RPTnsAvatarBase();
    virtual ~RPTnsAvatarBase() {} // at 0x8

    virtual void Reset() {}   // at 0xC
    virtual void PreCalc() {} // at 0x10
    virtual void SubCalc() {} // at 0x14
    virtual void Calc() {}    // at 0x18
    /**
     * @brief Submits the models for drawing
     */
    virtual void Entry() {} // at 0x1C
    virtual void VF_0x20() {} // at 0x20
    /**
     * @brief Starts a swing animation
     */
    virtual void OnSwing(int /* type */) {} // at 0x24
    /**
     * @brief Called after the avatar is given to a player
     */
    virtual void OnSetPlayer() {} // at 0x28

public:
    RPTnsPlayer* mpPlayer;  // at 0x4
    RPTnsRacket* mpRacket;  // at 0x8, only set by RPTnsAvatar
    nw4r::math::VEC3 mPos;  // at 0xC
    RPUtlDir mDir;          // at 0x18
    nw4r::math::VEC3 unk3C; // at 0x3C
};

//! @}

#endif
