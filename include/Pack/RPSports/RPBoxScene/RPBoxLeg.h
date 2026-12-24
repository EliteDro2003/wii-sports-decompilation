#ifndef RP_SPORTS_BOX_LEG_H
#define RP_SPORTS_BOX_LEG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxSpring;
class RPUtlRigidCollider;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Leg
 * @details It stands on its foot and takes a step when the body moves away.
 */
class RPBoxLeg : public RPBoxBodyPart {
public:
    /**
     * @brief State of the foot
     */
    enum EState {
        EState_Stand,
        EState_Step,
        EState_Fall, //!< On the way to the floor
        EState_Free, //!< Does not hold the body
    };

    enum {
        ELegFlag_HitOver = 1 << 1,  //!< Too far from the hip in a collision
        ELegFlag_PoseOver = 1 << 2, //!< Too far from the hip in the pose
        ELegFlag_Floor = 1 << 4,    //!< Touched the floor in the last frame
        ELegFlag_Support = 1 << 5,  //!< Holds the body
        ELegFlag_CanStep = 1 << 6,  //!< The other leg may take a step
        ELegFlag_Blend = 1 << 7,    //!< Keeps some of the simulation
    };

public:
    RPBoxLeg(RPBoxBoxer* pBoxer, int side);
    virtual ~RPBoxLeg() {} // at 0x8

    virtual void LoadResource();                      // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void OnSetPosition();                     // at 0x14
    virtual void Calc();                              // at 0x18
    virtual void PrepareFrame();                      // at 0x1C
    virtual void CalcMtx();                           // at 0x20
    virtual void AddGravity(f32 accel);               // at 0x24
    virtual void ClearHit();                          // at 0x28
    virtual void CalcPose();                          // at 0x2C
    virtual void CalcSpring();                        // at 0x30
    virtual void ApplyCollision();                    // at 0x34
    virtual void SetHitFlag(u32 flag);                // at 0x38
    virtual BOOL IsCollide();                         // at 0x3C
    virtual EKind GetKind() { return EKind_Leg; }     // at 0x44
    virtual void SetBlendRatio(f32 ratio);            // at 0x48

    f32 GetRatio() const {
        return unk190;
    }
    /**
     * @brief Sets whether the leg holds the body
     */
    void SetSupport(BOOL support);

    /**
     * @brief Sets the blend ratio when the boxer gets up (guess)
     */
    void SetGetUpRatio(f32 ratio);

private:
    /**
     * @brief Calculates the matrices of the thigh and the shin
     */
    void CalcJointMtx();

    inline BOOL CalcJoints(nw4r::math::VEC3* pHip, nw4r::math::VEC3* pKnee,
                           nw4r::math::VEC3* pFoot) const;
    inline BOOL SetFoot(nw4r::math::VEC3* pFoot);
    void GetHipPos(nw4r::math::VEC3* pPos) const;
    void GetSpringPos(nw4r::math::VEC3* pPos) const;
    void CalcTarget();
    void UpdateSpheres();

public:
    int mSide;                          // at 0x148
    RPBoxSpring* mpSpring;              // at 0x14C, from the body to the foot
    RPBoxStateMgr<EState> mStateMgr;    // at 0x150

    /**
     * @brief Collider of one sphere of a rigid body
     * @details NOTE: The members are set before the virtual table, so they are in
     * a base class. Its own table is not in the game.
     */
    class SphereCollider : public RPUtlCollider {
    public:
        SphereCollider(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg, u8 no)
            : mpRigid(pRigid), mpLeg(pLeg), mNo(no) {}
        // Implicit destructor, at 0x8

        virtual void OnSeparate(nw4r::math::VEC3* /* pDiff */,
                                nw4r::math::VEC3* /* pGap */) {} // at 0x14
        virtual int OnKclHit(RPUtlKclOwner* /* pOwner */,
                             RPUtlKclPrism* /* pPrism */,
                             nw4r::math::VEC3* /* pNormal */, f32 /* depth */) {
            return 0;
        } // at 0x18

    protected:
        RPUtlRigidCollider* mpRigid; // at 0x60
        RPBoxLeg* mpLeg;             // at 0x64
        u8 mNo;                      // at 0x68
    };

    /**
     * @brief Collider of a leg
     */
    class Collider : public SphereCollider {
    public:
        Collider(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg, u8 no)
            : SphereCollider(pRigid, pLeg, no) {}
        // Implicit destructor, at 0x8

        virtual void VF_0xC();   // at 0xC
        virtual void ClearHit(); // at 0x10
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step); // at 0x1C
    };

public:
    char unk170[0x17C - 0x170];
    RPUtlRigidCollider* mpRigid;        // at 0x17C, same as mpRigidBody
    f32 unk180;                         // at 0x180
    f32 mStepRatio;                     // at 0x184
    f32 mStepSpeed;                     // at 0x188
    f32 mStepHeight;                    // at 0x18C
    f32 unk190;                         // at 0x190
    f32 unk194;                         // at 0x194
    f32 mToe;                           // at 0x198, tilt of the foot
    char unk19C[0x1A0 - 0x19C];
    f32 mStepToe;                       // at 0x1A0, most tilt in a step
    f32 mPush;                          // at 0x1A4, strength of the last hit
    nw4r::math::VEC3 mPos;              // at 0x1A8, foot
    nw4r::math::VEC3 mLastPos;          // at 0x1B4
    nw4r::math::VEC3 mUp;               // at 0x1C0, axes of the foot
    nw4r::math::VEC3 mFront;            // at 0x1CC
    nw4r::math::VEC3 unk1D8;            // at 0x1D8
    nw4r::math::VEC3 mKneeDir;          // at 0x1E4
    nw4r::math::VEC3 mStandPos;         // at 0x1F0, heel
    nw4r::math::VEC3 mStandToe;         // at 0x1FC
    nw4r::math::VEC3 unk208;            // at 0x208, from the heel to the toe
    nw4r::math::VEC3 unk214;            // at 0x214, same with length 1
    nw4r::math::VEC3 mStepStart;        // at 0x220
    nw4r::math::VEC3 mTarget;           // at 0x22C, where the foot should be
    nw4r::math::VEC3 unk238;            // at 0x238
    nw4r::math::VEC3 unk244;            // at 0x244
    nw4r::math::VEC3 mMove;             // at 0x250, in the last frame
    RPBoxMtxComplementer mThighMtx;     // at 0x25C
    RPBoxMtxComplementer mShinMtx;      // at 0x2F8
    u32 mLegFlags;                      // at 0x394
};

//! @}

#endif
