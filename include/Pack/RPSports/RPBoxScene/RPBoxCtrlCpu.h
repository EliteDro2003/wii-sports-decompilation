#ifndef RP_SPORTS_BOX_CTRL_CPU_H
#define RP_SPORTS_BOX_CTRL_CPU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMittPattern.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RPUtlDohStateMgr.h>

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
 * @details From 0 to 255. As a chance, 255 is always.
 */
struct RPBoxCpuParam {
    u8 attack;     // at 0x0, how eager and fast it is in an attack
    u8 move;       // at 0x1, size of the sway, and speed of a dodge
    u8 guardClose; // at 0x2, how close together it holds the gloves
    u8 reaction;   // at 0x3, shorter waits, and chance to use a dodged punch
    u8 power;      // at 0x4, strength of the punches

    u8 startInLine;  // at 0x5, chance to attack in line with the opponent
    u8 startOffLine; // at 0x6, chance to attack out of line
    u8 mainHand;     // at 0x7, chance to begin with the better hand
    u8 again;        // at 0x8, chance to attack again after a failed punch
    u8 combo;        // at 0x9, chance of another punch after a hit

    u8 attackSpeed; // at 0xA, speed of the body in an attack
    u8 closeA;      // at 0xB, chance of RPBoxArmInput::EFlag_CloseA
    u8 counter;     // at 0xC, chance to attack while it dodges a punch
    u8 speed;       // at 0xD, speed to the side, and of the sway
    u8 speedY;      // at 0xE, speed forwards and backwards while it watches
    u8 shift;       // at 0xF, size of random moves of the body

    u8 dodge;      // at 0x10, chance to react to a hit
    u8 unk11;      // at 0x11, never read
    u8 motionTime; // at 0x12, length of the glove motions, 255 is 45 frames
};

/**
 * @brief Behavior of one CPU character, from 0 to 255
 */
struct RPBoxCpuStyle {
    u8 rhythm;    // at 0x0, chance to punch even if it cannot get in line
    u8 swayWidth; // at 0x1, how far it sways
    u8 step;      // at 0x2, a lower guard, and it dodges less
};

/**
 * @brief Decides what a CPU boxer or the trainer does
 * @details Each RPBoxCtrl owns one. The output is mpInputs: the tilt of both
 * hands, the punch flag and the power, as the controllers of a player give
 * them. CalcMitt also counts the points.
 *
 * In a match, Calc runs these steps each frame:
 * 1. Think reacts to hits, dodges and an open guard, and may change the state.
 * 2. The function of the state (EState) runs its current step. It asks for a
 *    lean, a sway or a punch.
 * 3. The function of the motion (EMotion) moves the gloves a little.
 * 4. All of it is mixed into the tilt of each glove.
 *
 * Two values decide when the boxer attacks:
 * - Line: how far the boxers are apart to the side, from the lean of both. In
 *   line (GetAlignRange) is a good time to punch.
 * - Rhythm: mRhythmPhase goes around all the time. From EState_Watch an attack
 *   can only start in one half of it.
 *
 * How often and how fast it acts comes from two tables: RPBoxCpuParam for the
 * skill and RPBoxCpuStyle for the character. Nearly every choice is a random
 * draw against one of these values.
 *
 * The trainer uses CalcMitt instead, which holds the mitts and counts points.
 */
class RPBoxCtrlCpu {
public:
    /**
     * @brief Hand, an index for the arrays below
     */
    enum EHand { EHand_Left, EHand_Right };

    static const int HAND_MAX = 2;

    //! Entries of the skill table
    static const int LEVEL_MAX = 6;
    //! Number of CPU characters
    static const int STYLE_MAX = 41;

    /**
     * @brief What the CPU does
     */
    enum EState {
        EState_Watch,  //!< Moves around and waits for a chance
        EState_Attack, //!< Gets in line and punches
        EState_Dodge,  //!< Gets away from the opponent
        EState_Idle,   //!< Nothing to fight

        EState_Max
    };

    /**
     * @brief Steps of EState_Watch
     */
    enum EWatchStep {
        EWatchStep_Sway,
        EWatchStep_Away,   //!< Moves out of line, never used
        EWatchStep_Follow, //!< Gets in line with the opponent
        EWatchStep_Side,   //!< Steps to a random place
        EWatchStep_Return, //!< Back to where EWatchStep_Side began
    };

    /**
     * @brief Steps of EState_Attack
     */
    enum EAttackStep {
        EAttackStep_Aim,    //!< Gets in line with the opponent
        EAttackStep_WindUp, //!< Picks a hand, moves the gloves
        EAttackStep_Punch,
        EAttackStep_Judge, //!< Decides what follows the punch
        EAttackStep_End = 5, //!< Step 4 does not exist
    };

    /**
     * @brief Steps of EState_Dodge
     */
    enum EDodgeStep {
        EDodgeStep_Select, //!< Picks one of the next three
        EDodgeStep_Away,   //!< Moves out of line
        EDodgeStep_Follow, //!< Stays in line with the opponent
        EDodgeStep_Sway,   //!< Sways around another middle
        EDodgeStep_End,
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
    RPUtlDohStateMgr mStepMgr;        // at 0x50, steps of mStateMgr
    RPBoxCpuParam mParam;             // at 0x64
    RPBoxCpuStyle mStyle;             // at 0x77
    f32 mRhythmPhase;                 // at 0x7C, -1 to 1, decides attacks
    f32 mRhythmSpeed;                 // at 0x80, per frame
    f32 unk84;                        // at 0x84, set to 0, never read
    u16 mBoxId;                       // at 0x88, number of the CPU character
    f32 mLevel;                       // at 0x8C, skill from 0 to 1
    f32 mActiveRatio;                 // at 0x90, 0 before the fight, then 1
    f32 mSwayRatio;                   // at 0x94, 1 in a frame with a sway
    u8 mPunchCount;                   // at 0x98, punches of this attack
    s8 mLastHand;                     // at 0x99, hand of the last punch, or -1
    f32 mSwaySpeed;                   // at 0x9C, sign is the direction
    f32 mSwayWidth;                   // at 0xA0
    f32 mSwayPhase;                   // at 0xA4, -1 to 1
    int mPunchHand;                   // at 0xA8, hand of the next punch
    int mMotionHand;                  // at 0xAC, hand of the motion
    nw4r::math::VEC2 mStepStart;      // at 0xB0, lean before a side step
    nw4r::math::VEC2 mStepEnd;        // at 0xB8, lean after a side step
    nw4r::math::VEC2 mAttackLean;     // at 0xC0, before an attack, never read
    nw4r::math::VEC2 mDodgeLean;      // at 0xC8, foe lean at the start
    nw4r::math::VEC2 mAwayLean;       // at 0xD0, where to get away
    nw4r::math::VEC2 mBaseLean;       // at 0xD8, middle of the sway
    nw4r::math::VEC2 mSway;           // at 0xE0, Y is always 0
    nw4r::math::VEC2 mLean;           // at 0xE8, wanted lean of the body
    nw4r::math::VEC2 mMove;           // at 0xF0, change of mLean, see MoveY
    nw4r::math::VEC2 mMotionSign[HAND_MAX];  // at 0xF8, of mMotionTilt
    nw4r::math::VEC2 mMotionTilt[HAND_MAX];  // at 0x108
    nw4r::math::VEC2 mShakePhase[HAND_MAX];  // at 0x118
    nw4r::math::VEC2 mGuardTilt[HAND_MAX];   // at 0x128, pose of the gloves
    nw4r::math::VEC2 unk138[HAND_MAX];       // at 0x138, set to 0, never read

public:
    RPBoxCtrlCpu(RPBoxCtrl* pCtrl);
    virtual ~RPBoxCtrlCpu() {} // at 0x8

    void Reset();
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

    void MoveX(int speed, f32 target, BOOL unused);
    void MoveY(int speed, f32 target, BOOL unused);

    void Think();
    void SetupParam();

    inline void CalcSway();
    inline void StartSway();
    inline void ShiftBase();
    inline void Punch();
    inline f32 GetSpeedScale() const;
    inline f32 GetAlignRange() const;
    f32 GetAttackRhythm() const;
    inline f32 GetRestRhythm() const;
};

//! @}

#endif
