#ifndef RP_SPORTS_TNS_PLAYER_MOVE_WALK_BASE_H
#define RP_SPORTS_TNS_PLAYER_MOVE_WALK_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the movements that walk to the ball
 */
class RPTnsPlayerMoveWalkBase : public RPTnsPlayerMoveBase {
public:
    enum { cTargetNum = 32 };

    /**
     * @brief Point of the ball's path that the player can walk to
     */
    struct Target {
        nw4r::math::VEC3 pos; // at 0x0
        f32 time;             // at 0xC
        int side;             // at 0x10, RPTnsPlayer::ESide or 3
    };

public:
    RPTnsPlayerMoveWalkBase();
    virtual ~RPTnsPlayerMoveWalkBase() {} // at 0x8

    virtual void OnReset();                               // at 0xC
    virtual void PreCalc();                               // at 0x10
    virtual void SubCalc();                               // at 0x14
    virtual void Calc();                                  // at 0x18
    virtual void OnStartPoint();                          // at 0x1C
    virtual void VF_0x24(int arg0);                       // at 0x24
    virtual void OnTeamShot(RPTnsBall* pBall);            // at 0x28
    virtual void OnSwing();                               // at 0x34
    virtual void OnEnemyBallPath(RPTnsBall* pBall);       // at 0x38
    virtual int VF_0x40() {
        return mpTarget->side;
    } // at 0x40
    virtual void VF_0x44(int arg0);                       // at 0x44
    virtual void VF_0x48() {}                             // at 0x48
    virtual void VF_0x4C() {}                             // at 0x4C
    /**
     * @brief Tests whether the player can reach a point
     */
    virtual BOOL VF_0x50(const nw4r::math::VEC3* pPos);   // at 0x50

    /**
     * @brief Reacts to a surface that a part of the player touches
     *
     * @param pNormal Normal of the surface
     * @param part Part of the player
     * @param depth How deep the player is in the surface
     * @param friction Friction of the surface
     * @param bounce Part of the speed that is kept
     */
    void Collide(const nw4r::math::VEC3* pNormal, int part, f32 depth,
                 f32 friction, f32 bounce);

    /**
     * @brief Walks to a point between the position and the target
     *
     * @param pOffset Offset to add to the position (optional)
     * @param rate Rate between the position (0) and the target (1)
     */
    void SetTargetRate(const nw4r::math::VEC3* pOffset, f32 rate);

protected:
    /**
     * @brief Fills the targets from the path of a ball
     */
    void UpdateTargets(RPTnsBall* pBall);
    inline void FillTargets(RPTnsBall* pBall);

    /**
     * @brief Picks the first target that the player can reach in time
     */
    void SelectTarget();
    /**
     * @brief Starts the step or the jump of a swing
     */
    void StartSwing();
    /**
     * @brief Updates the direction of the player
     */
    void CalcDir();
    /**
     * @brief Slows a CPU down as it walks
     */
    void CalcTired();
    /**
     * @brief Collides the player with the court
     *
     * @param arg0 Passed to RPTnsObjManager::CollidePlayer
     */
    void CalcCollision(int arg0);

    /**
     * @brief Sets every target to one point (does not change mpTarget)
     */
    void SetTargets(const nw4r::math::VEC3& rPos, f32 time, int side) {
        Target* p = &mTargets[cTargetNum - 1];
        do {
            p->pos = rPos;
            p->time = time;
            p->side = side;
        } while (--p >= &mTargets[0]);
    }

protected:
    nw4r::math::VEC3 mWalkPos;       // at 0x4C, mPos follows it
    Target mTargets[cTargetNum];     // at 0x58, last on the path first
    Target* mpTarget;                // at 0x2D8
    nw4r::math::VEC3 mStepVelocity;  // at 0x2DC, from the step of a swing
    f32 mWalkSpeed;                  // at 0x2E8
    nw4r::math::VEC3 mLean;          // at 0x2EC, added to the up axis
    int mSwingTime;                  // at 0x2F8, steps until the player walks
    int mLeanTime;                   // at 0x2FC, mSwingTime to stand up at
    BOOL mIsReturn;                  // at 0x300, walks back after a shot
    BOOL mIsStep;                    // at 0x304, until the feet touch the ground
    f32 mSlideSpeed;                 // at 0x308
    int mSwingWait;                  // at 0x30C, frames until the next swing
    RPTnsBall::Range mWalkPosRange;  // at 0x310
    RPTnsBall::Range mVelocityRange; // at 0x328
    RPTnsBall::Range mPosRange;      // at 0x340
};

//! @}

#endif
