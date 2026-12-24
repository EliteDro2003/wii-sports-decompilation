#ifndef RP_SPORTS_BOW_NPC_H
#define RP_SPORTS_BOW_NPC_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

class RPBowBallModel;
class RPBowNPCBall;
class RPBowNPCPlayer;
class RPBowSoundObject;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The turns on one of the lanes beside the player's lane
 * @details RPBowNPCManager owns six and starts the turns. Three players share
 * the lane. In a turn, one of them walks to the ball return and to the
 * approach area and throws, goes back for a second ball if pins are left, and
 * returns to the seat.
 */
class RPBowNPC : public IRPSysHostIOSocket {
public:
    // total size: 0x58

    enum EState {
        EState_Idle,            //!< No turn, the ball is out of sight
        EState_WaitPrepareLine, //!< Walking to the approach area
        EState_Prepare,         //!< Standing there for a random time
        EState_Run,             //!< Throwing the ball
        EState_See,             //!< Watching the ball and the pins
        EState_Back,            //!< Getting the second ball, or going back
    };

    //! Players that take turns on the lane
    static const int PLAYER_NUM = 3;

    u32 pad_0x04;                       // offset 0x4, size 0x4
    int mState;                         // offset 0x8, size 0x4 (EState)
    //! Frames since the state started. -1 is just before the first one.
    int mStateTimer;                    // offset 0xC, size 0x4
    //! Set when the ball leaves the hand (not read)
    bool mHasReleasedBall;              // offset 0x10, size 0x1
    bool mIsSecondThrow;                // offset 0x11, size 0x1
    //! In EState_Back: no pin is left, or this was the second throw
    bool mShouldReturnToSeat;           // offset 0x12, size 0x1
    u8 field_0x13;                      // offset 0x13, size 0x1 (not used)
    RPBowLane* mpLane;                  // offset 0x14, size 0x4
    RPBowNPCPlayer* mpNpcs[PLAYER_NUM]; // offset 0x18, size 0xC
    //! Player of the turn. After the turn it stays the same until the next one
    RPBowNPCPlayer* mpCurrentNpc;       // offset 0x24, size 0x4
    int mLaneIdx;                       // offset 0x28, size 0x4 (from 0)
    //! Player of the next turn
    int mNextNpcIdx;                    // offset 0x2C, size 0x4
    //! Pins left standing by the last throw
    PinStatus mPinStatus;               // offset 0x30, size 0x14
    RPBowSoundObject* mpSound;          // offset 0x44, size 0x4
    bool mHasPlayedGutterSfx;           // offset 0x48, size 0x1
    //! Whether to skip the cheers and voices for the result of a throw
    u8 mDisableResultSfx;               // offset 0x49, size 0x1
    u8 field_0x4A;                      // offset 0x4A, size 0x1 (not used)
    u8 field_0x4B;                      // offset 0x4B, size 0x1 (not used)
    RPBowNPCBall* mpBallReturn;         // offset 0x4C, size 0x4
    //! Ball of mpBallReturn that the player has claimed, or -1
    s32 mBallIdx;                       // offset 0x50, size 0x4
    //! Draws the ball in the hand and on the lane
    RPBowBallModel* mpBallModel;        // offset 0x54, size 0x4

    void initAudioActors(int laneIdx);
    void setup(RPBowLane* pLane, RPBowNPCPlayer* pNpc0, RPBowNPCPlayer* pNpc1,
               RPBowNPCPlayer* pNpc2, int laneIdx, RPBowNPCBall* pBallReturn,
               RPBowBallModel* pBallModel);
    int isLaneIdle();
    void setResultSfxDisabled(u8 disabled);
    void activateNpcTurn();
    void update();
    void debugPrintNpcState();

    inline RPBowNPC() {}
};

//! @}

#endif
