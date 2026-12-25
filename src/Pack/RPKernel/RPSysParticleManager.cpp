#include <Pack/RPKernel.h>

/**
 * @brief Constructor
 */
RPSysParticleManager::RPSysParticleManager() : mModifyFlags(0) {
    Reset();
}

/**
 * @brief Destructor
 */
RPSysParticleManager::~RPSysParticleManager() {}

/**
 * @brief Prepares this particle manager for creation
 *
 * @param pParent Parent emitter
 * @param pResource Emitter resource data
 * @return Success
 */
bool RPSysParticleManager::Initialize(nw4r::ef::Emitter* pParent,
                                      nw4r::ef::EmitterResource* pResource) {
    bool success = nw4r::ef::ParticleManager::Initialize(pParent, pResource);

    Reset();
    return success;
}

/**
 * @brief Updates the particles, and applies the modifiers to those that just
 * had their first update
 */
void RPSysParticleManager::Calc() {
    nw4r::ef::ParticleManager::Calc();

    if (mModifyFlags == 0) {
        return;
    }

    nw4r::ef::Particle* pPrev = NULL;

    RP_NW4R_LIST_FOREACH (nw4r::ef::Particle, it,
                          GetParticleList()->mActiveList) {
        nw4r::ef::ReferencedObject::LifeStatus status = it->GetLifeStatus();

        if (it->mTick != 1) {
            continue;
        }

        if (!(status == nw4r::ef::ReferencedObject::NW4R_EF_LS_ACTIVE ||
              status == nw4r::ef::ReferencedObject::NW4R_EF_LS_WAIT)) {
            continue;
        }

        if (mModifyFlags & EFlag_ModifyLife) {
            it->mLife = mModifyLife;
        }

        nw4r::ef::ParticleParameter* pParameter = it->GetParticleParameter();
        if (pParameter == NULL) {
            continue;
        }

        if (mModifyFlags & EFlag_ModifySize) {
            pParameter->mSize = mModifySize;
        }

        if (mModifyFlags & EFlag_ModifyRotate) {
            pParameter->mRotate = mModifyRotate;
        }

        pPrev = it;
    }
}

/**
 * @brief Sets the life of new particles
 *
 * Each particle gets it once, in its first update. Older ones do not change.
 *
 * @param life New life
 */
void RPSysParticleManager::SetParticleLife(u16 life) {
    mModifyFlags |= EFlag_ModifyLife;
    mModifyLife = life;
}

static inline void SetVec2(nw4r::math::VEC2* pVec, f32 x, f32 y) {
    pVec->x = x;
    pVec->y = y;
}

/**
 * @brief Sets the size of new particles
 *
 * Each particle gets it once, in its first update. Older ones do not change.
 *
 * @param rSize New size
 */
void RPSysParticleManager::SetParticleSize(nw4r::math::VEC2& rSize) {
    mModifyFlags |= EFlag_ModifySize;
    SetVec2(&mModifySize, rSize.x, rSize.y);
}

/**
 * @brief Sets the rotation of new particles
 *
 * Each particle gets it once, in its first update. Older ones do not change.
 *
 * @param rRotate New rotation
 */
void RPSysParticleManager::SetParticleRotate(const nw4r::math::VEC3& rRotate) {
    mModifyFlags |= EFlag_ModifyRotate;
    mModifyRotate = rRotate;
}

/**
 * @brief Resets all particle modifiers
 */
void RPSysParticleManager::Reset() {
    mModifyFlags = 0;

    mModifyLife = 0;

    mModifySize.x = 1.0f;
    mModifySize.y = 1.0f;

    mModifyRotate.x = 0.0f;
    mModifyRotate.y = 0.0f;
    mModifyRotate.z = 0.0f;
}
