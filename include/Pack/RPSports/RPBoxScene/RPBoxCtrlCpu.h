#ifndef RP_SPORTS_BOX_CTRL_CPU_H
#define RP_SPORTS_BOX_CTRL_CPU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMittPattern.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_3.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxCtrl;
struct RPBoxArmInput;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Behavior that depends on the skill of a CPU boxer
 * @details Most values are chances, where 255 is always.
 */
struct RPBoxCpuParam {
    u8 attack;     // at 0x0, how often it attacks
    u8 move;       // at 0x1, how much it moves around
    u8 guardWidth; // at 0x2, distance between the gloves
    u8 reaction;   // at 0x3
    u8 power;      // at 0x4, strength of the punches

    u8 startNear; // at 0x5, starts an attack inside its reach
    u8 startFar;  // at 0x6, starts an attack outside its reach
    u8 mainHand;  // at 0x7, attacks with the better hand first
    u8 again;     // at 0x8, attacks again after a hit
    u8 combo;     // at 0x9, keeps punching after a hit

    u8 attackSpeed; // at 0xA
    u8 closeA;      // at 0xB, sets RPBoxArmInput::EFlag_CloseA
    u8 counter;     // at 0xC, attacks when the opponent does action 2
    u8 speed;       // at 0xD
    u8 speedY;      // at 0xE
    u8 shift;       // at 0xF, how far the guard moves at random

    u8 dodge;      // at 0x10, moves when it is in action 13
    u8 unk11;      // at 0x11
    u8 motionTime; // at 0x12, length of the arm motions

    void SetAttack(u8 attack_, u8 move_, u8 guardWidth_, u8 reaction_,
                   u8 power_) {
        attack = attack_;
        move = move_;
        guardWidth = guardWidth_;
        reaction = reaction_;
        power = power_;
    }
    void SetStart(u8 near_, u8 far_, u8 mainHand_, u8 again_, u8 combo_) {
        startNear = near_;
        startFar = far_;
        mainHand = mainHand_;
        again = again_;
        combo = combo_;
    }
    void SetSpeed(u8 attackSpeed_, u8 closeA_, u8 counter_, u8 speed_,
                  u8 speedY_, u8 shift_) {
        attackSpeed = attackSpeed_;
        closeA = closeA_;
        counter = counter_;
        speed = speed_;
        speedY = speedY_;
        shift = shift_;
    }
    void SetOther(u8 dodge_, u8 unk11_, u8 motionTime_) {
        dodge = dodge_;
        unk11 = unk11_;
        motionTime = motionTime_;
    }
};

/**
 * @brief Behavior of one CPU character
 */
struct RPBoxCpuStyle {
    u8 rhythm;    // at 0x0, how the opponent changes the speed of the guard
    u8 swayWidth; // at 0x1
    u8 step;      // at 0x2, steps in after a dodge
};

/**
 * @brief Decides what a CPU boxer or the trainer does
 */
class RPBoxCtrlCpu {
public:
    static const int HAND_MAX = 2;

    //! Entries of the skill table
    static const int LEVEL_MAX = 6;
    //! Number of CPU characters
    static const int STYLE_MAX = 41;

    /**
     * @brief What the CPU does
     */
    enum EState {
        EState_Watch,  //!< Sways and waits for a chance
        EState_Attack, //!< Moves close and punches
        EState_Dodge,  //!< Moves away
        EState_Idle,   //!< Nothing to fight

        EState_Max
    };

    /**
     * @brief How the gloves move on their own
     */
    enum EMotion {
        EMotion_None,
        EMotion_Both,   //!< Both up and down once
        EMotion_Circle, //!< One in a circle
        EMotion_One,    //!< One up and down once

        EMotion_Max
    };

public:
    RPBoxCtrl* mpCtrl;                // at 0x0
    RPBoxArmInput* mpInputs;          // at 0x4
    RPBoxArmInput* mpLastInputs;      // at 0x8
    RPBoxMittPattern* mpMittPattern;  // at 0xC, only for the trainer
    RPBoxStateMgr<EState> mStateMgr;  // at 0x10
    RPBoxStateMgr<EMotion> mMotionMgr; // at 0x30
    RP_DEBUG_STUB_3 mStepMgr;         // at 0x50, steps of mStateMgr
    RPBoxCpuParam mParam;             // at 0x64
    RPBoxCpuStyle mStyle;             // at 0x77
    f32 mGuardPhase;                  // at 0x7C, -1 to 1
    f32 mGuardSpeed;                  // at 0x80
    f32 unk84;                        // at 0x84
    u16 mBoxId;                       // at 0x88, number of the CPU character
    f32 mLevel;                       // at 0x8C, skill from 0 to 1
    f32 mActiveRatio;                 // at 0x90, 0 before the fight, then 1
    f32 mSwayRatio;                   // at 0x94
    u8 mPunchCount;                   // at 0x98, punches of this attack
    s8 mLastHand;                     // at 0x99
    f32 mSwaySpeed;                   // at 0x9C
    f32 mSwayWidth;                   // at 0xA0
    f32 mSwayPhase;                   // at 0xA4, -1 to 1
    int mPunchHand;                   // at 0xA8
    int mMotionHand;                  // at 0xAC
    nw4r::math::VEC2 mStepStart;      // at 0xB0
    nw4r::math::VEC2 mStepEnd;        // at 0xB8
    nw4r::math::VEC2 unkC0;           // at 0xC0, lean before an attack
    nw4r::math::VEC2 mDodgeLean;      // at 0xC8, lean of the opponent
    nw4r::math::VEC2 mAwayLean;       // at 0xD0, where to get away
    nw4r::math::VEC2 mBaseLean;       // at 0xD8
    nw4r::math::VEC2 mSway;           // at 0xE0
    nw4r::math::VEC2 mLean;           // at 0xE8, wanted lean of the body
    nw4r::math::VEC2 mMove;           // at 0xF0
    nw4r::math::VEC2 mMotionRatio[HAND_MAX]; // at 0xF8
    nw4r::math::VEC2 mMotionTilt[HAND_MAX];  // at 0x108
    nw4r::math::VEC2 mShakePhase[HAND_MAX];  // at 0x118
    nw4r::math::VEC2 mGuardTilt[HAND_MAX];   // at 0x128
    nw4r::math::VEC2 unk138[HAND_MAX];       // at 0x138

public:
    RPBoxCtrlCpu(RPBoxCtrl* pCtrl);
    virtual ~RPBoxCtrlCpu() {} // at 0x8

    void Reset();
    /**
     * @brief Resets what changes between rounds (guess)
     */
    void Restart();
    void Calc();

    void StartMitt();
    void FinishMitt();
    void CalcMitt();

private:
    typedef void (RPBoxCtrlCpu::*StateFunc)(int step, f32 frame,
                                            f32 stepFrame);
    typedef void (RPBoxCtrlCpu::*MotionFunc)(f32 frame, f32 ratio);

    void StateWatch(int step, f32 frame, f32 stepFrame);
    void StateAttack(int step, f32 frame, f32 stepFrame);
    void StateDodge(int step, f32 frame, f32 stepFrame);
    void StateIdle(int step, f32 frame, f32 stepFrame);

    void MotionNone(f32 frame, f32 ratio);
    void MotionBoth(f32 frame, f32 ratio);
    void MotionCircle(f32 frame, f32 ratio);
    void MotionOne(f32 frame, f32 ratio);

    /**
     * @brief Leans towards a target, or away from it
     *
     * @param speed Speed up to 255, negative to get away
     * @param target Target
     * @param unused Not used, always false
     */
    void MoveX(int speed, f32 target, BOOL unused);
    void MoveY(int speed, f32 target, BOOL unused);

    /**
     * @brief Picks the next state
     */
    void Think();
    /**
     * @brief Sets up the behavior for the skill and the character
     */
    void SetupParam();

    inline void CalcSway();
    inline void StartSway();
    inline void ShiftBase();
    inline void Punch();
    inline f32 GetReachRatio() const;
    inline bool IsInReach() const;
};

//! @}

#endif
