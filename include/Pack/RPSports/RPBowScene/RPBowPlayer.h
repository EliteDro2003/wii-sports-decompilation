#ifndef RP_SPORTS_BOW_PLAYER_H
#define RP_SPORTS_BOW_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneObject.h>

// Forward declarations
class RPSportsFaceChanger;
class RPBowSoundObject;

//! @addtogroup rp_bow
//! @{

/**
 * @brief State of the current throw. RPBowPlayer::ResetThrow clears it
 */
struct RPBowPlayerThrow {
    // total size: 0x5C

    /**
     * @brief Values of mState
     */
    enum EState {
        EState_Wait,   //!< Aims, or waits for the turn
        EState_Walk,   //!< Walks to the lane
        EState_Arrived //!< The time of the walk is over
    };

    u32 mState;                // offset 0x0, size 0x4 (EState)
    int mTimer;                // offset 0x4, size 0x4 (frames in the state)
    float mArmAngle;           // offset 0x8, size 0x4 (in radians: 0 in front,
                               // pi/2 down, pi behind, -pi/2 up)
    bool mIsBackswing;         // offset 0xC, size 0x1
    bool mIsReleased;          // offset 0xD, size 0x1 (not read here)
    u8 pad_0xE[0x2];           // offset 0xE, size 0x2
    float mProgress;           // offset 0x10, size 0x4 (of the walk, 0 to 1)
    float mStartZ;             // offset 0x14, size 0x4 (the walk ends at 0)
    float mWalkAngle;          // offset 0x18, size 0x4 (in radians, 0 is
                               // straight, positive is to the right)
    float mStartX;             // offset 0x1C, size 0x4
    nw4r::math::MTX34 mRotMtx; // offset 0x20, size 0x30
    u8 pad_0x50[0x4];          // offset 0x50, size 0x4
    bool mWasArmLow;           // offset 0x54, size 0x1 (the arm has been below
                               // the shoulder in the backswing)
    u8 mIsCentered;            // offset 0x55, size 0x1 (stands on the aim line,
                               // not next to it)
    u8 pad_0x56[0x2];          // offset 0x56, size 0x2
    int mNextStep;             // offset 0x58, size 0x4 (index of the next
                               // footstep sound)
};

/**
 * @brief A Mii and its reflection in the floor
 */
struct KokeshiGroupPair {
    // total size: 0x8
    RPSysKokeshi* realKokeshi;       // offset 0x0, size 0x4
    RPSysKokeshi* reflectionKokeshi; // offset 0x4, size 0x4
};

/**
 * @brief The bowlers of the player's lane
 * @details RPBowObjManager owns the only one. It holds the Miis of four
 * players, but moves and draws only the current one. The game flows choose that
 * player. RPBowCtrl starts each throw and sets the angle of the arm.
 *
 * The legs and the arms have separate animations: A is for the legs, B for the
 * arms. Each blends over from the previous one in 30 frames. While the player
 * aims and throws, the frame of the arm animation follows the angle of the arm.
 */
class RPBowPlayer : public RPBowSceneObject, public IRPSysHostIOSocket {
public:
    // total size: 0x130
    virtual ~RPBowPlayer();

    enum { PLAYER_MAX = 4, STEP_NUM = 4 };

    u32 mCurrentPlayer;          // offset 0x8, size 0x4
    nw4r::math::VEC3 mPos;       // offset 0xC, size 0xC (for the sound)
    float mModelScale;           // offset 0x18, size 0x4
    float field_0x1C;            // offset 0x1C, size 0x4 (5.0, not read here)
    float field_0x20;            // offset 0x20, size 0x4 (1.8, not read here)
    float mSideOffset;           // offset 0x24, size 0x4 (from the aim line to
                                 // the body, so that the ball is on the line)
    float mArmFollowRate;        // offset 0x28, size 0x4 (1 follows at once)
    float mShadowAlphaScale;     // offset 0x2C, size 0x4
    RPBowPlayerThrow mThrow;     // offset 0x30, size 0x5C
    KokeshiGroupPair mKokeshis[PLAYER_MAX]; // offset 0x8C, size 0x20
    u16 mAnimIdA;                // offset 0xAC, size 0x2
    u16 mAnimIdB;                // offset 0xAE, size 0x2
    float mAnimFrameA;           // offset 0xB0, size 0x4
    float mAnimFrameB;           // offset 0xB4, size 0x4
    u16 mPrevAnimIdA;            // offset 0xB8, size 0x2
    u16 mPrevAnimIdB;            // offset 0xBA, size 0x2
    float mPrevAnimFrameA;       // offset 0xBC, size 0x4
    float mPrevAnimFrameB;       // offset 0xC0, size 0x4
    float mAnimWeightA;          // offset 0xC4, size 0x4 (0 to 1)
    float mAnimWeightB;          // offset 0xC8, size 0x4 (0 to 1)
    float field_0xCC;            // offset 0xCC, size 0x4 (1.0, not read here)
    float field_0xD0;            // offset 0xD0, size 0x4 (0.08, not read here)
    u16 mWalkMoveHandle;         // offset 0xD4, size 0x2 (movement of the body
                                 // in the walk animation)
    u16 mWaitMoveHandle;         // offset 0xD6, size 0x2 (the same for waiting)
    u16 mMoveNode;               // offset 0xD8, size 0x2 (node of both)
    u8 pad_0xDA[0x2];            // offset 0xDA, size 0x2
    nw4r::math::VEC3 mAnmMove;   // offset 0xDC, size 0xC (movement by the leg
                                 // animations, Z is forward)
    float field_0xE8;            // offset 0xE8, size 0x4 (-0.2, not read here)
    float mWalkAnmRate;          // offset 0xEC, size 0x4
    u8 mIsRightHand[PLAYER_MAX]; // offset 0xF0, size 0x4
    RPBowSoundObject* mpSound;   // offset 0xF4, size 0x4
    float mStepFrames[STEP_NUM]; // offset 0xF8, size 0x10 (walk frames of the
                                 // footstep sounds)
    float mStepStrengths[STEP_NUM]; // offset 0x108, size 0x10
    RPGrpModel* mpShadowModel;   // offset 0x118, size 0x4
    float mShadowHeight;         // offset 0x11C, size 0x4
    RPSportsFaceChanger* mpFaceChangers[PLAYER_MAX]; // offset 0x120, size 0x10

    virtual void Reset();
    virtual void Update();
    void SetKokeshi(int index, RPSysKokeshi* realKokeshi,
                    RPSysKokeshi* reflectionKokeshi);
    /**
     * @brief Gets a player's Mii (name is a guess)
     *
     * @param index Player index
     * @param kind 0 for the Mii, 1 for its reflection
     */
    RPSysKokeshi* GetKokeshi(int index, int kind) const {
        return kind == 0 ? mKokeshis[index].realKokeshi
                         : mKokeshis[index].reflectionKokeshi;
    }
    void SetResources(u16 hWalkMove, u16 hWaitMove, u16 moveNode,
                      RPGrpModel* pShadowModel);
    void SetAnimation(u16 animA, u16 animB);
    void ResetThrow(int isAiming, u8 isCentered);
    void StartThrow();
    virtual void SetVisible(bool visible);
    virtual void SetDrawGroup(u8 drawGroup);
};

//! @}

#endif
