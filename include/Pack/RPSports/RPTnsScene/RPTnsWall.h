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
 * @brief One block of the training wall
 *
 * NOTE: The destructor must stay implicit, here and in RPTnsWall. An explicit
 * one changes the order of the weak destructors.
 */
class RPTnsWallBlock : public RP_DEBUG_STUB_2 {
public:
    enum EState {
        EState_Fixed,  //!< Part of the wall
        EState_Flying, //!< Knocked out of the wall
        EState_Gone,
    };

public:
    RPTnsWallBlock();

    /**
     * @brief Puts the block back in the wall, with a random orientation
     */
    void Reset(const nw4r::math::VEC3& rPos);
    /**
     * @brief Moves a flying block by one ball step
     */
    void Move();
    /**
     * @brief Collides a flying block with the field
     */
    void CollideField();
    /**
     * @brief Damages the block, and knocks it out when it has no strength left
     *
     * @param pBall Ball that hits the wall
     * @param force Whether to knock the block out regardless of its strength
     * @return Whether the block was knocked out
     */
    BOOL HitBall(RPTnsBall* pBall, BOOL force);
    /**
     * @brief Draws the block if it is part of the wall
     */
    void DrawFixed(void* pDisplayList, u32 size);
    /**
     * @brief Draws the block if it is flying
     */
    void DrawFlying(void* pDisplayList, u32 size);
    /**
     * @brief Bounces the block off a surface
     *
     * @param pPoint Contact point
     * @param pNormal Normal of the surface
     * @param depth Distance to push the block out
     * @param friction Friction rate
     * @param bounce Bounce rate
     * @return Whether the block was moving into the surface
     */
    BOOL Collide(const nw4r::math::VEC3* pPoint,
                 const nw4r::math::VEC3* pNormal, f32 depth, f32 friction,
                 f32 bounce);

    /**
     * @brief Fades a flying block out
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
    f32 mStrength;                     // at 0xC, 0-1
    f32 mAlpha;                        // at 0x10
    nw4r::math::VEC3 mPos;             // at 0x14
    nw4r::math::VEC3 mVelocity;        // at 0x20
    RPUtlDir mDir;                     // at 0x2C
    nw4r::math::VEC3 mAngularVelocity; // at 0x50
    RPTnsBall::Range mPosRange;        // at 0x5C
    RPTnsBall::Range mVelocityRange;   // at 0x74
    RPTnsBall::Range mAngularRange;    // at 0x8C
};

/**
 * @brief Breakable wall of the wall training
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
    /**
     * @brief Gets the column and the row of a position on the wall
     */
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
    int unk18; // at 0x18, set to move the player away from the wall
};

//! @}

#endif
