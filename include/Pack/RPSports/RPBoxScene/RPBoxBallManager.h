#ifndef RP_SPORTS_BOX_BALL_MANAGER_H
#define RP_SPORTS_BOX_BALL_MANAGER_H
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
 * @brief Runs the ball throwing training
 */
class RPBoxBallManager : public RP_DEBUG_STUB_6, public RPBoxTraining {
public:
    //! Number of balls
    static const int BALL_MAX = 128;

public:
    RPBoxBallManager();
    // Implicit destructor, at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20

    virtual void Start();    // at 0xC
    virtual void Finish();   // at 0x10
    virtual BOOL IsFinish(); // at 0x14

    void CalcCollision();
    /**
     * @brief Checks the balls against a boxer
     */
    void CollideBoxer(RPBoxBoxer* pBoxer);
    /**
     * @brief Checks the balls against the ring
     */
    void CollideField(RPBoxField* pField);
    /**
     * @brief Checks the balls against each other, in the last step only
     */
    void CollideBalls();
    void ApplyCollision();

public:
    int unk20;                    // at 0x20
    void* mpBalls[BALL_MAX];      // at 0x24
    RPBoxStateMgr<int> mStateMgr; // at 0x224
    char unk244[0x33C - 0x244];
    int mMotion; // at 0x33C, of the thrower
    char unk340[0x344 - 0x340];
};

//! @}

#endif
