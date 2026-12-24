#ifndef RP_SPORTS_TNS_WALL_H
#define RP_SPORTS_TNS_WALL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <egg/gfxe.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsWall;

// NOTE: Only the class name RPTnsWall is official (from the unit name). The
// rest are guesses.

/**
 * @brief One block of the training wall, a cube of 4 units
 *
 * @details It loses strength when a ball hits the wall close to it. Without
 * strength it flies out of the wall and fades away.
 *
 * MATCH: The destructor must stay implicit, here and in RPTnsWall. An explicit
 * one changes the order of the weak destructors.
 */
class RPTnsWallBlock : public RP_DEBUG_STUB_2 {
public:
    enum EState {
        EState_Fixed,  //!< Part of the wall
        EState_Flying, //!< Knocked out of the wall
        EState_Gone,   //!< Faded out
    };

public:
    RPTnsWallBlock();

    void Reset(const nw4r::math::VEC3& rPos);
    void Move();
    void CollideField();
    BOOL HitBall(RPTnsBall* pBall, BOOL force);
    void DrawFixed(void* pDisplayList, u32 size);
    void DrawFlying(void* pDisplayList, u32 size);
    BOOL Collide(const nw4r::math::VEC3* pPoint,
                 const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);

    /**
     * @brief Fades a flying block out in 100 frames
     */
    void Calc() {
        if (mState == EState_Flying) {
            mAlpha -= 0.01f;

            if (mAlpha < 0.0f) {
                mAlpha = 0.0f;
                mState = EState_Gone;
            }
        }
    }

    /**
     * @brief Applies the changes from the collisions of a step
     */
    void ApplyCollision() {
        if (mState == EState_Flying) {
            mPos.x += mPosRange.min.x + mPosRange.max.x;
            mPos.y += mPosRange.min.y + mPosRange.max.y;
            mPos.z += mPosRange.min.z + mPosRange.max.z;

            mVelocity.x += mVelocityRange.min.x + mVelocityRange.max.x;
            mVelocity.y += mVelocityRange.min.y + mVelocityRange.max.y;
            mVelocity.z += mVelocityRange.min.z + mVelocityRange.max.z;

            mAngularVelocity.x += mAngularRange.min.x + mAngularRange.max.x;
            mAngularVelocity.y += mAngularRange.min.y + mAngularRange.max.y;
            mAngularVelocity.z += mAngularRange.min.z + mAngularRange.max.z;
        }
    }

    /**
     * @brief Tests whether the block has been knocked out
     */
    bool IsBroken() const {
        return 0.0f == mStrength;
    }

public:
    RPTnsWall* mpOwner;                // at 0x4
    int mState;                        // at 0x8
    f32 mStrength;                     // at 0xC, 0-1, 0 when knocked out
    f32 mAlpha;                        // at 0x10, 0-1
    nw4r::math::VEC3 mPos;             // at 0x14
    nw4r::math::VEC3 mVelocity;        // at 0x20
    RPUtlDir mDir;                     // at 0x2C
    nw4r::math::VEC3 mAngularVelocity; // at 0x50, axis * radians per step
    RPTnsBall::Range mPosRange;        // at 0x5C
    RPTnsBall::Range mVelocityRange;   // at 0x74
    RPTnsBall::Range mAngularRange;    // at 0x8C
};

/**
 * @brief Breakable wall of the wall training
 *
 * @details RPTnsObjManager owns it. Balls bounce off it and damage the blocks
 * around them, until they leave holes that a ball can fly through. The targets
 * are not part of it, see RPTnsTarget.
 */
class RPTnsWall : public RPTnsObjBase {
public:
    enum {
        cColNum = 80,
        cRowNum = 16,
        cBlockNum = cColNum * cRowNum,
    };

public:
    RPTnsWall();

    virtual void OnReset();                                 // at 0xC
    virtual void LoadResource();                            // at 0x10
    virtual void SubCalc();                                 // at 0x18
    virtual void Calc();                                    // at 0x1C
    virtual void Draw();                                    // at 0x28
    virtual void DrawAfterBall();                           // at 0x2C
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34
    virtual void CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                               const nw4r::math::VEC3* pPos, int part,
                               void* pArg, f32 radius); // at 0x38

private:
    void GetCell(f32 x, f32 y, int* pCol, int* pRow);

    RPTnsWallBlock* GetBlock(int col, int row) const {
        return mpPool->Get(row * cColNum + col);
    }

    void SetupGX();
    void CreateDisplayList();

public:
    RPTnsObjPool<RPTnsWallBlock>* mpPool; // at 0x8
    void* mpDisplayList;                  // at 0xC
    u32 mDisplayListSize;                 // at 0x10
    EGG::ResTIMG* mpTexture;              // at 0x14
    BOOL mIsMovePlayer; // at 0x18, send a player who is close to a set place
};

//! @}

#endif
