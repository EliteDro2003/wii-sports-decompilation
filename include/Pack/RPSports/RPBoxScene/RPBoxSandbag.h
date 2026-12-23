#ifndef RP_SPORTS_BOX_SANDBAG_H
#define RP_SPORTS_BOX_SANDBAG_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPBoxField;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runs the sandbag training
 */
class RPBoxSandbag : public RP_DEBUG_STUB_6, public RPBoxTraining {
public:
    //! Number of sandbags
    static const int BAG_MAX = 4;

public:
    RPBoxSandbag();
    // Implicit destructor, at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    virtual void Start();    // at 0xC
    virtual void Finish();   // at 0x10
    virtual BOOL IsFinish(); // at 0x14

    void UserDraw();

    void CalcCollision();
    /**
     * @brief Checks the sandbags against a boxer
     */
    void CollideBoxer(RPBoxBoxer* pBoxer);
    /**
     * @brief Checks the sandbags against the ring
     */
    void CollideField(RPBoxField* pField);
    /**
     * @brief Checks the sandbags against each other
     */
    void CollideBags();
    void ApplyCollision();

public:
    void* mpBags[BAG_MAX];         // at 0x20
    char unk30[0x34 - 0x30];
    u8 unk34[4];                   // at 0x34, color (guess)
    RPBoxStateMgr<int> mStateMgr;  // at 0x38
    RPBoxStateMgr<int> mStateMgr2; // at 0x58
    char unk78[0xA8 - 0x78];
};

//! @}

#endif
