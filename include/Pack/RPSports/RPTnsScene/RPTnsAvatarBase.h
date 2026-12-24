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
 *
 * @details RPTnsPlayer uses one avatar at a time and calls its virtual
 * functions. Before Calc it sets mPos and mDir. RPTnsAvatar is the only derived
 * class.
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
    /**
     * @brief Called when the player tosses the ball for a serve
     */
    virtual void OnToss() {} // at 0x20
    /**
     * @brief Called when the player starts a swing
     *
     * @param type Swing, RPTnsSwing::EState
     */
    virtual void OnSwing(int /* type */) {} // at 0x24
    /**
     * @brief Called after the avatar is given to a player
     */
    virtual void OnSetPlayer() {} // at 0x28

public:
    RPTnsPlayer* mpPlayer;     // at 0x4
    RPTnsRacket* mpRacket;     // at 0x8, the player owns it
    nw4r::math::VEC3 mPos;     // at 0xC
    RPUtlDir mDir;             // at 0x18
    nw4r::math::VEC3 mViewPos; // at 0x3C, of the drawn model, also in a replay
};

//! @}

#endif
