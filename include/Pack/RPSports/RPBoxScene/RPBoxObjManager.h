#ifndef RP_SPORTS_BOX_OBJ_MANAGER_H
#define RP_SPORTS_BOX_OBJ_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxAudience;
class RPBoxBallManager;
class RPBoxBoxer;
class RPBoxCameraManager;
class RPBoxField;
class RPBoxMiiManager;
class RPBoxPosition;
class RPBoxSandbag;
class RPBoxTraining;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Creates, updates and draws the objects of the scene
 * @details RPBoxScene owns it and calls it in every frame. The base class keeps
 * a list of the objects and updates the active ones. This class decides which
 * objects a mode needs, tells the boxers what to do in each state of RPBoxMain,
 * and runs the collision.
 *
 * In a match the opponents are boxers 0 and 1. In a training boxer 0 is the
 * player and boxer 1 is the trainer.
 */
class RPBoxObjManager : public RPUtlDohObjMgrBase {
public:
    //! Boxers in the ring
    static const int BOXER_MAX = 2;
    //! Boxers in all, with the trainer
    static const int BOXER_ALL_MAX = 3;
    //! Number of the trainer
    static const int BOXER_TRAINER = 2;

public:
    // Implicit constructor
    virtual ~RPBoxObjManager() {} // at 0x8

    virtual void Reset();           // at 0x14
    virtual void Calc();            // at 0x1C
    virtual void CalcPhysics();     // at 0x20
    virtual void Entry();           // at 0x24
    virtual void Exit();            // at 0x28
    virtual void CreateObjects();   // at 0x2C
    virtual void ActivateObjects(); // at 0x30
    virtual void Draw();            // at 0x34

    RPBoxTraining* GetTraining(u8 mode);

    RPBoxBoxer* GetBoxer(u8 i) const {
        return mpBoxers[i];
    }
    RPBoxField* GetField() const {
        return mpField;
    }
    RPBoxAudience* GetAudience() const {
        return mpAudience;
    }
    RPBoxCameraManager* GetCameraManager() const {
        return mpCameraManager;
    }
    RPBoxBallManager* GetBallManager() const {
        return mpBallManager;
    }
    RPBoxSandbag* GetSandbag() const {
        return mpSandbag;
    }
    RPBoxPosition* GetPosition() const {
        return mpPosition;
    }
    RPBoxMiiManager* GetMiiManager() const {
        return mpMiiManager;
    }

private:
    void CalcMatch();
    void CalcTraining();
    void UserDraw();

public:
    RPBoxField* mpField;                    // at 0x40C
    RPBoxAudience* mpAudience;              // at 0x410
    RPBoxBoxer* mpBoxers[BOXER_MAX];        // at 0x414, the ones of this mode
    RPBoxBoxer* mpAllBoxers[BOXER_ALL_MAX]; // at 0x41C
    RPBoxCameraManager* mpCameraManager;    // at 0x428
    RPBoxBallManager* mpBallManager;        // at 0x42C
    RPBoxSandbag* mpSandbag;                // at 0x430
    RPBoxPosition* mpPosition;              // at 0x434
    RPBoxMiiManager* mpMiiManager;          // at 0x438
};

//! @}

#endif
