#ifndef RP_SPORTS_BOX_AVOID_H
#define RP_SPORTS_BOX_AVOID_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPUtlCollider;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Finds out whether the boxer dodges a punch with the head
 * @details Owned by RPBoxBoxer. When the other boxer starts a punch, it keeps
 * the place of the head and puts a small collider there. Once the head no
 * longer touches it (RPBoxBoxer::CollideSelf), the head has dodged. Punches
 * that touch the collider after that hit nothing but the old place.
 */
class RPBoxAvoid {
public:
    /**
     * @brief State
     */
    enum EState {
        EState_Off,    //!< Not in use
        EState_Wait,   //!< No punch, or too soon after the last one
        EState_Mark,   //!< Keeps the place of the head, lasts one step
        EState_Dodged, //!< The head has left the place, until the punch ends
        EState_Watch,  //!< Waits for the head to leave the place
    };

public:
    RPBoxAvoid();
    // Implicit destructor

    void Reset();
    void Calc(const nw4r::math::VEC3* pHeadPos, const nw4r::math::MTX34* pMtx,
              const nw4r::math::MTX34* pInvMtx, BOOL avoid);

    /**
     * @brief Tests whether EState_Dodged has just started
     */
    BOOL IsStart() const {
        return mStateMgr.GetState() == EState_Dodged &&
               0.0f == mStateMgr.GetFrame();
    }

public:
    RPBoxStateMgr<EState> mStateMgr; // at 0x0
    RPUtlCollider* mpCollider;       // at 0x20, an RPBoxAvoidCollider
    //! Kept place of the head, in the space of the boxer
    nw4r::math::VEC3 mPos;           // at 0x24
    char unk30[0x4C - 0x30];         // at 0x30, unused
    bool mEnable;                    // at 0x4C, set by the boxer in every step
};

//! @}

#endif
