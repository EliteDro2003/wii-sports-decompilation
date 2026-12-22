#ifndef RP_SPORTS_TNS_CTRL_CPU_TRAINER_H
#define RP_SPORTS_TNS_CTRL_CPU_TRAINER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Controls the trainer, who serves the balls in the training games
 */
class RPTnsCtrlCpuTrainer : public RPTnsCtrl {
public:
    enum EParam { EParam_Renzoku, EParam_Neraiuchi, EParam_Max };

    enum EState { EState_Wait, EState_Toss, EState_Serve, EState_Max };

    /**
     * @brief How the trainer serves
     */
    struct Param {
        BOOL isConstant; // at 0x0, whether the pauses stay the same
        f32 levelStep;   // at 0x4, added to the level by each serve
        f32 angleMin;    // at 0x8, in degrees
        f32 angleMax;    // at 0xC, in degrees
    };

public:
    RPTnsCtrlCpuTrainer();
    virtual ~RPTnsCtrlCpuTrainer(); // at 0x8

    virtual void Reset();        // at 0xC
    virtual void OnStartPoint(); // at 0x10
    virtual void PreCalc();      // at 0x14

    virtual void OnServe(RPTnsBall* pBall); // at 0x20

    /**
     * @brief Halves the level, after a miss of the player
     */
    void LowerLevel();

private:
    typedef void (RPTnsCtrlCpuTrainer::*StateFunc)();

    /**
     * @brief Setting that depends on the level
     */
    struct LevelValue {
        f32 value;    // at 0x0
        f32 levelMin; // at 0x4
        f32 levelMax; // at 0x8
        f32 start;    // at 0xC, value up to levelMin
        f32 end;      // at 0x10, value from levelMax

        LevelValue(f32 min, f32 max, f32 start_, f32 end_)
            : levelMin(min), levelMax(max), start(start_), end(end_) {}

        void Update(f32 level) {
            f32 rate;
            f32 range = levelMax - levelMin;

            if (0.0f == range) {
                if (level > levelMin) {
                    rate = 1.0f;
                } else {
                    rate = 0.0f;
                }
            } else {
                rate = (level - levelMin) / range;
                if (rate >= 1.0f) {
                    rate = 1.0f;
                } else if (rate < 0.0f) {
                    rate = 0.0f;
                }
            }

            value = rate * (end - start) + start;
        }
    };

    enum EPause {
        EPause_None,
        EPause_Long,
        EPause_Short,
    };

    void SetState(int state);
    void StateWait();
    void StateToss();
    void StateServe();

    void UpdateLevel();
    int SelectPause();
    f32 RandomRate();

private:
    int mState;             // at 0xC, see EState
    int mTimer;             // at 0x10
    int mServeTime;         // at 0x14, frames since the last serve
    f32 mHitHeight;         // at 0x18, height of the ball at the serve
    f32 mAngle;             // at 0x1C, angle of the last serve, in degrees
    f32 mLevel;             // at 0x20, 0-1
    f32 mTossHeight;        // at 0x24, 0-1
    int mServeNum;          // at 0x28
    BOOL mIsPause;          // at 0x2C, makes a sound before the next toss
    LevelValue mSpeed;      // at 0x30, shortens the wait before a serve
    LevelValue mTossRange;  // at 0x44
    LevelValue mAngleRange; // at 0x58
    LevelValue mSpin;       // at 0x6C

public:
    static Param sParams[EParam_Max];
    /**
     * @brief Parameters of the current training, set by its sequence
     */
    static Param* spParam;

private:
    static StateFunc sStateFuncs[EState_Max];
};

//! @}

#endif
