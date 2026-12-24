#ifndef RP_SPORTS_BOW_NPCBALL_H
#define RP_SPORTS_BOW_NPCBALL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowModelPair.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief One ball of RPBowNPCBall
 */
struct BallReturnBall {
    // total size: 0x28
    //! Relative to the ball return. Only Z changes.
    nw4r::math::VEC3 mPos;       // offset 0x0, size 0xC
    nw4r::math::VEC3 unkVec_0xC; // offset 0xC, size 0xC (not used)
    //! Along Z, per frame
    float mSpeed;                // offset 0x18, size 0x4
    //! Roll angle in radians
    float mAngle;                // offset 0x1C, size 0x4
    //! How far the other balls push this one along Z in this frame
    float mPushZ;                // offset 0x20, size 0x4
    //! A player has chosen the ball
    bool mClaimedByNPC;          // offset 0x24, size 0x1
    //! Else a player holds the ball or has thrown it
    bool mIsOnRack;              // offset 0x25, size 0x1
    char pad_0x26[0x2];          // offset 0x26, size 0x2
};

/**
 * @brief A ball return of the other lanes, with four balls
 * @details RPBowObjManager owns four. The balls roll along Z to the end of the
 * return and stop there one behind the other. A player claims a ball, takes it
 * off the return, and after the throw it comes back at the start.
 *
 * The ball on the lane is not one of these but an RPBowBallModel, which gets
 * the color of the ball that the player took.
 */
class RPBowNPCBall : public RPBowDebugObject, public IRPSysHostIOSocket {
public:
    // total size: 0xDC

    static const int BALL_NUM = 4;

    virtual ~RPBowNPCBall();

    RPGrpModelPair mModels[BALL_NUM]; // offset 0x8, size 0x20
    //! Kind of each ball as in RPBowBallModel::models, 0 to 3
    s32 mColors[BALL_NUM];            // offset 0x28, size 0x10
    int mRackIndex;                   // offset 0x38, size 0x4
    BallReturnBall mBalls[BALL_NUM];  // offset 0x3C, size 0xA0

    void initBallReturnRack(s32 index);
    void initBall(s32 index, RPGrpModel* pRealModel,
                  RPGrpModel* pReflectionModel, s32 color);
    virtual void Reset();
    int selectBallForNPC();
    void removeBallFromRack(s32 index);
    bool isBallOnRack(s32 index);
    void spawnBallOnRack(s32 index);
    void releaseBallFromNPC(s32 index);
    s32 getBallColor(s32 index);
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
};

/**
 * @brief Places of the ball returns and constants of their balls
 */
struct BallReturnRackConstants {
    // total size: 0x3C
    nw4r::math::VEC3 mPositionOffsets[4]; // offset 0x0, size 0x30
    //! Z at which the first ball stops, relative to the ball return
    float mEndZ;                          // offset 0x30, size 0x4
    float mBallRadius;                    // offset 0x34, size 0x4
    //! Along Z, per frame
    float mAcceleration;                  // offset 0x38, size 0x4
};

extern BallReturnRackConstants gBallReturnRackConstants;

//! @}

#endif
