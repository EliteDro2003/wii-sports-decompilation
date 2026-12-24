#ifndef RP_SPORTS_TNS_CTRL_CPU_TRAINER_H
#define RP_SPORTS_TNS_CTRL_CPU_TRAINER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Controls the trainer, who serves the balls in "Returning Balls" and
 * "Timing Your Swing"
 *
 * @details The trainer serves one ball after another. In "Returning Balls" a
 * level grows with each serve: the serves follow each other faster and differ
 * more. In "Timing Your Swing" all serves are the same.
 */
class RPTnsCtrlCpuTrainer : public RPTnsCtrl {
public:
    enum EParam {
        EParam_Renzoku,   //!< "Returning Balls"
        EParam_Neraiuchi, //!< "Timing Your Swing"

        EParam_Max
    };

    enum EState {
        EState_Wait,  //!< Waits for the next serve
        EState_Toss,  //!< Tosses the ball
        EState_Serve, //!< Waits to hit the tossed ball

        EState_Max
    };

    /**
     * @brief How the trainer serves
     */
    struct Param {
        BOOL isConstant; // at 0x0, leaves out the long and short pauses
        f32 levelStep;   // at 0x4, added to the level by each serve
        // Range for the largest change of the direction between two serves
        f32 angleMin; // at 0x8, in degrees
        f32 angleMax; // at 0xC, in degrees
    };

public:
    RPTnsCtrlCpuTrainer();
    virtual ~RPTnsCtrlCpuTrainer(); // at 0x8

    virtual void Reset();        // at 0xC
    virtual void OnStartPoint(); // at 0x10
    virtual void PreCalc();      // at 0x14

    virtual void OnServe(RPTnsBall* pBall); // at 0x20

    void LowerLevel();

private:
    typedef void (RPTnsCtrlCpuTrainer::*StateFunc)();

    /**
     * @brief Setting that changes evenly between two levels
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
        EPause_Long,  //!< 100 frames
        EPause_Short, //!< 40 frames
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
    // Frames left to wait. In EState_Serve it stays above 0 until the swing
    int mTimer;             // at 0x10
    int mServeTime;         // at 0x14, frames since the last toss
    f32 mHitHeight;         // at 0x18, the swing starts when the ball is lower
    f32 mAngle;             // at 0x1C, angle of the last serve, in degrees
    f32 mLevel;             // at 0x20, 0-1
    f32 mTossHeight;        // at 0x24, 0-1
    int mServeNum;          // at 0x28, serves since the last short pause
    BOOL mIsPause;          // at 0x2C, makes a sound before the next toss
    LevelValue mSpeed;      // at 0x30, shortens the wait before a toss
    LevelValue mTossRange;  // at 0x44, how much the toss height can change
    LevelValue mAngleRange; // at 0x58, from angleMin to angleMax
    LevelValue mSpin;       // at 0x6C, strength of a topspin or backspin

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
