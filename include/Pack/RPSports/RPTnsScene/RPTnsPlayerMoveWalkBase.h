#ifndef RP_SPORTS_TNS_PLAYER_MOVE_WALK_BASE_H
#define RP_SPORTS_TNS_PLAYER_MOVE_WALK_BASE_H
#include <Pack/types_pack.h>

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
        int kind;             // at 0x10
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
        return mpTarget->kind;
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

protected:
    /**
     * @brief Fills the targets from the path of a ball
     */
    void UpdateTargets(RPTnsBall* pBall);

    /**
     * @brief Walks to a point between the position and the target
     *
     * @param pOffset Offset to add to the position (optional)
     * @param rate Rate between the position (0) and the target (1)
     */
    void SetTargetRate(const nw4r::math::VEC3* pOffset, f32 rate);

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
     * @brief Collides the player with the court
     */
    void Collide(int arg0);

    /**
     * @brief Sets every target to one point (does not change mpTarget)
     */
    void SetTargets(const nw4r::math::VEC3& rPos, f32 time, int kind) {
        Target* p = &mTargets[cTargetNum - 1];
        do {
            p->pos = rPos;
            p->time = time;
            p->kind = kind;
        } while (--p >= &mTargets[0]);
    }

protected:
    nw4r::math::VEC3 unk4C;     // at 0x4C
    Target mTargets[cTargetNum]; // at 0x58
    Target* mpTarget;           // at 0x2D8
    nw4r::math::VEC3 unk2DC;    // at 0x2DC
    f32 unk2E8;                 // at 0x2E8
    nw4r::math::VEC3 unk2EC;    // at 0x2EC
    int unk2F8;                 // at 0x2F8
    int unk2FC;                 // at 0x2FC
    int unk300;                 // at 0x300
    int unk304;                 // at 0x304
    f32 unk308;                 // at 0x308
    int unk30C;                 // at 0x30C
    nw4r::math::VEC3 unk310[6]; // at 0x310, three pairs of limits
};

//! @}

#endif
