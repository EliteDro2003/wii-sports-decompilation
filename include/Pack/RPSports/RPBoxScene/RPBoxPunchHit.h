#ifndef RP_SPORTS_BOX_PUNCH_HIT_H
#define RP_SPORTS_BOX_PUNCH_HIT_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for these types. Every name is a guess.

/**
 * @brief View of an RPBoxPunch for the target that it hits
 * @details RPBoxPunch::ApplyHit casts the punch to this type, so the layout has
 * to be the same. The members have the names of that class. The gaps are
 * members that no target reads.
 */
struct RPBoxPunchHit {
    char unk0[0x28];
    f32 mPower;            // at 0x28
    nw4r::math::VEC3 mDir; // at 0x2C
    char unk38[0x78 - 0x38];
    u16 mCombo; // at 0x78
    char unk7A[0xD0 - 0x7A];
    f32 mDamageRate; // at 0xD0
    char unkD4[0xE0 - 0xD4];
    f32 mDamageBase; // at 0xE0
    char unkE4[0xF0 - 0xE4];
    f32 mHitPower; // at 0xF0
    char unkF4[0x110 - 0xF4];
    int mResult; // at 0x110, see RPBoxPunch::EResult
    char unk114[0x118 - 0x114];
    nw4r::math::VEC3 mPos;   // at 0x118
    nw4r::math::VEC3 mForce; // at 0x124

    /**
     * @brief Gets the damage, see RPBoxPunch::GetDamage
     */
    f32 GetDamage() const {
        return mDamageRate * (mPower * mHitPower) + mDamageBase;
    }
};

/**
 * @brief Tells what a collider belongs to, see RPUtlCollider::mpUserData
 * @details Each collider makes its own one. The other side of a collision reads
 * it to decide what happens.
 */
struct RPBoxColliderInfo {
    enum EKind {
        EKind_Boxer, //!< Any part of a boxer, or its RPBoxAvoid
        EKind_Field, //!< Floor or wall, see RPBoxField
        EKind_Sandbag,
        EKind_Ball
    };

    int kind; // at 0x0
    //! Of the boxer, the sandbag or the ball. A leg does not set it
    u16 no; // at 0x4
    //! Boxer: ESidePart in RPBoxBoxer.cpp. Field: kind of its collider. A
    //! sandbag does not set it, so it stays 0
    u8 partKind;  // at 0x6
    u16 partNo;   // at 0x8, for a part with more than one collider
    void* pOwner; // at 0xC, part of the boxer, or the object
};

//! @}

#endif
