#ifndef RP_SPORTS_BOX_PUNCH_HIT_H
#define RP_SPORTS_BOX_PUNCH_HIT_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for these types. Every name is a guess. The
// punch may be the class of the unit RPBoxPunch.

/**
 * @brief Punch, as the object that it hits sees it
 */
struct RPBoxPunchHit {
    char unk0[0x28];
    f32 unk28; // at 0x28
    nw4r::math::VEC3 mDir; // at 0x2C
    char unk38[0x78 - 0x38];
    u16 mCombo; // at 0x78, number of punches before this one
    char unk7A[0xD0 - 0x7A];
    f32 mDamageRate; // at 0xD0
    char unkD4[0xE0 - 0xD4];
    f32 mDamageBase; // at 0xE0
    char unkE4[0xF0 - 0xE4];
    f32 mPower; // at 0xF0, from 0 to 1
    char unkF4[0x110 - 0xF4];
    int mResult; // at 0x110, see RPBoxPunch::EResult
    char unk114[0x118 - 0x114];
    nw4r::math::VEC3 mPos;   // at 0x118
    nw4r::math::VEC3 mForce; // at 0x124

    f32 GetDamage() const {
        return mDamageRate * (unk28 * mPower) + mDamageBase;
    }
};

/**
 * @brief Owner of a collider, see RPUtlCollider::mpUserData
 */
struct RPBoxColliderInfo {
    enum EKind { EKind_Arm, EKind_Body, EKind_Sandbag, EKind_Ball };

    int kind;    // at 0x0
    u16 no;      // at 0x4
    u8 side;     // at 0x6
    u16 part;    // at 0x8
    void* pOwner; // at 0xC
};

//! @}

#endif
