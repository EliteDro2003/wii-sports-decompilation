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
 * @brief Goal between two poles on the training wall
 *
 * @details The goal moves from side to side. Balls that hit the wall between
 * the poles leave a mark.
 */
class RPTnsPole : public RPTnsObjBase {
public:
    enum { cPoleNum = 2, cMarkNum = 50 };

    enum EState {
        EState_Stop,
        EState_Wait,   // At a side of the wall
        EState_Shrink, // Gets narrower and turns around
        EState_Move,
        EState_Grow, // Gets wider

        EState_Max
    };

    /**
     * @brief Result of CheckGoal
     */
    enum EGoal {
        EGoal_None,
        EGoal_Hit,  // Touches the wall inside the goal
        EGoal_Pass, // Too far behind the wall
    };

    /**
     * @brief Mark that a ball leaves on the wall
     */
    struct Mark {
        RPSysEffect* pEffect; // at 0x0
        nw4r::math::VEC3 pos; // at 0x4, X is relative to the goal
        f32 alpha;            // at 0x10

        Mark() {}

        void Start(const nw4r::math::VEC3& rPos);
    };

public:
    RPTnsPole();
    virtual ~RPTnsPole() {} // at 0x8

    virtual void OnReset();                                // at 0xC
    virtual void LoadResource();                           // at 0x10
    virtual void Calc();                                   // at 0x1C
    virtual void CalcModel();                              // at 0x24
    virtual void DrawAfterBall();                          // at 0x2C
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34

    /**
     * @brief Makes the goal wider
     */
    void Widen();
    /**
     * @brief Starts to move the goal
     */
    void Start();

    /**
     * @brief Tests whether a position is behind the wall
     */
    BOOL IsBehindWall(const nw4r::math::VEC3* pPos) const;

private:
    typedef void (RPTnsPole::*StateFunc)();

    void SetState(int state) DECOMP_DONT_INLINE;

    /**
     * @brief Blends two colors
     *
     * @param[out] pOut Result
     * @param rA Color when t is 0
     * @param rB Color when t is 1
     */
    static void BlendColor(GXColor* pOut, const GXColor& rA, const GXColor& rB,
                           f32 t);

    void StateStop();
    void StateWait();
    void StateShrink();
    void StateMove();
    void StateGrow();

    /**
     * @brief Tests a ball against the goal (see EGoal)
     */
    int CheckGoal(const nw4r::math::VEC3* pPos,
                  f32 radius) const DECOMP_DONT_INLINE;
    /**
     * @brief Tests a ball against one of the poles
     *
     * @param pPolePos Center of the pole
     * @param pBallPos Position of the ball
     * @param radius Radius of the ball
     * @param[out] pNormal Direction from the pole to the ball
     * @param[out] pDepth How deep the ball is in the pole
     * @return Whether they touch
     */
    BOOL CollidePole(const nw4r::math::VEC3* pPolePos,
                     const nw4r::math::VEC3* pBallPos, f32 radius,
                     nw4r::math::VEC3* pNormal, f32* pDepth) const;

private:
    int unk8;                      // at 0x8
    int mState;                    // at 0xC, see EState
    f32 mPosX;                     // at 0x10, center of the goal
    f32 mWidth;                    // at 0x14
    f32 mGrowWidth;                // at 0x18, width at the end of EState_Grow
    GXColor mColor;                // at 0x1C
    f32 mSpeed;                    // at 0x20
    int mTimer;                    // at 0x24
    f32 mFlash;                    // at 0x28, 1 when a ball hits the goal
    RPTnsSound* mpSound;           // at 0x2C
    RPTnsObjPool<Mark>* mpMarks;   // at 0x30
    RPUtlModel* mpModels[cPoleNum]; // at 0x34

    static StateFunc sStateFuncs[EState_Max];
};

//! @}

#endif
