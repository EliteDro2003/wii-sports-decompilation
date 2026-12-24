#ifndef RP_KERNEL_EFFECT_CREATOR_H
#define RP_KERNEL_EFFECT_CREATOR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysEffectMemoryManager.h>

#include <egg/core.h>

#include <nw4r/ef.h>

//! @addtogroup rp_kernel
//! @{

/**
 * @brief Owns a pair of effect files and creates, calculates and draws the
 * effects of its type
 *
 * RPSysEffectMgr has one for each creator type (ECreatorType). An effect
 * belongs to a group, whose ID holds the draw scene ID (bits 0-3), the draw
 * group (bits 4-6) and the creator type (from bit 7).
 *
 * A creator can also have a second effect system for slow motion, which only
 * Boxing uses. Effects with cUserDataFlag_Slow run in it. The slower the
 * motion, the fewer frames calculate a step (setFrameRate). In each frame, its
 * effects are drawn between their last two steps, so their movement stays
 * smooth.
 */
class RPSysEffectCreator : public EGG::Disposer {
public:
    explicit RPSysEffectCreator(u32 type);
    virtual ~RPSysEffectCreator(); // at 0x8

    void setEffectResource(void* pEffectProject, void* pTextureProject);
    void resetEffectResource();

    void createSlowSystem();
    void setFrameRate(f32 rate);
    bool isSlowSystem() const;
    bool isSlowEffect() const;

    void stopAllEffect();
    nw4r::ef::Effect* createEffect(const char* pName, u32 drawSceneID);

    void update();
    void draw(const nw4r::ef::DrawInfo& drawInfo, u32 drawSceneID,
              u32 drawGroup);

    /**
     * @brief Tests whether the creator has its effect files
     */
    bool isActive() const {
        return mpEffectProject != NULL && mpTextureProject != NULL;
    }

    /**
     * @brief Gets the file with the effect textures (or NULL)
     */
    nw4r::ef::TextureProject* getTextureProject() const {
        return mpTextureProject;
    }

private:
    /**
     * @brief Buffers for the last two steps of the slow-motion system
     */
    enum ESlowBuffer {
        cSlowBuffer_1, //!< First of the two alternating buffers
        cSlowBuffer_2, //!< Second of the two alternating buffers

        cSlowBuffer_Max
    };

    //! Slow system effect object pool size
    static const u16 cSlowEffectMax = 50;
    //! Slow system emitter object pool size
    static const u16 cSlowEmitterMax = 100;
    //! Slow system particle manager object pool size
    static const u16 cSlowParticleManagerMax = 100;
    //! Slow system particle object pool size
    static const u16 cSlowParticleMax = 500;

private:
    //! Creator type part of the group IDs
    u32 mCreatorGroupID; // at 0x10

    //! Effect data project (.BREFF)
    nw4r::ef::EffectProject* mpEffectProject; // at 0x14
    //! Effect texture project (.BREFT)
    nw4r::ef::TextureProject* mpTextureProject; // at 0x18

    //! Buffer of the newer step (ESlowBuffer). The other has the older one.
    u32 mSlowBuffer; // at 0x1C
    //! Whether the slow-motion system calculates a step in the next update
    BOOL mIsSlowEffect; // at 0x20

    //! Position between the older step (0) and the newer one (1)
    f32 mFrame; // at 0x24
    //! Steps of the slow-motion system per update, between 0 and 1
    f32 mFrameRate; // at 0x28

    //! Effect system for slow-motion effects (NULL: none)
    nw4r::ef::EffectSystem* mpSlowEffectSystem; // at 0x2C
    //! Memory of the slow-motion system
    RPSysEffectMemoryManager* mpSlowMemoryManager; // at 0x30

    //! Emitter parameters of the last two steps, by the emitter's object index
    nw4r::ef::EmitterParameter* mpSlowEmitter[cSlowBuffer_Max]; // at 0x34
    //! Particle parameters of the last two steps, by the particle's object
    //! index
    nw4r::ef::ParticleParameter* mpSlowParticle[cSlowBuffer_Max]; // at 0x3C
};

//! @}

#endif
