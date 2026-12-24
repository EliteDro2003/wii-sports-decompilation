#ifndef RP_KERNEL_EFFECT_BASE_H
#define RP_KERNEL_EFFECT_BASE_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <nw4r/ef.h>
#include <nw4r/math.h>

//! @addtogroup rp_kernel
//! @{

/**
 * @brief One effect, found by its name in the effect files of the scene
 *
 * create() starts the effect, through RPSysEffectMgr. Then the owner sets its
 * position, scale or matrix and calls update(), which passes them on. The
 * setters for emitters and particles do not need update(), but do nothing while
 * there is no effect (except setPtclAnim).
 *
 * The destructor does not stop the effect. So a local object can start an
 * effect that then plays by itself.
 *
 * RPSysEffectCreator calculates and draws the effect. The draw scene ID decides
 * in which views it is drawn.
 */
class RPSysEffect {
public:
    RPSysEffect(const char* pName, u32 drawSceneID, u32 creatorType);
    virtual ~RPSysEffect(); // at 0x8

    virtual bool create();     // at 0xC
    virtual void fade();       // at 0x10
    virtual void followFade(); // at 0x14
    virtual void forceKill();  // at 0x18

    virtual void setDisableCalc(bool disable);     // at 0x1C
    virtual void setDisableDraw(bool disable);     // at 0x20
    virtual void setDisableCalcDraw(bool disable); // at 0x24

    virtual void setLife(u16 life);                          // at 0x28
    virtual void setEmitRatio(f32 ratio);                    // at 0x2C
    virtual void setEmitInterval(u16 interval);              // at 0x30
    virtual void setEmitEmitDiv(u16 emitDiv);                // at 0x34
    virtual void setPowerRadiationDir(f32 power);            // at 0x38
    virtual void setPowerSpecDir(f32 power);                 // at 0x3C
    virtual void setPowerSpecDirAdd(f32 add);                // at 0x40
    virtual void setSpecDir(const nw4r::math::VEC3& dir);    // at 0x44
    virtual void setSpecDirAdd(const nw4r::math::VEC3& add); // at 0x48

    virtual void setVelocity(const nw4r::math::VEC3& velocity); // at 0x4C

    virtual void setColor(u8 r, u8 g, u8 b, u8 a); // at 0x50
    virtual void setColor(u8 r, u8 g, u8 b);       // at 0x54
    virtual void setColor(u8 a);                   // at 0x58

    virtual void
    setDefaultParticleSize(nw4r::math::VEC2& size);         // at 0x5C
    virtual void setParticleScale(nw4r::math::VEC2& scale); // at 0x60

    virtual void
    setDefaultParticleRotate(const nw4r::math::VEC3& rotate);       // at 0x64
    virtual void setParticleRotate(const nw4r::math::VEC3& rotate); // at 0x68

    virtual void setLocalScale(const nw4r::math::VEC3& scale); // at 0x6C
    virtual void
    setDynamicsScale(const nw4r::math::VEC3& scale,
                     const nw4r::math::VEC2* pParticleScale); // at 0x70

    virtual void setScale(f32 scale);                        // at 0x74
    virtual void setScale(const nw4r::math::VEC3& scale);    // at 0x78
    virtual void setPos(const nw4r::math::VEC3& position);   // at 0x7C
    virtual void setMtx(const nw4r::math::MTX34& transform); // at 0x80

    virtual void setPtclAnim(int track, bool enable); // at 0x84

    virtual void update(); // at 0x88

    virtual bool getUserFlag(int idx) const; // at 0x8C
    virtual u8 getSlider(int idx) const;     // at 0x90

    virtual void reset(); // at 0x94

    /**
     * @brief Tests whether the handle still refers to an effect, which may
     * have finished
     */
    bool isValid() const {
        return mHandle.IsValid();
    }

    /**
     * @brief Tests whether the effect exists and has not finished
     */
    bool isAlive() const {
        return mHandle.IsAlive();
    }

private:
    /**
     * @brief Effect state flags (bit indices), which stay set until reset
     */
    enum {
        cFlag_HasPosition,  //!< The owner has set a position
        cFlag_HasTransform, //!< The owner has set a matrix
        cFlag_HasScale,     //!< The owner has set a scale
    };

    //! Size of the effect name, with the terminator
    static const u32 cNameMax = 32;

private:
    //! Handle that refers to no effect
    static const nw4r::ef::Handle<nw4r::ef::Effect> cInvalidHandle;

    //! Effect name
    char mName[cNameMax]; // at 0x4

    //! Draw scene ID (see RPSysEffectMgr)
    u32 mDrawSceneID; // at 0x24
    //! Effect creator to use (RPSysEffectMgr::ECreatorType)
    u32 mCreatorType; // at 0x28

    //! Effect state flags
    EGG::TBitFlag<u32> mFlags; // at 0x2C

    //! Effect scale
    nw4r::math::VEC3 mScale; // at 0x30
    //! Effect position. Replaces the translation of the matrix.
    nw4r::math::VEC3 mPosition; // at 0x3C
    //! Effect transformation matrix
    nw4r::math::MTX34 mTransform; // at 0x48

    //! Effect handle
    nw4r::ef::Handle<nw4r::ef::Effect> mHandle; // at 0x78
};

//! @}

#endif
