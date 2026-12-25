#ifndef RP_KERNEL_PARTICLE_MANAGER_H
#define RP_KERNEL_PARTICLE_MANAGER_H
#include <Pack/types_pack.h>

#include <nw4r/ef.h>
#include <nw4r/math.h>

//! @addtogroup rp_kernel
//! @{

/**
 * @brief Particle manager
 */
class RPSysParticleManager : public nw4r::ef::ParticleManager {
public:
    RPSysParticleManager();

    virtual ~RPSysParticleManager(); // at 0x20

    virtual bool
    Initialize(nw4r::ef::Emitter* pParent,
               nw4r::ef::EmitterResource* pResource) override; // at 0x10

    virtual void Calc() override; // at 0x18

    virtual void SetParticleLife(u16 life);                          // at 0x24
    virtual void SetParticleSize(nw4r::math::VEC2& rSize);           // at 0x28
    virtual void SetParticleRotate(const nw4r::math::VEC3& rRotate); // at 0x2C

private:
    /**
     * @brief Particle modifier flags
     */
    enum {
        EFlag_ModifyLife = 1 << 0,   //!< Life modifier is set
        EFlag_ModifySize = 1 << 1,   //!< Size modifier is set
        EFlag_ModifyRotate = 1 << 2, //!< Rotate modifier is set
    };

private:
    virtual void Reset(); // at 0x30

private:
    //! Which modifiers have been set
    u32 mModifyFlags; // at 0xBC

    //! Particle life modifier
    u16 mModifyLife; // at 0xC0
    //! Particle size modifier
    nw4r::math::VEC2 mModifySize; // at 0xC4
    //! Particle rotation modifier
    nw4r::math::VEC3 mModifyRotate;
};

//! @}

#endif
