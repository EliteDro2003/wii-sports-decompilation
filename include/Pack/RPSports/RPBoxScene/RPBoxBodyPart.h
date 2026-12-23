#ifndef RP_SPORTS_BOX_BODY_PART_H
#define RP_SPORTS_BOX_BODY_PART_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPBoxMtxBlendHit;
class RPBoxSpring;

// NOTE: No official symbols exist for these classes. They are in the unit of
// RPBoxBoxer. Every name is a guess, and most members are unknown.

/**
 * @brief Position and rotation
 */
struct RPBoxPose {
    nw4r::math::VEC3 pos;  // at 0x0
    nw4r::math::MTX34 mtx; // at 0xC
};

/**
 * @brief Settings of the rigid body of a part
 */
struct RPBoxRigidParam {
    f32 mass;               // at 0x0
    nw4r::math::_VEC3 size; // at 0x4, for the inertia
    f32 spring;             // at 0x10
    f32 damping;            // at 0x14
    f32 angRate;            // at 0x18, how much the spring turns the part
    f32 gravity;            // at 0x1C
};

/**
 * @brief Base of the parts of a boxer that can hit or be hit
 */
class RPBoxBodyPart {
public:
    /**
     * @brief Kind of part
     */
    enum EKind { EKind_Head, EKind_Body, EKind_Arm, EKind_Leg };

    /**
     * @brief State of the shake after a hit (guess)
     */
    enum EShake { EShake_None, EShake_Start, EShake_End };

    /**
     * @brief Direction of the blend with the motion (guess)
     */
    enum EBlend { EBlend_Out, EBlend_In };

    static const int LEVEL_NONE = 8;

    enum {
        EFlag_0 = 1 << 0,
        EFlag_1 = 1 << 1,
        EFlag_Hit = 1 << 2, //!< Hit again by the same arm (guess)
        EFlag_HitBall = 1 << 3,
        EFlag_Floor = 1 << 4,      //!< Lies on the floor
        EFlag_FloorFirst = 1 << 5, //!< Was the first part on the floor
        EFlag_FloorStay = 1 << 6,  //!< Does not slide on the floor any more
    };

public:
    RPBoxBoxer* mpBoxer;             // at 0x0
    RPBoxStateMgr<EShake> mShakeMgr; // at 0x4
    RPBoxStateMgr<EBlend> mBlendMgr; // at 0x24
    u32 mFlags;                      // at 0x44
    f32 unk48;                       // at 0x48
    f32 unk4C;                       // at 0x4C
    f32 unk50;                       // at 0x50
    f32 unk54;                       // at 0x54
    f32 mShake;                      // at 0x58
    int unk5C;                       // at 0x5C
    RPBoxMtxComplementer mComplementer; // at 0x60
    nw4r::math::VEC3 unkFC;          // at 0xFC
    nw4r::math::MTX34 mMtx;          // at 0x108
    u32 mHitFlags;                   // at 0x138
    u32 unk13C;                      // at 0x13C
    RPUtlRigid* unk140;              // at 0x140, rigid body

public:
    RPBoxBodyPart(RPBoxBoxer* pBoxer);
    virtual ~RPBoxBodyPart() {} // at 0x8

    virtual void LoadResource();              // at 0xC
    virtual void Reset();                     // at 0x10
    virtual void VF_0x14();                   // at 0x14
    virtual void Calc();                      // at 0x18
    virtual void VF_0x1C();                   // at 0x1C
    virtual void CalcMtx();                   // at 0x20
    virtual void AddGravity(f32 /* accel */) {} // at 0x24
    virtual void ClearHit();                  // at 0x28
    /**
     * @brief Moves unk4C and unk50 towards the current blend direction
     */
    virtual void CalcPose();                  // at 0x2C
    virtual void CalcSpring() {}              // at 0x30
    virtual void ApplyCollision() {}          // at 0x34
    virtual void SetHitFlag(u32 flag);        // at 0x38
    virtual BOOL IsCollide() { return TRUE; } // at 0x3C
    virtual BOOL IsState(int state);          // at 0x40
    virtual EKind GetKind() = 0;              // at 0x44
    /**
     * @brief Sets how much of the simulation the part keeps
     */
    virtual void SetBlendRatio(f32 ratio) { // at 0x48
        mComplementer.mMode = RPBoxMtxComplementer::EMode_Lerp;
        mComplementer.mRatio = ratio;
    }
    /**
     * @brief Slows the rigid body down and advances it
     */
    virtual void Integrate(f32 linRate, f32 angRate); // at 0x4C

    /**
     * @brief Stops the blend with the motion
     */
    void ClearBlend() {
        mBlendMgr.ChangeState(EBlend_Out);
        unk4C = 0.0f;
    }

    /**
     * @brief Advances the rigid body and pulls it to a target
     */
    void Move(const nw4r::math::MTX34* pTarget, f32 linRate, f32 angRate);
    void Follow(const nw4r::math::MTX34* pTarget);
    /**
     * @brief Changes the velocity of the rigid body after a contact
     */
    void Push(const nw4r::math::VEC3& rNormal, f32 restitution, f32 friction,
              f32 depth);

    /**
     * @brief Starts to follow the motion
     *
     * @param level Priority, a lower one wins
     * @param speed Change per frame
     */
    void BlendIn(int level, f32 speed);
    /**
     * @brief Ends BlendIn of the same level
     */
    void BlendOut(int level, BOOL force, f32 speed);

    f32 GetBlendRatio() const {
        return mComplementer.mRatio;
    }
    f32 GetMotionRate() const {
        return unk4C;
    }
    /**
     * @brief Gets how much of the motion other joints should use
     */
    f32 GetMotionRatio() const {
        return RPBoxLerp(GetMotionRate(), GetBlendRatio(), 0.0f);
    }
};

/**
 * @brief Head
 */
class RPBoxHead : public RPBoxBodyPart {
public:
    f32 mRadius;                    // at 0x148
    f32 mPunchRadius;               // at 0x14C, against the arms (guess)
    f32 mNeckHeight;                // at 0x150, base of the head on the body
    f32 mTurnRate;                  // at 0x154, how fast it turns to mTarget
    f32 mNodBackRate;               // at 0x158
    nw4r::math::VEC3 mNodMin;       // at 0x15C, only X is used
    nw4r::math::VEC3 mNodMax;       // at 0x168, X is backwards, Y is forwards
    u16 mNodFrameMin;               // at 0x174
    u16 mNodFrameMax;               // at 0x176
    f32 mNodLean;                   // at 0x178, lean that starts a nod
    RPBoxRigidParam mParam;         // at 0x17C
    f32 unk19C;                     // at 0x19C, scale of mTurnRate
    f32 mLookRate;                  // at 0x1A0, 0 forwards, 1 to the target
    f32 mNodFrame;                  // at 0x1A4, negative without a nod
    u16 mNodLength;                 // at 0x1A8
    nw4r::math::VEC3 mFront;        // at 0x1AC
    nw4r::math::VEC3 mTarget;       // at 0x1B8, what it looks at
    nw4r::math::VEC3 mNod;          // at 0x1C4, in half turns
    nw4r::math::VEC3 mNodStart;     // at 0x1D0
    nw4r::math::VEC3 mNodEnd;       // at 0x1DC
    nw4r::math::VEC3 mMove;         // at 0x1E8, smoothed movement
    nw4r::math::VEC3 mLastPos;      // at 0x1F4
    nw4r::math::VEC3 unk200;        // at 0x200
    nw4r::math::MTX34 unk20C;       // at 0x20C
    nw4r::math::MTX34 mPoseMtx;     // at 0x23C, from the motion
    RPBoxSpring* mpSpring;          // at 0x26C
    RPUtlCollider* mpCollider;      // at 0x270, Collider

public:
    /**
     * @brief Collider of the head
     */
    class Collider : public RPUtlCollider {
    public:
        Collider(RPBoxHead* pHead) : mpHead(pHead) {}
        virtual ~Collider(); // at 0x8

        virtual void VF_0xC();
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step);

        void SetKind(int kind);

    private:
        int mKind;         // at 0x60, what it is tested against
        RPBoxHead* mpHead; // at 0x64
    };

public:
    RPBoxHead(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}
    virtual ~RPBoxHead(); // at 0x8

    virtual void LoadResource();
    virtual void Reset();
    virtual void VF_0x14();
    virtual void Calc();
    virtual void VF_0x1C();
    virtual void CalcMtx();
    virtual void AddGravity(f32 accel);
    virtual void ClearHit();
    virtual void CalcPose();
    virtual void CalcSpring();
    virtual void ApplyCollision();
    virtual void SetHitFlag(u32 flag);
    virtual BOOL IsState(int state);
    virtual EKind GetKind() { return EKind_Head; }

    /**
     * @brief Sets the radius of the collider
     *
     * @param kind What it is tested against, see Collider
     */
    void SetColliderKind(int kind);

    /**
     * @brief Sets what the head looks at, NULL to look forwards
     */
    void SetTarget(const nw4r::math::VEC3* pTarget) {
        if (pTarget != NULL) {
            mTarget = *pTarget;
            mLookRate = 1.0f;
        } else {
            mLookRate = 0.0f;
        }
    }
};

inline RPBoxHead::~RPBoxHead() {}
inline RPBoxHead::Collider::~Collider() {}

/**
 * @brief Upper body
 */
class RPBoxBody : public RPBoxBodyPart {
public:
    /**
     * @brief Which arms are ready (guess)
     */
    enum EState { EState_Guard, EState_Punch };

    static const int COLLIDER_MAX = 2;
    static const int SPHERE_MAX = 4;

public:
    nw4r::math::MTX34 mHipMtx;      // at 0x148, turn of the hips
    nw4r::math::MTX34 mPoseMtx;     // at 0x178, mHipMtx with the turn of a win
    nw4r::math::MTX34 unk1A8;       // at 0x1A8, from the hips to the chest
    nw4r::math::MTX34 mChestMtx;    // at 0x1D8, smoothed, copied to unk1A8
    RPBoxMtxComplementer mUpperMtx; // at 0x208, chest in world space
    nw4r::math::MTX34 unk2A4;       // at 0x2A4
    RPBoxMtxComplementer mWaistMtx; // at 0x2D4, between the legs and mMtx
    RPBoxMtxBlendHit* mpBlendHit;   // at 0x370
    nw4r::math::MTX34 unk374;       // at 0x374, chest that faces the front
    nw4r::math::MTX34 unk3A4;       // at 0x3A4
    nw4r::math::MTX34 mLastMtx;     // at 0x3D4, before it lay on the floor
    nw4r::math::VEC3 mTilt;         // at 0x404, up axis in the boxer's space
    f32 unk410;                     // at 0x410, falls during a punch
    RPBoxStateMgr<EState> unk414;   // at 0x414
    f32 unk434;                     // at 0x434
    f32 unk438;                     // at 0x438
    nw4r::math::VEC3 unk43C;        // at 0x43C, how the chest follows the lean
    f32 unk448;                     // at 0x448
    f32 unk44C;                     // at 0x44C, turn of the chest
    f32 unk450;                     // at 0x450, tilt of the hips to the front
    f32 unk454;                     // at 0x454, turn of the hips
    f32 unk458;                     // at 0x458, tilt of the hips to the side
    char unk45C[0x468 - 0x45C];
    nw4r::math::VEC3 unk468;        // at 0x468, tilt and turn of the chest
    f32 mHipRate;                   // at 0x474
    f32 mChestRate;                 // at 0x478
    f32 unk47C;                     // at 0x47C
    f32 unk480;                     // at 0x480
    f32 unk484;                     // at 0x484
    f32 unk488;                     // at 0x488
    f32 unk48C;                     // at 0x48C
    f32 unk490;                     // at 0x490
    f32 mUpperRadius;               // at 0x494
    f32 mLowerRadius;               // at 0x498
    f32 unk49C;                     // at 0x49C
    f32 mUpperX;                    // at 0x4A0
    f32 mLowerX;                    // at 0x4A4
    f32 mUpperY;                    // at 0x4A8
    f32 mLowerY;                    // at 0x4AC
    f32 unk4B0;                     // at 0x4B0
    f32 mColliderRadius;            // at 0x4B4
    f32 mChestY;                    // at 0x4B8
    f32 mHipY;                      // at 0x4BC
    f32 unk4C0;                     // at 0x4C0
    u8 unk4C4;                      // at 0x4C4, frames before unk410 rises
    f32 unk4C8;                     // at 0x4C8
    f32 unk4CC;                     // at 0x4CC
    f32 unk4D0;                     // at 0x4D0, least value of unk410
    RPBoxRigidParam mParam;         // at 0x4D4
    RPUtlRigidCollider* mpRigid;    // at 0x4F4, same as unk140
    RPUtlCollider* mpColliders[COLLIDER_MAX]; // at 0x4F8, chest and hips

public:
    /**
     * @brief Members of a sphere of the upper body
     * @details NOTE: The members are set before the virtual table, so they are in
     * a base class, as in RPBoxLeg. Its own table is not in the game.
     */
    class SphereBase : public RPUtlCollider {
    public:
        SphereBase(RPUtlRigidCollider* pRigid, RPBoxBody* pBody, u8 no)
            : mpRigid(pRigid), mpBody(pBody), mNo(no) {}

    protected:
        RPUtlRigidCollider* mpRigid; // at 0x60
        RPBoxBody* mpBody;           // at 0x64
        u8 mNo;                      // at 0x68
    };

    /**
     * @brief Sphere on the rigid body of the upper body
     */
    class Sphere : public SphereBase {
    public:
        Sphere(RPUtlRigidCollider* pRigid, RPBoxBody* pBody, u8 no)
            : SphereBase(pRigid, pBody, no) {}
        virtual ~Sphere(); // at 0x8

        virtual void VF_0xC();
        virtual void ClearHit();
        virtual void OnSeparate(nw4r::math::VEC3* /* pDiff */,
                                nw4r::math::VEC3* /* pGap */) {}
        virtual int OnKclHit(RPUtlKclOwner* /* pOwner */,
                             RPUtlKclPrism* /* pPrism */,
                             nw4r::math::VEC3* /* pNormal */, f32 /* depth */) {
            return 0;
        }
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step);
    };

    /**
     * @brief Collider of the chest or the hips
     */
    class Collider : public RPUtlCollider {
    public:
        Collider(RPBoxBody* pBody, u8 no);
        virtual ~Collider(); // at 0x8

        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step);
    };

public:
    RPBoxBody(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}
    virtual ~RPBoxBody(); // at 0x8

    virtual void LoadResource();
    virtual void Reset();
    virtual void Calc();
    virtual void VF_0x1C();
    virtual void CalcMtx();
    virtual void AddGravity(f32 accel);
    virtual void ClearHit();
    virtual void CalcPose();
    virtual void CalcSpring();
    virtual void ApplyCollision();
    virtual void SetHitFlag(u32 flag);
    virtual BOOL IsState(int state);
    virtual EKind GetKind() { return EKind_Body; }

private:
    /**
     * @brief Calculates mWaistMtx from the legs
     */
    void CalcWaist();
    /**
     * @brief Calculates unk374 and unk3A4 from the lean of the boxer
     */
    void CalcFront();
    inline void CalcUpper();
};

inline RPBoxBody::~RPBoxBody() {}
inline RPBoxBody::Sphere::~Sphere() {}
inline RPBoxBody::Collider::~Collider() {}

//! Direction of each side along the X axis
extern const s8 gRPBoxSideSigns[];

//! @}

#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>

#endif
