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
 * @brief Input of a boxer, from the controllers of a player or from the CPU
 * @details Each RPBoxBoxer owns one. Calc fills mInputs each frame and copies
 * them to the boxer. mMode decides where they come from:
 * - For a player, the left hand holds the Nunchuk and the right hand the Wii
 *   Remote, or the other way around for a left-handed Mii. The direction of the
 *   acceleration gives the tilt of each glove, and RPBoxAccAnalyzer finds the
 *   punches.
 * - For the CPU and for the trainer with the mitts, RPBoxCtrlCpu makes them up.
 *
 * It is also the RPBoxTraining of the mitt training. RPBoxCtrlCpu counts the
 * points there.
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
        //! RPBoxAccAnalyzer::EPunch_Straight, not a swing
        EFlag_Straight = 1 << 5,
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
    void Restart();
    void Calc();
    void CalcRumble();

    int GetPlayer();
    s8 GetChannel();

    EMode GetMode() const {
        return mMode;
    }

private:
    void CalcLean();
    void CalcPlayer();

public:
    RPBoxBoxer* mpBoxer;                        // at 0x10
    EMode mMode;                                // at 0x14
    //! One for the Nunchuk and one for the Wii Remote
    RPBoxAccAnalyzer* mpAccAnalyzers[HAND_MAX]; // at 0x18
    u16 mWaitFrame;                      // at 0x20, no punch before it ends
    RPBoxArmInput mInputs[HAND_MAX];     // at 0x24, by arm
    RPBoxArmInput mLastInputs[HAND_MAX]; // at 0x54, of the last frame
    //! Acceleration of the Nunchuk and of the Wii Remote, in g
    nw4r::math::VEC3 mAccs[HAND_MAX];    // at 0x84
    f32 mAccLens[HAND_MAX];              // at 0x9C, smoothed length of mAccs
    nw4r::math::VEC3 mLean;              // at 0xA4, never read, see CalcLean
    RPBoxCtrlCpu* mpCtrlCpu;             // at 0xB0
    int unkB4[HAND_MAX];                 // at 0xB4, set to 0, never read
};

//! @}

#endif
