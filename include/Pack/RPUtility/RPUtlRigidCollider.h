#ifndef RP_UTILITY_RIGID_COLLIDER_H
#define RP_UTILITY_RIGID_COLLIDER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlRigid.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Every name below is a
// guess based on behavior.

// Forward declarations
struct RPUtlKclPrism;
struct RPUtlKclHeader;
struct RPUtlKclOwner;

/**
 * @brief Result of a collider test, passed to OnHit of both colliders
 */
struct RPUtlColliderHit {
    //! Whether they touch
    BOOL hit; // at 0x0
    //! Vector to the other collider
    nw4r::math::VEC3 diff; // at 0x4
    //! Push that moves the first collider out, not a unit vector
    nw4r::math::VEC3 normal; // at 0x10
    //! Contact point relative to the center of the own sphere, 0 for a plane
    nw4r::math::VEC3* pContactPos; // at 0x1C
};

/**
 * @brief Shape for the collision tests of Boxing
 * @details Collide tests two of them and gives each its share of the push. The
 * parts of the boxers, the sandbags, the balls and the ring derive from it to
 * react in OnHit.
 */
class RPUtlCollider {
public:
    enum EFlag {
        EFlag_FixedExtent = 1 << 0, // SetRadius keeps the extent
    };

    enum EState {
        EState_None,
        EState_Hit,
    };

    enum EType {
        EType_None,
        EType_Sphere,
        EType_Kcl,
        EType_Plane,
    };

public:
    static int Collide(RPUtlCollider* pA, RPUtlCollider* pB, f32 step);

    void CollideKcl(const nw4r::math::VEC3& rPos, const f32& rRadius,
                    RPUtlKclOwner* pOwner);

    void SetPos(const nw4r::math::VEC3& rPos) {
        mPos.x = rPos.x;
        mPos.y = rPos.y;
        mPos.z = rPos.z;
    }

    void SetRadius(f32 radius) {
        mType = EType_Sphere;
        mRadius = radius;

        if (!(mFlags & EFlag_FixedExtent)) {
            mExtent.x = mExtent.y = mExtent.z = radius;
        }
    }

public:
    u8 mFlags;                   // at 0x0, see EFlag
    u8 unk1;                     // at 0x1, set to 1 and never used
    s32 mType;                   // at 0x4, see EType
    nw4r::math::VEC3 mPos;       // at 0x8
    nw4r::math::VEC3 mExtent;    // at 0x14, half size of the bounding box
    s32 mState;                  // at 0x20, see EState
    nw4r::math::VEC3 mPush;      // at 0x24, strongest push to the negative side
    nw4r::math::VEC3 mPushOther; // at 0x30, the same to the positive side
    char unk3C[0x40 - 0x3C];     // at 0x3C, never used
    void* mpUserData;            // at 0x40
    f32 mRadius;                 // at 0x44, see GetPlaneNormal
    char unk48[0x5C - 0x48];     // at 0x48, holds the rest of the plane normal

    // The vtable pointer follows the data members, at 0x5C

public:
    /**
     * @brief Creates a collider without a shape, at the origin
     */
    RPUtlCollider() : mFlags(0), unk1(1), mType(EType_None) {
        mPos.x = 0.0f;
        mPos.y = 0.0f;
        mPos.z = 0.0f;
        mExtent.x = 0.0f;
        mExtent.y = 0.0f;
        mExtent.z = 0.0f;
        mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y =
            mPushOther.z = 0.0f;
        mpUserData = NULL;
    }
    virtual ~RPUtlCollider(); // at 0x8

    /**
     * @brief Hook of the derived class: creates the user data
     * @details The owner calls it once, right after the constructor. Some
     * classes create the data in the constructor instead. The balls are one of
     * them, and nothing calls it for them.
     */
    virtual void CreateUserData() {} // at 0xC

    /**
     * @brief Clears the hit state from the last test
     */
    virtual void ClearHit(); // at 0x10
    virtual void OnSeparate(nw4r::math::VEC3* pDiff,
                            nw4r::math::VEC3* pGap); // at 0x14

    virtual int OnKclHit(RPUtlKclOwner* pOwner, RPUtlKclPrism* pPrism,
                         nw4r::math::VEC3* pNormal, f32 depth); // at 0x18
    virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                       f32 step); // at 0x1C

    // A plane collider keeps its normal where a sphere keeps its radius
    nw4r::math::VEC3* GetPlaneNormal() {
        return reinterpret_cast<nw4r::math::VEC3*>(&mRadius);
    }

    void* GetUserData() const {
        return mpUserData;
    }

    /**
     * @brief The same as ClearHit, but inline
     */
    void ResetHit() {
        mState = EState_None;
        mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y =
            mPushOther.z = 0.0f;
    }

    /**
     * @brief Gets the sum of the pushes from both sides
     */
    void GetPush(nw4r::math::VEC3* pPush) const {
        pPush->x = mPush.x + mPushOther.x;
        pPush->y = mPush.y + mPushOther.y;
        pPush->z = mPush.z + mPushOther.z;
    }

    /**
     * @brief Adds a push, but keeps only the strongest one per axis and
     * direction
     */
    void AddPush(const nw4r::math::VEC3* pNormal, f32 scale) {
        mState = EState_Hit;
        f32 z = pNormal->z * scale;
        f32 y = pNormal->y * scale;
        f32 x = pNormal->x * scale;

        if (x < mPush.x) {
            mPush.x = x;
        } else if (x > mPushOther.x) {
            mPushOther.x = x;
        }

        if (y < mPush.y) {
            mPush.y = y;
        } else if (y > mPushOther.y) {
            mPushOther.y = y;
        }

        if (z < mPush.z) {
            mPush.z = z;
        } else if (z > mPushOther.z) {
            mPushOther.z = z;
        }
    }
};

// Inline, but outside of the class: it has to stay the first virtual function
// that is not inline in the class. Otherwise the unit of ClearHit gets the
// vtable, which is weak in the original.
inline RPUtlCollider::~RPUtlCollider() {}

/**
 * @brief Rigid body with a set of collision spheres
 * @details The body moves the spheres with UpdateSpheres. After the tests,
 * CalcPush gives the push of all of them together. The legs, bodies and
 * sandbags of Boxing use it.
 */
class RPUtlRigidCollider : public RPUtlRigid {
public:
    /**
     * @brief Collision sphere attached to the body
     */
    struct Sphere {
        //! Collider used for the tests
        RPUtlCollider* pCollider; // at 0x0
        //! Position of the last SetSphere (body space)
        nw4r::math::VEC3 basePos; // at 0x4
        //! Position (body space)
        nw4r::math::VEC3 localPos; // at 0x10
        //! Movement in the last update (world space)
        nw4r::math::VEC3 delta; // at 0x1C
        //! Push from the last hit
        nw4r::math::VEC3 push; // at 0x28
        //! Length of the push
        f32 pushLen; // at 0x34
        //! Scale applied to the push
        f32 pushScale; // at 0x38

        Sphere();
    };

public:
    RPUtlRigidCollider(int sphereNum);
    virtual ~RPUtlRigidCollider(); // at 0x8

    virtual void init(); // at 0xC

    /**
     * @brief Sets up one collision sphere
     *
     * @param idx Sphere index
     * @param rPos Position (body space)
     * @param radius Radius
     */
    void SetSphere(int idx, const nw4r::math::VEC3& rPos, f32 radius);

    void UpdateSpheres(const nw4r::math::MTX34& rMtx);

    /**
     * @brief Clears the hit state of every sphere
     */
    void ClearHits();

    /**
     * @brief Tests every sphere against one collider
     *
     * @param pCollider Collider to test against
     * @param step Share of the push that this body takes, 0 to 1
     * @return Whether any sphere hit
     */
    bool Collide(RPUtlCollider* pCollider, f32 step);

    /**
     * @brief Tests every sphere against every sphere of another body
     *
     * @param pOther Body to test against
     * @param step Share of the push that this body takes, 0 to 1
     * @return Whether any sphere hit
     */
    bool Collide(RPUtlRigidCollider* pOther, f32 step);

    bool CalcPush(nw4r::math::VEC3* pPush);

    void ResetPushScale(int idx);

    /**
     * @brief Adds a push to the smallest and largest ones so far
     */
    void AddPush(const nw4r::math::VEC3& rPush) {
        mIsHit = true;
        f32 z = rPush.z;
        f32 y = rPush.y;
        f32 x = rPush.x;

        if (x < mPushMin.x) {
            mPushMin.x = x;
        } else if (x > mPushMax.x) {
            mPushMax.x = x;
        }

        if (y < mPushMin.y) {
            mPushMin.y = y;
        } else if (y > mPushMax.y) {
            mPushMax.y = y;
        }

        if (z < mPushMin.z) {
            mPushMin.z = z;
        } else if (z > mPushMax.z) {
            mPushMax.z = z;
        }
    }

    /**
     * @brief Creates the collider of every sphere
     *
     * @tparam TCollider Collider class
     * @param pOwner Object that the colliders report to
     */
    template <typename TCollider, typename TOwner>
    void CreateColliders(TOwner* pOwner);

    const nw4r::math::VEC3& GetSpherePos(u8 idx) const {
        return mpSpheres[idx].pCollider->mPos;
    }

    /**
     * @brief Moves a sphere on the body, without a new base position
     */
    void SetSpherePos(u8 idx, const nw4r::math::VEC3& rPos) {
        Sphere& rSphere = mpSpheres[idx];
        rSphere.localPos.x = rPos.x;
        rSphere.localPos.y = rPos.y;
        rSphere.localPos.z = rPos.z;
    }

public:
    u8 mSphereNum;             // at 0xE8
    Sphere* mpSpheres;         // at 0xEC
    nw4r::math::VEC3 mPushMin; // at 0xF0
    nw4r::math::VEC3 mPushMax; // at 0xFC
    bool mIsHit;               // at 0x108
};

template <typename TCollider, typename TOwner>
void RPUtlRigidCollider::CreateColliders(TOwner* pOwner) {
    for (int i = 0; i < mSphereNum; i++) {
        mpSpheres[i].pCollider = new TCollider(this, pOwner, i);
        mpSpheres[i].pCollider->mpUserData = reinterpret_cast<void*>(i);
        mpSpheres[i].pCollider->CreateUserData();
        SetSphere(static_cast<u8>(i), nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
                  0.0f);
    }
}

//! @}

#endif
