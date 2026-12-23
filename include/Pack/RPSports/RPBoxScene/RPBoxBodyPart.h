#ifndef RP_SPORTS_BOX_BODY_PART_H
#define RP_SPORTS_BOX_BODY_PART_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPUtlCollider;
class RPUtlRigidCollider;

// NOTE: No official symbols exist for these classes. They are in the unit of
// RPBoxBoxer. Every name is a guess, and most members are unknown.

/**
 * @brief Unknown object of a body part
 */
struct RPBoxBodyPartUnk140 {
    char unk0[0x68];
    nw4r::math::VEC3 pos; // at 0x68, position of the part

    void GetPos(nw4r::math::VEC3* pPos) const {
        pPos->x = pos.x;
        pPos->y = pos.y;
        pPos->z = pos.z;
    }
};

/**
 * @brief Base of the parts of a boxer that can hit or be hit
 */
class RPBoxBodyPart {
protected:
    RPBoxBoxer* mpBoxer;         // at 0x0
    RPBoxStateMgr<int> unk4;     // at 0x4
    RPBoxStateMgr<int> unk24;    // at 0x24

public:
    u32 unk44; // at 0x44, bits, set by the objects that the part hits
    char unk48[0x108 - 0x48];
    nw4r::math::MTX34 mMtx; // at 0x108
    char unk138[0x140 - 0x138];
    RPBoxBodyPartUnk140* unk140; // at 0x140

public:
    RPBoxBodyPart(RPBoxBoxer* pBoxer);
    virtual ~RPBoxBodyPart() {} // at 0x8
};

/**
 * @brief Head (guess)
 */
class RPBoxHead : public RPBoxBodyPart {
public:
    char unk148[0x270 - 0x148];
    RPUtlCollider* mpCollider; // at 0x270

public:
    /**
     * @brief Sets the radius of the collider
     */
    void SetColliderKind(int kind);
};

/**
 * @brief Upper body (guess)
 */
class RPBoxBody : public RPBoxBodyPart {
public:
    char unk148[0x4F4 - 0x148];
    RPUtlRigidCollider* mpRigid; // at 0x4F4
    char unk4F8[0x500 - 0x4F8];
};

/**
 * @brief Arm
 */
class RPBoxArm : public RPBoxBodyPart {
public:
    //! Doing nothing in particular (guess)
    static const int ACTION_9 = 9;

private:
    int mSide; // at 0x148
    char unk14C[0x154 - 0x14C];

public:
    RPUtlCollider* mpCollider; // at 0x154

private:
    char unk158[0x3E4 - 0x158];

public:
    int unk3E4; // at 0x3E4, RPBoxDirector stores it when the arm hits

private:
    char unk3E8[0x4D4 - 0x3E8];
    int mAction; // at 0x4D4
    char unk4D8[0x68C - 0x4D8];

public:
    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28
    virtual void VF_0x2C(); // at 0x2C
    virtual void VF_0x30(); // at 0x30
    virtual void VF_0x34(); // at 0x34
    virtual void SetHitFlag(u32 flag); // at 0x38
    virtual BOOL IsCollide();          // at 0x3C

    /**
     * @brief Sets the radius of the collider
     *
     * @param kind 0 for the sandbags, 1 for the balls
     */
    void SetColliderKind(int kind);

    /**
     * @brief Gets the side of this arm, see gRPBoxSideSigns
     */
    int GetSide() const {
        return mSide;
    }
    int GetAction() const {
        return mAction;
    }
};

//! Direction of each side along the X axis
extern const s8 gRPBoxSideSigns[];

//! @}

#endif
