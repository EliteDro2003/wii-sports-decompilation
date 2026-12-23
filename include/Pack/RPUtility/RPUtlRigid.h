#ifndef RP_UTILITY_RIGID_H
#define RP_UTILITY_RIGID_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Every function
// and member name below is a guess based on behavior.

/**
 * @brief Rigid body simulation (used by Boxing)
 */
class RPUtlRigid {
public:
    //! Mass
    f32 mMass; // at 0x0
    //! Inertia tensor (body space)
    nw4r::math::MTX34 mInertia; // at 0x4
    //! Inverse mass
    f32 mInvMass; // at 0x34
    //! Inverse inertia tensor (body space)
    nw4r::math::MTX34 mInvInertia; // at 0x38

    //! Position (world space)
    nw4r::math::VEC3 mPos; // at 0x68
    //! Linear velocity
    nw4r::math::VEC3 mVel; // at 0x74
    //! Angular momentum
    nw4r::math::VEC3 mAngMomentum; // at 0x80
    //! Accumulated force for the next step
    nw4r::math::VEC3 mForce; // at 0x8C
    //! Accumulated torque for the next step
    nw4r::math::VEC3 mTorque; // at 0x98

    //! Orientation
    nw4r::math::QUAT mRot; // at 0xA4
    //! Offset from the origin to the center of mass (body space)
    nw4r::math::VEC3 mCenterOffset; // at 0xB4
    //! Inverse inertia tensor (world space)
    nw4r::math::MTX33 mWorldInvInertia; // at 0xC0

    // The vtable pointer follows the data members, at 0xE4

public:
    RPUtlRigid() {}
    virtual ~RPUtlRigid() {} // at 0x8

    /**
     * @brief Resets the body to rest at the origin with unit mass
     */
    virtual void init(); // at 0xC

    /**
     * @brief Advances the simulation, applying the torque as an impulse
     *
     * @param step Time step
     */
    virtual void integrateImpulse(f32 step); // at 0x10

    /**
     * @brief Advances the simulation
     *
     * @param step Time step
     */
    virtual void integrate(f32 step); // at 0x14

    /**
     * @brief Gets the body's transform
     *
     * @param[out] pMtx Transform matrix
     */
    virtual void getMatrix(nw4r::math::MTX34* pMtx) const; // at 0x18

    /**
     * @brief Sets the body's transform
     *
     * @param rMtx Transform matrix
     */
    virtual void setMatrix(const nw4r::math::MTX34& rMtx); // at 0x1C

    /**
     * @brief Blends the body's transform with a target transform
     *
     * @param[out] pMtx Blended transform matrix
     * @param rTarget Target transform matrix
     * @param t Weight of the current transform (0 = target only)
     */
    virtual void blendMatrix(nw4r::math::MTX34* pMtx,
                             const nw4r::math::MTX34& rTarget,
                             f32 t); // at 0x20

    /**
     * @brief Gets the rotation for one unit of time at the current angular
     * velocity, as an unnormalized quaternion
     *
     * @param[out] pSpin Rotation quaternion
     */
    virtual void getSpinQuat(nw4r::math::QUAT* pSpin) const; // at 0x24

    // NOTE: Name is a guess (RPBoxSandbag).
    /**
     * @brief Adds a force at a point in world space
     */
    void applyForceAt(const nw4r::math::VEC3& rPos, f32 linRate, f32 angRate,
                      const nw4r::math::VEC3& rForce) {
        nw4r::math::VEC3 offset(rPos.x - mPos.x, rPos.y - mPos.y,
                                rPos.z - mPos.z);
        applyForce(offset, linRate, angRate, rForce);
    }

    void GetPos(nw4r::math::VEC3* pPos) const {
        pPos->x = mPos.x;
        pPos->y = mPos.y;
        pPos->z = mPos.z;
    }

    // NOTE: Name is a guess (RPBoxSandbag).
    /**
     * @brief Adds a force at a point in world space
     */
    void applyForceAt(const nw4r::math::VEC3& rPos, f32 linRate, f32 angRate,
                      const nw4r::math::VEC3& rForce) {
        nw4r::math::VEC3 offset(rPos.x - mPos.x, rPos.y - mPos.y,
                                rPos.z - mPos.z);
        applyForce(offset, linRate, angRate, rForce);
    }

    void setMass(f32 mass) {
        mMass = mass;
        mInvMass = 1.0f / mass;
    }

    /**
     * @brief Responds to a contact, adding forces to the next step
     *
     * @param rNormal Contact normal
     * @param rPoint Contact point (world space)
     * @param restitution Restitution coefficient
     * @param linFriction Linear friction coefficient
     * @param angFriction Angular friction coefficient
     * @param spinLinRate Strength of the linear spin response
     * @param spinAngRate Strength of the angular spin response
     */
    void collide(const nw4r::math::VEC3& rNormal,
                 const nw4r::math::VEC3& rPoint, f32 restitution,
                 f32 linFriction, f32 angFriction, f32 spinLinRate,
                 f32 spinAngRate);

    /**
     * @brief Responds to a contact by changing the velocity directly
     *
     * @param rNormal Contact normal, scaled by the penetration depth
     * @param restitution Restitution coefficient
     * @param friction Fraction of the tangential velocity kept
     * @param depth Penetration depth scale
     */
    void collideVelocity(const nw4r::math::VEC3& rNormal, f32 restitution,
                         f32 friction, f32 depth);

    /**
     * @brief Applies a force at an offset from the center of mass
     *
     * @param rOffset Offset from the center of mass
     * @param linRate Scale for the linear part of the force
     * @param angRate Scale for the angular part of the force
     * @param rForce Force
     */
    void applyForce(const nw4r::math::VEC3& rOffset, f32 linRate,
                    f32 angRate, const nw4r::math::VEC3& rForce);

    /**
     * @brief Sets the inertia tensor of a solid sphere
     *
     * @param radius Sphere radius
     * @param mass Sphere mass
     */
    void setSphereInertia(f32 radius, f32 mass);

    /**
     * @brief Sets the inertia tensor of a solid box
     *
     * @param x Box size (X)
     * @param y Box size (Y)
     * @param z Box size (Z)
     * @param mass Box mass
     */
    void setBoxInertia(f32 x, f32 y, f32 z, f32 mass);

private:
    void setInertia(const nw4r::math::MTX34& rInertia) {
        nw4r::math::MTX34Copy(&mInertia, &rInertia);
        nw4r::math::MTX34Inv(&mInvInertia, &mInertia);
    }
};

#endif
