#ifndef RP_UTILITY_SPORTS_UTL_MODEL_RIGID_H
#define RP_UTILITY_SPORTS_UTL_MODEL_RIGID_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPSportsUtlModel.h>

#include <egg/geom.h>
#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Construction parameters for a rigid model (used by Bowling's ball)
 * @details All rates are per physics step.
 */
struct RPSportsUtlModelRigidParam {
    RPSportsUtlModelRigidParam();

    u32 unk0;      // at 0x0, copied but never read
    f32 mass;      // at 0x4
    f32 gravity;   // at 0x8, subtracted from the Y velocity per step
    f32 radius;    // at 0xC
    f32 unk10;     // at 0x10, copied but never read
    f32 restSpeed; // at 0x14, a slower body counts as resting
    f32 drag;      // at 0x18, share of velocity and spin lost per step
    f32 unk1C;     // at 0x1C, copied but never read
};

/**
 * @brief Range of a vector: the lowest and the highest value per axis
 * @details The rigid model collects the effects of all contacts of a step in
 * such ranges. A range starts at zero, so the sum of both ends adds the
 * strongest effect in each direction instead of adding up every contact.
 */
struct RPSportsUtlModelRigidVecPair {
    RPSportsUtlModelRigidVecPair();

    void Reset(const EGG::Vector3f& rVec) {
        max = rVec;
        for (int i = 0; i < 3; i++) {
            min(i) = max(i);
        }
    }

    void Extend(const EGG::Vector3f& rVec) {
        if (rVec.x < min.x) {
            min.x = rVec.x;
        }
        if (rVec.y < min.y) {
            min.y = rVec.y;
        }
        if (rVec.z < min.z) {
            min.z = rVec.z;
        }
        if (rVec.x > max.x) {
            max.x = rVec.x;
        }
        if (rVec.y > max.y) {
            max.y = rVec.y;
        }
        if (rVec.z > max.z) {
            max.z = rVec.z;
        }
    }

    EGG::Vector3f min; // at 0x0
    EGG::Vector3f max; // at 0xC
};

/**
 * @brief Contact plane passed to RPSportsUtlModelRigid::Collide
 */
struct RPSportsUtlModelRigidContact {
    f32 restitution;      // at 0x0
    f32 staticFriction;   // at 0x4
    f32 kineticFriction;  // at 0x8
    EGG::Vector3f normal; // at 0xC
    f32 depth;            // at 0x18, how far the body is inside
    f32 spinFriction;     // at 0x1C, spin around the normal lost per contact
};

/**
 * @brief Per-contact result of RPSportsUtlModelRigid::Collide
 * @details Without a hit, only the flag is set.
 */
struct RPSportsUtlModelRigidHit {
    bool hit;          // at 0x0, whether the body moved against the plane
    EGG::Vector3f pos; // at 0x4, contact point
    f32 impulse;       // at 0x10, mass * velocity change
};

/**
 * @brief Model that moves as a rigid sphere: the ball of Bowling
 * @details The owner calls Step once per physics step, finds the contacts
 * itself, passes them to Collide and applies the response. The base class holds
 * the position, the axes and the velocity (mVec1C).
 */
class RPSportsUtlModelRigid : public RPSportsUtlModel {
public:
    RPSportsUtlModelRigid(const RPSportsUtlModelRigidParam& rParam);
    virtual ~RPSportsUtlModelRigid();

    /**
     * @brief Gets the velocity that the spin gives a point
     *
     * @param rOffset Offset of the point from the center
     */
    EGG::Vector3f GetSpinVelocity(const EGG::Vector3f& rOffset) const;

    /**
     * @brief Computes the velocity changes from a contact
     * @details The outputs stay unset when rVel is about zero.
     *
     * @param[out] pLinVel Linear velocity change
     * @param[out] pAngVel Angular velocity change
     * @param rPoint Contact point
     * @param rVel Contact velocity
     */
    void CalcContact(EGG::Vector3f* pLinVel, EGG::Vector3f* pAngVel,
                     const EGG::Vector3f& rPoint, const EGG::Vector3f& rVel,
                     f32 linRate, f32 angRate, f32 friction);

    /**
     * @brief Applies the velocity changes from a contact
     */
    void ApplyContact(const EGG::Vector3f& rPoint, const EGG::Vector3f& rVel,
                      f32 linRate, f32 angRate, f32 friction);

    /**
     * @brief Gets how the body moves against a surface
     *
     * @param rNormal Surface normal
     * @param[out] pVel Velocity of the contact point (optional)
     * @return 0 if at rest, 2 if rolling without slipping, otherwise 1
     */
    int GetContactState(const EGG::Vector3f& rNormal, EGG::Vector3f* pVel);

    /**
     * @brief Responds to a set of contact planes
     *
     * @param num Number of contacts
     * @param pContacts Contacts
     * @param[out] pResponse Three vectors: push-out, velocity change and spin
     * change (around the axes of the body). The body itself does not change.
     * @param[out] pHits Per-contact results (optional)
     * @param noBounce Whether to cancel a bounce that is not faster than one
     * step of gravity
     */
    void Collide(int num, const RPSportsUtlModelRigidContact* pContacts,
                 EGG::Vector3f* pResponse, RPSportsUtlModelRigidHit* pHits,
                 int noBounce);

    /**
     * @brief Advances the body by one physics step
     */
    void Step();

    /**
     * @brief Rebuilds the rotation matrix and its inverse from the axes
     */
    void UpdateMtx();

protected:
    RPSportsUtlModelRigidParam mParam; // at 0x60
    //! Rotation only, without the position
    nw4r::math::MTX34 mMtx;    // at 0x80
    nw4r::math::MTX34 mInvMtx; // at 0xB0
    //! Rotation per step around the axes of the body, in radians
    EGG::Vector3f mSpin; // at 0xE0
    f32 mInertia;        // at 0xEC
    //! Position before the last Step
    EGG::Vector3f mPrevPos; // at 0xF0

    // Ranges that Collide collects over all contacts
    RPSportsUtlModelRigidVecPair* mpPushRange;     // at 0xFC
    RPSportsUtlModelRigidVecPair* mpVelocityRange; // at 0x100
    RPSportsUtlModelRigidVecPair* mpSpinRange;     // at 0x104
};

//! @}

#endif
