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
 *
 * @details RPTnsPlayerManager owns the movements of every player.
 *
 * The predicted path of a ball gives a list of targets: places next to the ball
 * where the player can hit it. SelectTarget picks one of them. In each ball
 * step, mWalkPos walks to the target and mPos follows mWalkPos smoothly. A
 * swing stops the walk, and can make the player jump or step to the ball.
 *
 * RPTnsSwing also runs these ball steps to find out whether a swing will hit
 * the ball. It saves the state before and loads it again after.
 */
class RPTnsPlayerMoveWalkBase : public RPTnsPlayerMoveBase {
public:
    enum {
        cTargetNum = 32,
        //! Target::side of a place that has nothing to do with a ball
        cNoSide = 3,
    };

    /**
     * @brief What touches a surface, for Collide
     */
    enum EPart {
        EPart_WalkPos, //!< Around mWalkPos
        EPart_Body,    //!< Around mPos, or higher up in the body
    };

    /**
     * @brief Place that the player can walk to
     */
    struct Target {
        nw4r::math::VEC3 pos; // at 0x0, the height is the one of the ball
        // Ball steps from the calculation of the path until the ball is here.
        // It is compared with RPTnsBall::mStep, which counts from the hit
        f32 time; // at 0xC
        int side; // at 0x10, RPTnsPlayer::ESide or cNoSide
    };

public:
    RPTnsPlayerMoveWalkBase();
    virtual ~RPTnsPlayerMoveWalkBase() {} // at 0x8

    virtual void OnReset();                         // at 0xC
    virtual void PreCalc();                         // at 0x10
    virtual void SubCalc();                         // at 0x14
    virtual void Calc();                            // at 0x18
    virtual void OnStartPoint();                    // at 0x1C
    virtual void Step(int isReal);                  // at 0x24
    virtual void OnTeamShot(RPTnsBall* pBall);      // at 0x28
    virtual void OnSwing();                         // at 0x34
    virtual void OnEnemyBallPath(RPTnsBall* pBall); // at 0x38
    /**
     * @brief Gets the side of the body that the ball comes to
     *
     * @return RPTnsPlayer::ESide or cNoSide
     */
    virtual int GetSide() {
        return mpTarget->side;
    } // at 0x40
    virtual void SetMode(int mode); // at 0x44
    /**
     * @brief Updates mWalkSpeed, at the start of each ball step
     */
    virtual void CalcWalkSpeed() {} // at 0x48
    /**
     * @brief Starts the walk back to the waiting position
     */
    virtual void StartReturn() {}                          // at 0x4C
    virtual BOOL IsLeftSide(const nw4r::math::VEC3* pPos); // at 0x50

    void Collide(const nw4r::math::VEC3* pNormal, int part, f32 depth,
                 f32 friction, f32 bounce);
    void SetTargetRate(const nw4r::math::VEC3* pOffset, f32 rate);

protected:
    void UpdateTargets(RPTnsBall* pBall);
    inline void FillTargets(RPTnsBall* pBall);

    void SelectTarget();
    void StartSwing();
    void CalcDir();
    void CalcTired();
    void CalcCollision(int isReal);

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
    nw4r::math::VEC3 mWalkPos;   // at 0x4C, mPos follows it
    Target mTargets[cTargetNum]; // at 0x58, last on the path first
    Target* mpTarget;            // at 0x2D8, current one of mTargets
    // Per ball step, from the step or the jump of a swing, and the gravity
    nw4r::math::VEC3 mStepVelocity; // at 0x2DC
    f32 mWalkSpeed;         // at 0x2E8, limit, per ball step
    nw4r::math::VEC3 mLean; // at 0x2EC, added to the up axis in a swing
    int mSwingTime;         // at 0x2F8, ball steps until the player walks
    int mLeanTime;          // at 0x2FC, mSwingTime to stand up at
    BOOL mIsReturn;         // at 0x300, walks to the waiting position
    BOOL mIsStep;           // at 0x304, swung, and did not touch the ground yet
    f32 mSlideSpeed;        // at 0x308, largest in a frame, never read
    int mSwingWait;         // at 0x30C, frames until the next step or jump

    // Changes from the collisions of a ball step
    RPTnsBall::Range mWalkPosRange;  // at 0x310
    RPTnsBall::Range mVelocityRange; // at 0x328
    RPTnsBall::Range mPosRange;      // at 0x340
};

//! @}

#endif
