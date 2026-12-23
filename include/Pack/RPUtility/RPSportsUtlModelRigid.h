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
 */
struct RPSportsUtlModelRigidParam {
    RPSportsUtlModelRigidParam();

    u32 unk0;   // at 0x0
    f32 mass;   // at 0x4
    f32 unk8;   // at 0x8
    f32 radius; // at 0xC
    f32 unk10;  // at 0x10
    f32 unk14;  // at 0x14
    f32 unk18;  // at 0x18
    f32 unk1C;  // at 0x1C
};

/**
 * @brief Pair of vectors allocated by the rigid model
 */
struct RPSportsUtlModelRigidVecPair {
    RPSportsUtlModelRigidVecPair();

    void Reset(const EGG::Vector3f& rVec) {
        second = rVec;
        for (int i = 0; i < 3; i++) {
            first(i) = second(i);
        }
    }

    void Extend(const EGG::Vector3f& rVec) {
        if (rVec.x < first.x) {
            first.x = rVec.x;
        }
        if (rVec.y < first.y) {
            first.y = rVec.y;
        }
        if (rVec.z < first.z) {
            first.z = rVec.z;
        }
        if (rVec.x > second.x) {
            second.x = rVec.x;
        }
        if (rVec.y > second.y) {
            second.y = rVec.y;
        }
        if (rVec.z > second.z) {
            second.z = rVec.z;
        }
    }

    EGG::Vector3f first;  // at 0x0 (minimum)
    EGG::Vector3f second; // at 0xC (maximum)
};

/**
 * @brief Contact plane passed to RPSportsUtlModelRigid::Collide
 */
struct RPSportsUtlModelRigidContact {
    f32 restitution;      // at 0x0
    f32 staticFriction;   // at 0x4
    f32 kineticFriction;  // at 0x8
    EGG::Vector3f normal; // at 0xC
    f32 depth;            // at 0x18
    f32 spinFriction;     // at 0x1C
};

/**
 * @brief Per-contact result of RPSportsUtlModelRigid::Collide
 */
struct RPSportsUtlModelRigidHit {
    bool hit;          // at 0x0
    EGG::Vector3f pos; // at 0x4
    f32 impulse;       // at 0x10
};

/**
 * @brief Model that moves as a rigid body (sphere inertia)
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
     * @param[out] pResponse Push-out, linear and angular velocity changes
     * @param[out] pHits Per-contact results (optional)
     * @param noBounce Whether to cancel small upward bounces
     */
    void Collide(int num, const RPSportsUtlModelRigidContact* pContacts,
                 EGG::Vector3f* pResponse, RPSportsUtlModelRigidHit* pHits,
                 int noBounce);

    /**
     * @brief Advances the body by one frame
     */
    void Step();

    /**
     * @brief Rebuilds the rotation matrix and its inverse from the axes
     */
    void UpdateMtx();

protected:
    RPSportsUtlModelRigidParam mParam;     // at 0x60
    nw4r::math::MTX34 mMtx;               // at 0x80
    nw4r::math::MTX34 mInvMtx;            // at 0xB0
    EGG::Vector3f mVecE0;                 // at 0xE0
    f32 mInertia;                         // at 0xEC
    EGG::Vector3f mPrevPos;               // at 0xF0
    RPSportsUtlModelRigidVecPair* mpPair0; // at 0xFC
    RPSportsUtlModelRigidVecPair* mpPair1; // at 0x100
    RPSportsUtlModelRigidVecPair* mpPair2; // at 0x104
};

//! @}

#endif
