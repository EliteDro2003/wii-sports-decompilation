#ifndef RP_SPORTS_BOX_BODY_PART_H
#define RP_SPORTS_BOX_BODY_PART_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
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
        EFlag_3 = 1 << 3,
        EFlag_Ball = 1 << 4,
        EFlag_5 = 1 << 5,
        EFlag_6 = 1 << 6,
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
};

/**
 * @brief Head
 */
class RPBoxHead : public RPBoxBodyPart {
public:
    char unk148[0x1E8 - 0x148];
    nw4r::math::VEC3 unk1E8;   // at 0x1E8, velocity (guess)
    char unk1F4[0x270 - 0x1F4];
    RPUtlCollider* mpCollider; // at 0x270

public:
    /**
     * @brief Sets the radius of the collider
     */
    void SetColliderKind(int kind);
};

/**
 * @brief Upper body
 */
class RPBoxBody : public RPBoxBodyPart {
public:
    /**
     * @brief Which arms are ready (guess)
     */
    enum EState {};

public:
    nw4r::math::MTX34 mHipMtx;      // at 0x148, turn of the hips
    char unk178[0x1A8 - 0x178];
    nw4r::math::MTX34 unk1A8;       // at 0x1A8
    char unk1D8[0x208 - 0x1D8];
    RPBoxMtxComplementer mUpperMtx; // at 0x208, chest in world space
    char unk2A4[0x2D4 - 0x2A4];
    RPBoxMtxComplementer mWaistMtx; // at 0x2D4, the legs hang on it (guess)
    char unk370[0x374 - 0x370];
    nw4r::math::MTX34 unk374;       // at 0x374, chest that faces the front
    nw4r::math::MTX34 unk3A4;       // at 0x3A4
    char unk3D4[0x404 - 0x3D4];
    nw4r::math::VEC3 mTilt;         // at 0x404 (guess)
    char unk410[0x414 - 0x410];
    RPBoxStateMgr<EState> unk414;   // at 0x414
    char unk434[0x4F4 - 0x434];
    RPUtlRigidCollider* mpRigid;    // at 0x4F4
    char unk4F8[0x500 - 0x4F8];
};

//! Direction of each side along the X axis
extern const s8 gRPBoxSideSigns[];

//! @}

#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>

#endif
