#ifndef RP_SPORTS_TNS_POLE_H
#define RP_SPORTS_TNS_POLE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>

#include <revolution/GX.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysEffect;
class RPTnsSound;
class RPUtlModel;
template <typename T> class RPTnsObjPool;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Goal between two poles, for the training Timing Your Swing (Neraiuchi)
 *
 * @details RPTnsObjManager owns it. The goal is a flat box that lets light
 * through, on the baseline of the far end. It moves to one side, waits there,
 * gets narrower and moves to the other side. Balls fly through it. They leave a
 * mark and make it flash, and RPTnsRuleNeraiuchi counts them.
 */
class RPTnsPole : public RPTnsObjBase {
public:
    enum { cPoleNum = 2, cMarkNum = 50 };

    /**
     * @brief What the goal does
     */
    enum EState {
        EState_Stop,   //!< Before Start
        EState_Wait,   //!< Stays at a side
        EState_Shrink, //!< Gets narrower at the side, then turns around
        EState_Move,   //!< Moves to the other side
        EState_Grow,   //!< Gets wider, then moves on

        EState_Max
    };

    /**
     * @brief Result of CheckGoal
     */
    enum EGoal {
        EGoal_None, //!< In front of the goal, next to it or above it
        EGoal_Hit,  //!< In the goal
        EGoal_Pass, //!< Too far behind the goal
    };

    /**
     * @brief Mark that a ball leaves on the goal
     */
    struct Mark {
        RPSysEffect* pEffect; // at 0x0
        nw4r::math::VEC3 pos; // at 0x4, X is relative to the goal
        f32 alpha;            // at 0x10, 0-1

        Mark() {}

        void Start(const nw4r::math::VEC3& rPos);
    };

public:
    RPTnsPole();
    virtual ~RPTnsPole() {} // at 0x8

    virtual void OnReset();                                 // at 0xC
    virtual void LoadResource();                            // at 0x10
    virtual void Calc();                                    // at 0x1C
    virtual void CalcModel();                               // at 0x24
    virtual void DrawAfterBall();                           // at 0x2C
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34

    void Widen();
    void Start();

    BOOL IsBehindGoal(const nw4r::math::VEC3* pPos) const;

private:
    typedef void (RPTnsPole::*StateFunc)();

    void SetState(int state) DECOMP_DONT_INLINE;

    static void BlendColor(GXColor* pOut, const GXColor& rA, const GXColor& rB,
                           f32 t);

    void StateStop();
    void StateWait();
    void StateShrink();
    void StateMove();
    void StateGrow();

    int CheckGoal(const nw4r::math::VEC3* pPos, f32 radius) DECOMP_DONT_INLINE;
    BOOL CollidePole(const nw4r::math::VEC3* pPolePos,
                     const nw4r::math::VEC3* pBallPos, f32 radius,
                     nw4r::math::VEC3* pNormal, f32* pDepth) const;

private:
    int unk8;                       // at 0x8, never used
    int mState;                     // at 0xC, see EState
    f32 mPosX;                      // at 0x10, center of the goal
    f32 mWidth;                     // at 0x14
    f32 mGrowWidth;                 // at 0x18, width at the end of EState_Grow
    GXColor mColor;                 // at 0x1C
    f32 mSpeed;                     // at 0x20, X per frame
    int mTimer;                     // at 0x24, frames left in the state
    f32 mFlash;                     // at 0x28, 1 when a ball hits the goal
    RPTnsSound* mpSound;            // at 0x2C, follows the goal, plays nothing
    RPTnsObjPool<Mark>* mpMarks;    // at 0x30
    RPUtlModel* mpModels[cPoleNum]; // at 0x34

    static StateFunc sStateFuncs[EState_Max];
};

//! @}

#endif
