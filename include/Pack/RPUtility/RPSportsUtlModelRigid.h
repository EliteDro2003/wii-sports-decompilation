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

    nw4r::math::VEC3 first;  // at 0x0
    nw4r::math::VEC3 second; // at 0xC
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
    EGG::Vector3f GetSpinVelocity(const EGG::Vector3f& rOffset);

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
