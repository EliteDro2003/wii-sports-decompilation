#ifndef RP_SPORTS_BOX_CTRL_H
#define RP_SPORTS_BOX_CTRL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxAccAnalyzer;
class RPBoxCtrlCpu;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Turns the controllers or the CPU into moves for a boxer
 */
class RPBoxCtrl : public RPBoxTraining {
public:
    //! Hands of a boxer, 0 is the left one
    static const int HAND_MAX = 2;

    /**
     * @brief What controls the boxer
     */
    enum EMode {
        EMode_Player,
        EMode_Cpu,
        EMode_Mitt, //!< Trainer in the mitt training
        EMode_None, //!< Trainer in the other trainings
    };

    /**
     * @brief Flags of RPBoxArmInput that the boxer does not use
     */
    enum {
        EFlag_Hold = 1 << 0,
        EFlag_Trig = 1 << 1,
        EFlag_Release = 1 << 2,
        EFlag_Punch1 = 1 << 5, //!< Punch is RPBoxAccAnalyzer::EPunch_1
    };

public:
    RPBoxCtrl(RPBoxBoxer* pBoxer);
    virtual ~RPBoxCtrl(); // at 0x8

    virtual void Start();  // at 0xC
    virtual void Finish(); // at 0x10
    virtual BOOL IsFinish() { // at 0x14
        return TRUE;
    }

    void Reset();
    /**
     * @brief Resets what changes between rounds (guess)
     */
    void Restart();
    void Calc();

    /**
     * @brief Shakes the controller when the boxer hits or is hit
     */
    void CalcRumble();

    /**
     * @brief Gets the player that controls the boxer
     * @return Player, or -1 for the CPU
     */
    int GetPlayer();
    /**
     * @brief Gets the controller of the player
     * @return Channel, or -1 for the CPU
     */
    s8 GetChannel();

    EMode GetMode() const {
        return mMode;
    }

private:
    /**
     * @brief Turns the tilt of both hands into the lean of the body
     */
    void CalcLean();
    /**
     * @brief Reads the controllers
     */
    void CalcPlayer();

public:
    RPBoxBoxer* mpBoxer;                        // at 0x10
    EMode mMode;                                // at 0x14
    RPBoxAccAnalyzer* mpAccAnalyzers[HAND_MAX]; // at 0x18
    u16 mWaitFrame;                      // at 0x20, no punch before it ends
    RPBoxArmInput mInputs[HAND_MAX];     // at 0x24
    RPBoxArmInput mLastInputs[HAND_MAX]; // at 0x54
    nw4r::math::VEC3 mAccs[HAND_MAX];    // at 0x84
    f32 mAccLens[HAND_MAX];              // at 0x9C, smoothed
    nw4r::math::VEC3 mLean;              // at 0xA4
    RPBoxCtrlCpu* mpCtrlCpu;             // at 0xB0
    int unkB4[HAND_MAX];                 // at 0xB4
};

//! @}

#endif
