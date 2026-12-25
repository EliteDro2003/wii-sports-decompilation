#ifndef RP_UTILITY_RIGID_H
#define RP_UTILITY_RIGID_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Every function
// and member name below is a guess based on behavior.

/**
 * @brief Rigid body of Boxing: head, arms, sandbag and balls, among others
 * @details Forces and torques add up until integrate or integrateImpulse moves
 * the body by a step and clears them. One step is a part of a frame, see
 * RPUtlDohObjMgrBase.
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

    //! Position of the center of mass (world space)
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
    //! Offset from the center of mass to the origin (body space)
    nw4r::math::VEC3 mCenterOffset; // at 0xB4
    //! Inverse inertia tensor (world space)
    nw4r::math::MTX33 mWorldInvInertia; // at 0xC0

    // The vtable pointer follows the data members, at 0xE4

public:
    RPUtlRigid() {}
    virtual ~RPUtlRigid() {} // at 0x8

    virtual void init();                                   // at 0xC
    virtual void integrateImpulse(f32 step);               // at 0x10
    virtual void integrate(f32 step);                      // at 0x14
    virtual void getMatrix(nw4r::math::MTX34* pMtx) const; // at 0x18
    virtual void setMatrix(const nw4r::math::MTX34& rMtx); // at 0x1C
    virtual void blendMatrix(nw4r::math::MTX34* pMtx,
                             const nw4r::math::MTX34& rTarget,
                             f32 t);                         // at 0x20
    virtual void getSpinQuat(nw4r::math::QUAT* pSpin) const; // at 0x24

    /**
     * @brief Adds a force at a point in world space, see applyForce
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

    f32 getMass() const {
        return mMass;
    }
    void setMass(f32 mass) {
        mMass = mass;
        mInvMass = 1.0f / mass;
    }

    void collide(const nw4r::math::VEC3& rNormal,
                 const nw4r::math::VEC3& rPoint, f32 restitution,
                 f32 linFriction, f32 angFriction, f32 spinLinRate,
                 f32 spinAngRate);
    void collideVelocity(const nw4r::math::VEC3& rNormal, f32 restitution,
                         f32 friction, f32 depth);
    void applyForce(const nw4r::math::VEC3& rOffset, f32 linRate, f32 angRate,
                    const nw4r::math::VEC3& rForce);
    void setSphereInertia(f32 radius, f32 mass);
    void setBoxInertia(f32 x, f32 y, f32 z, f32 mass);

private:
    /**
     * @brief Sets the inertia tensor and its inverse
     */
    void setInertia(const nw4r::math::MTX34& rInertia) {
        nw4r::math::MTX34Copy(&mInertia, &rInertia);
        nw4r::math::MTX34Inv(&mInvInertia, &mInertia);
    }
};

#endif
