#ifndef RP_UTILITY_SPORTS_UTL_MODEL_H
#define RP_UTILITY_SPORTS_UTL_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>
#include <Pack/RPKernel/IRPSysHostIOSocket.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// Forward declarations
class RPGrpModel;

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Model with a position, three axes and one scale for all of them
 * @details The ball of Bowling (RPSportsUtlModelRigid) and the background of
 * the party menus derive from it. This class only stores the velocity, the
 * rigid model moves with it.
 */
class RPSportsUtlModel : public RP_DEBUG_STUB_1,
                         public IRPSysHostIOSocket,
                         public IRPGrpDrawObject {
public:
    RPSportsUtlModel();
    virtual ~RPSportsUtlModel();

    virtual nw4r::math::VEC3& GetPos();          // at 0x34
    virtual void SetPos(const nw4r::math::VEC3& rPos); // at 0x38
    virtual nw4r::math::VEC3& GetVelocity();     // at 0x3C
    virtual void SetVelocity(const nw4r::math::VEC3& rVec); // at 0x40
    virtual nw4r::math::VEC3& GetVec28();        // at 0x44
    virtual void SetVec28(const nw4r::math::VEC3& rVec); // at 0x48
    virtual nw4r::math::VEC3& GetAxisZ();        // at 0x4C
    virtual void SetAxisZ(const nw4r::math::VEC3& rAxis); // at 0x50
    virtual nw4r::math::VEC3& GetAxisY();        // at 0x54
    virtual void SetAxisY(const nw4r::math::VEC3& rAxis); // at 0x58
    virtual nw4r::math::VEC3& GetAxisX();        // at 0x5C
    virtual void SetAxisX(const nw4r::math::VEC3& rAxis); // at 0x60
    virtual f32 GetScale();                      // at 0x64
    virtual void SetScale(f32 scale);            // at 0x68
    virtual RPGrpModel* GetModel();              // at 0x6C
    virtual void SetModel(RPGrpModel* pModel);   // at 0x70

    virtual void Calc(); // at 0x74

    void ResetAxisX();

protected:
    nw4r::math::VEC3 mPos;      // at 0x10
    nw4r::math::VEC3 mVelocity; // at 0x1C, distance per physics step
    nw4r::math::VEC3 mVec28;    // at 0x28, zero, nothing reads it
    nw4r::math::VEC3 mAxisZ;    // at 0x34
    nw4r::math::VEC3 mAxisY;    // at 0x40
    nw4r::math::VEC3 mAxisX;    // at 0x4C
    f32 mScale;                 // at 0x58
    RPGrpModel* mpModel;        // at 0x5C
};

//! @}

#endif
