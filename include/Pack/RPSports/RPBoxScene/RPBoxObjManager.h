#ifndef RP_SPORTS_BOX_OBJ_MANAGER_H
#define RP_SPORTS_BOX_OBJ_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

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
 * @brief Creates and updates everything in the ring
 */
class RPBoxObjManager : public RP_DEBUG_STUB_7 {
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

    /**
     * @brief Gets the object that runs a training mode
     *
     * @param mode See RPBoxMain::EMode
     */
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
    /**
     * @brief Sets what the boxers do in a match
     */
    void CalcMatch();
    /**
     * @brief Sets what the boxers do in a training
     */
    void CalcTraining();
    void UserDraw();

public:
    RPBoxField* mpField;                   // at 0x40C
    RPBoxAudience* mpAudience;             // at 0x410
    RPBoxBoxer* mpBoxers[BOXER_MAX];       // at 0x414
    RPBoxBoxer* mpAllBoxers[BOXER_ALL_MAX]; // at 0x41C
    RPBoxCameraManager* mpCameraManager;   // at 0x428
    RPBoxBallManager* mpBallManager;       // at 0x42C
    RPBoxSandbag* mpSandbag;               // at 0x430
    RPBoxPosition* mpPosition;             // at 0x434
    RPBoxMiiManager* mpMiiManager;         // at 0x438
};

//! @}

#endif
