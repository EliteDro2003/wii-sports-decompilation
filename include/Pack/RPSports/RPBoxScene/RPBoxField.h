#ifndef RP_SPORTS_BOX_FIELD_H
#define RP_SPORTS_BOX_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPUtlCollider;
class RPUtlRigidCollider;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Boxing ring and its surroundings
 */
class RPBoxField : public RP_DEBUG_STUB_6 {
public:
    RPBoxField();
    // Implicit destructor, at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    /**
     * @brief Stores the ropes in the replay buffers
     */
    void StoreReplay(u16 index);
    /**
     * @brief Takes the ropes from the replay buffers
     */
    void ApplyReplay(f32 index);

    /**
     * @brief Draws the field in the user draw pass
     */
    void UserDraw();

    /**
     * @brief Tests whether the view that shows every second frame is needed
     */
    BOOL IsDrawCapture() const;

    /**
     * @brief Checks the ropes against the boxers
     */
    void CalcCollision();
    void ApplyCollision();
    /**
     * @brief Checks a rigid body against the floor and the ropes
     */
    void CollideRigid(RPUtlRigidCollider* pRigid);
    /**
     * @brief Checks a single collider against the floor and the ropes
     */
    void CollideSphere(RPUtlCollider* pCollider);

public:
    int unk10[(0xA8 - 0x10) / 4];
    u8 unkA8;                     // at 0xA8, bits
    RPBoxStateMgr<int> mStateMgr; // at 0xAC
    char unkCC[0xD8 - 0xCC];
};

//! @}

#endif
