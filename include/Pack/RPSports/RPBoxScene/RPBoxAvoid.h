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
 * @brief Remembers where the head was, to see whether a punch was avoided
 */
class RPBoxAvoid {
public:
    enum EState {
        EState_Off, //!< Moves with the head
        EState_Wait,   //!< Moves with the head until it was still long enough
        EState_Mark,   //!< Stays where the head was
        EState_Dodged,
        EState_Watch,
    };

public:
    RPBoxAvoid();
    // Implicit destructor

    void Reset();

    /**
     * @brief Moves the collider
     *
     * @param pHeadPos Position of the head, in world space
     * @param pMtx Matrix of the boxer
     * @param pInvMtx Inverse of that matrix
     * @param avoid Whether the other boxer does action 14
     */
    void Calc(const nw4r::math::VEC3* pHeadPos, const nw4r::math::MTX34* pMtx,
              const nw4r::math::MTX34* pInvMtx, BOOL avoid);

    /**
     * @brief Tests whether EState_Dodged has just started
     */
    BOOL IsStart() const {
        return mStateMgr.GetState() == EState_Dodged && 0.0f == mStateMgr.GetFrame();
    }

public:
    RPBoxStateMgr<EState> mStateMgr; // at 0x0
    RPUtlCollider* mpCollider;       // at 0x20, an RPBoxAvoidCollider
    nw4r::math::VEC3 mPos;           // at 0x24, in the space of the boxer
    char unk30[0x4C - 0x30];
    bool mEnable; // at 0x4C
};

//! @}

#endif
