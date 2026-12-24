#include <Pack/RPAssert.h>
#include <Pack/RPKernel.h>

#include <nw4r/ef.h>
#include <nw4r/math.h>

#include <cmath>
#include <cstring>

/**
 * @brief Handle that refers to no effect
 */
const nw4r::ef::Handle<nw4r::ef::Effect> RPSysEffect::cInvalidHandle;

/**
 * @brief Constructor
 *
 * @param pName Effect name, at most 31 characters
 * @param drawSceneID Draw scene ID
 * @param creatorType Effect creator to use (RPSysEffectMgr::ECreatorType)
 */
RPSysEffect::RPSysEffect(const char* pName, u32 drawSceneID, u32 creatorType) {
    RP_ASSERT(pName != NULL);
    RP_ASSERT(std::strlen(pName) < cNameMax);
    RP_ASSERT(drawSceneID < RPSysEffectMgr::cDrawSceneID_Max);
    RP_ASSERT(creatorType < RPSysEffectMgr::cCreatorType_Max);

    // @bug The retail game does not check the length, because the assertion is
    // compiled out. A longer name runs into the members after mName. Those
    // are set below, so its end is lost. No name in the game is that long.
#if defined(BUG_FIX)
    std::strncpy(mName, pName, cNameMax - 1);
    mName[cNameMax - 1] = '\0';
#else
    std::strcpy(mName, pName);
#endif

    mDrawSceneID = drawSceneID;
    mCreatorType = creatorType;

    reset();
}

/**
 * @brief Destructor
 *
 * Does not stop the effect.
 */
RPSysEffect::~RPSysEffect() {}

/**
 * @brief Starts the effect, unless it is still playing
 *
 * Also calls reset, so set the position, scale and matrix after this.
 *
 * @return Whether a new effect was started
 */
bool RPSysEffect::create() {
    if (isValid() && !isAlive()) {
        mHandle = cInvalidHandle;
    }

    if (!isValid()) {
        reset();

        mHandle = RP_GET_INSTANCE(RPSysEffectMgr)
                      ->createEffect(mName, mDrawSceneID, mCreatorType);

        return isValid();
    }

    return false;
}

/**
 * @brief Stops the emitters and lets go of the effect. The particles that
 * exist live on, unless the effect file ties them to the life of the emitter.
 */
void RPSysEffect::fade() {
    if (isValid()) {
        mHandle.GetPtr()->RetireEmitterAll();
        mHandle = cInvalidHandle;
    }
}

/**
 * @brief Stops the emitters, but keeps the effect, so that update still moves
 * its particles
 */
void RPSysEffect::followFade() {
    if (isValid()) {
        mHandle.GetPtr()->RetireEmitterAll();
    }
}

/**
 * @brief Removes the effect and its particles at once
 */
void RPSysEffect::forceKill() {
    if (isValid()) {
        mHandle.GetPtr()->RetireEmitterAll();
        mHandle.GetPtr()->RetireParticleAll();
        mHandle = cInvalidHandle;
    }
}

/**
 * @brief Stops or continues the calculation of the effect
 *
 * @param disable Whether to stop it
 */
void RPSysEffect::setDisableCalc(bool disable) {
    if (isValid()) {
        mHandle.GetPtr()->SetFlagDisableCalc(disable);
    }
}

/**
 * @brief Hides or shows the effect
 *
 * @param disable Whether to hide it
 */
void RPSysEffect::setDisableDraw(bool disable) {
    if (isValid()) {
        mHandle.GetPtr()->SetFlagDisableDraw(disable);
    }
}

/**
 * @brief Stops and hides the effect, or continues and shows it
 *
 * @param disable Whether to stop and hide it
 */
void RPSysEffect::setDisableCalcDraw(bool disable) {
    if (isValid()) {
        mHandle.GetPtr()->SetFlagDisableCalc(disable);
        mHandle.GetPtr()->SetFlagDisableDraw(disable);
    }
}

/**
 * @brief Sets the lifetime of new particles
 *
 * @param life Lifetime, in ticks
 */
void RPSysEffect::setLife(u16 life) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);

            if (pEmitter == NULL) {
                continue;
            }

            int numParticleManager = pEmitter->GetNumParticleManager();

            for (int j = 0; j < numParticleManager; j++) {
                RPSysParticleManager* pParticleManager =
                    static_cast<RPSysParticleManager*>(
                        pEmitter->GetParticleManager(j));

                if (pParticleManager == NULL) {
                    continue;
                }

                pParticleManager->SetParticleLife(life);
            }
        }
    }
}

/**
 * @brief Sets how many particles all emitters make in each emission
 *
 * An emitter that animates this value overwrites it. Emitters that space their
 * particles evenly ignore it (see setEmitEmitDiv).
 *
 * @param ratio Number of particles. Fractions add up over the emissions.
 */
void RPSysEffect::setEmitRatio(f32 ratio) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            pEmitter->mParameter.mEmitRatio = ratio;
        }
    }
}

/**
 * @brief Sets the pause between two emissions of all emitters
 *
 * @param interval Ticks without an emission (0 to emit in every tick)
 */
void RPSysEffect::setEmitInterval(u16 interval) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            pEmitter->mParameter.mEmitInterval = interval;
        }
    }
}

/**
 * @brief Sets how finely an emitter divides its shape, if it spaces its
 * particles evenly. Emitters that place them at random ignore it.
 *
 * @param emitDiv Number of divisions. For a line, disc or torus, this is the
 * number of particles in each emission.
 */
void RPSysEffect::setEmitEmitDiv(u16 emitDiv) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            pEmitter->mParameter.mEmitEmitDiv = emitDiv;
        }
    }
}

/**
 * @brief Sets the speed that new particles get in the emitters' radiation
 * direction
 *
 * An emitter that animates this value overwrites it.
 *
 * @param power Speed
 */
void RPSysEffect::setPowerRadiationDir(f32 power) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            pEmitter->mParameter.mVelPowerRadiationDir = power;
        }
    }
}

/**
 * @brief Sets the speed that new particles get in the emitters' specified
 * direction (see setSpecDir)
 *
 * An emitter that animates this value overwrites it.
 *
 * @param power Speed
 */
void RPSysEffect::setPowerSpecDir(f32 power) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            pEmitter->mParameter.mVelPowerSpecDir = power;
        }
    }
}

/**
 * @brief Sets the speed in the specified direction to the value from the effect
 * file plus an offset
 *
 * Calls do not add up.
 *
 * @param add Offset
 */
void RPSysEffect::setPowerSpecDirAdd(f32 add) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            nw4r::ef::EmitterResource* pResource = pEmitter->mResource;
            if (pResource == NULL) {
                continue;
            }

            nw4r::ef::EmitterDesc* pDesc = pResource->GetEmitterDesc();
            if (pDesc == NULL) {
                continue;
            }

            pEmitter->mParameter.mVelPowerSpecDir =
                pDesc->velPowerSpecDir + add;
        }
    }
}

/**
 * @brief Sets the specified direction, one of the directions in which emitters
 * can shoot their particles
 *
 * An emitter keeps it as a rotation from its own +Y axis. The calculation is
 * right only if the emitter is not scaled.
 *
 * @param dir Direction in world-space, of length 1
 */
void RPSysEffect::setSpecDir(const nw4r::math::VEC3& dir) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            nw4r::math::MTX34 localMtx;
            nw4r::math::MTX34 globalMtx;

            pEmitter->CalcGlobalMtx(&globalMtx);
            globalMtx._03 = 0.0f;
            globalMtx._13 = 0.0f;
            globalMtx._23 = 0.0f;

            if (!nw4r::math::MTX34Inv(&localMtx, &globalMtx)) {
                continue;
            }

            nw4r::math::VEC3 localDir;
            nw4r::math::VEC3Transform(&localDir, &localMtx, &dir);

            pEmitter->mParameter.mVelSpecDir.x = //
                std::acosf(localDir.y);

            pEmitter->mParameter.mVelSpecDir.y = //
                std::atan2f(localDir.x, localDir.z);

            pEmitter->mParameter.mVelSpecDir.z = 0.0f;
        }
    }
}

/**
 * @brief Sets the specified direction to the one from the effect file plus an
 * offset
 *
 * Calls do not add up. Like setSpecDir, right only for an emitter without a
 * scale.
 *
 * @param add Offset in world-space, for a direction of length 1
 */
void RPSysEffect::setSpecDirAdd(const nw4r::math::VEC3& add) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            nw4r::ef::EmitterResource* pResource = pEmitter->mResource;
            if (pResource == NULL) {
                continue;
            }

            nw4r::ef::EmitterDesc* pDesc = pResource->GetEmitterDesc();
            if (pDesc == NULL) {
                continue;
            }

            // Direction from the effect file, in world-space
            nw4r::math::MTX34 rot;
            nw4r::math::VEC3 dir(0.0f, 1.0f, 0.0f);
            nw4r::math::MTX34 localMtx;
            nw4r::math::MTX34 globalMtx;

            pEmitter->CalcGlobalMtx(&globalMtx);
            globalMtx._03 = 0.0f;
            globalMtx._13 = 0.0f;
            globalMtx._23 = 0.0f;

            nw4r::math::MTX34RotXYZRad(&rot, pDesc->velSpecDir.x,
                                       pDesc->velSpecDir.y,
                                       pDesc->velSpecDir.z);

            nw4r::math::VEC3Transform(&dir, &rot, &dir);
            nw4r::math::VEC3Transform(&dir, &globalMtx, &dir);

            // Add the offset and go back to the emitter's space
            dir += add;
            nw4r::math::VEC3Normalize(&dir, &dir);

            if (!nw4r::math::MTX34Inv(&localMtx, &globalMtx)) {
                continue;
            }

            nw4r::math::VEC3 localDir;
            nw4r::math::VEC3Transform(&localDir, &localMtx, &dir);

            pEmitter->mParameter.mVelSpecDir.x = //
                std::acosf(localDir.y);

            pEmitter->mParameter.mVelSpecDir.y = //
                std::atan2f(localDir.x, localDir.z);

            pEmitter->mParameter.mVelSpecDir.z = 0.0f;
        }
    }
}

/**
 * @brief Sets a velocity that is added to that of new particles
 *
 * @param velocity Velocity in world-space
 */
void RPSysEffect::setVelocity(const nw4r::math::VEC3& velocity) {
    if (isValid()) {
        mHandle.GetPtr()->SetVelocity(velocity);
    }
}

/**
 * @brief Sets a color that the colors of all particles are multiplied by
 */
void RPSysEffect::setColor(u8 r, u8 g, u8 b, u8 a) {
    if (isValid()) {
        GXColor color = {r, g, b, a};

        mHandle.GetPtr()->Modifier_SetSimpleLightType(
            nw4r::ef::ParticleManager::ParticleModifier::SIMPLELIGHT_AMBIENT);

        mHandle.GetPtr()->Modifier_SetSimpleLightAmbient(color);
    }
}

/**
 * @brief Sets the color of the particles, with full alpha
 */
void RPSysEffect::setColor(u8 r, u8 g, u8 b) {
    setColor(r, g, b, 255);
}

/**
 * @brief Sets the alpha of the particles, with a white color
 */
void RPSysEffect::setColor(u8 a) {
    setColor(255, 255, 255, a);
}

/**
 * @brief Sets the size of new particles
 *
 * @param size Particle size
 */
void RPSysEffect::setDefaultParticleSize(nw4r::math::VEC2& size) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            int numParticleManager = pEmitter->GetNumParticleManager();

            for (int j = 0; j < numParticleManager; j++) {
                RPSysParticleManager* pParticleManager =
                    static_cast<RPSysParticleManager*>(
                        pEmitter->GetParticleManager(j));

                if (pParticleManager == NULL) {
                    continue;
                }

                pParticleManager->SetParticleSize(size);
            }
        }
    }
}

/**
 * @brief Sets a scale that the size of all particles is multiplied by
 *
 * @param scale Particle scale
 */
void RPSysEffect::setParticleScale(nw4r::math::VEC2& scale) {
    if (!isValid()) {
        return;
    }

    mHandle.GetPtr()->Modifier_SetScale(scale);
}

/**
 * @brief Sets the rotation of new particles
 *
 * @param rotate Particle rotation
 */
void RPSysEffect::setDefaultParticleRotate(const nw4r::math::VEC3& rotate) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            int numParticleManager = pEmitter->GetNumParticleManager();

            for (int j = 0; j < numParticleManager; j++) {
                RPSysParticleManager* pParticleManager =
                    static_cast<RPSysParticleManager*>(
                        pEmitter->GetParticleManager(j));

                if (pParticleManager == NULL) {
                    continue;
                }

                pParticleManager->SetParticleRotate(rotate);
            }
        }
    }
}

/**
 * @brief Sets a rotation that is added to that of all particles
 *
 * @param rotate Particle rotation
 */
void RPSysEffect::setParticleRotate(const nw4r::math::VEC3& rotate) {
    if (isValid()) {
        mHandle.GetPtr()->Modifier_SetRotate(rotate);
    }
}

/**
 * @brief Sets the scale of all emitters
 *
 * An emitter that animates its scale overwrites it.
 *
 * @param scale Emitter scale
 */
void RPSysEffect::setLocalScale(const nw4r::math::VEC3& scale) {
    if (isValid()) {
        int numEmitter = mHandle.GetPtr()->GetNumEmitter();

        for (int i = 0; i < numEmitter; i++) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(i);
            if (pEmitter == NULL) {
                continue;
            }

            pEmitter->mParameter.mScale = scale;
            pEmitter->SetMtxDirty();
        }
    }
}

/**
 * @brief Scales the movement of the effect, but not the size of its particles
 *
 * @param scale Effect scale
 * @param pParticleScale Particle scale (NULL for the inverse of the effect
 * scale, so that the particles keep their size)
 */
void RPSysEffect::setDynamicsScale(const nw4r::math::VEC3& scale,
                                   const nw4r::math::VEC2* pParticleScale) {
    nw4r::math::VEC2 particleScale(1.0f, 1.0f);

    if (pParticleScale != NULL) {
        particleScale = *pParticleScale;
    } else {
        f32 sx = scale.x > 0.0f ? scale.x : -scale.x;
        if (sx < EGG::Mathf::epsilon()) {
            particleScale.x = 0.0f;
        } else {
            particleScale.x /= scale.x;
        }

        f32 sy = scale.y > 0.0f ? scale.y : -scale.y;
        if (sy < EGG::Mathf::epsilon()) {
            particleScale.y = 0.0f;
        } else {
            particleScale.y /= scale.y;
        }
    }

    setScale(scale);
    setParticleScale(particleScale);
}

/**
 * @brief Sets the scale for the next update, the same on all axes
 *
 * @param scale Effect scale
 */
void RPSysEffect::setScale(f32 scale) {
    mFlags.setBit(cFlag_HasScale);
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;
}

/**
 * @brief Sets the scale for the next update
 *
 * @param scale Effect scale
 */
void RPSysEffect::setScale(const nw4r::math::VEC3& scale) {
    mFlags.setBit(cFlag_HasScale);
    mScale = scale;
}

/**
 * @brief Sets the position for the next update. It replaces the translation of
 * the matrix.
 *
 * @param position Effect position
 */
void RPSysEffect::setPos(const nw4r::math::VEC3& position) {
    mFlags.setBit(cFlag_HasPosition);
    mPosition = position;
}

/**
 * @brief Sets the transformation matrix for the next update
 *
 * @param transform Effect transformation matrix
 */
void RPSysEffect::setMtx(const nw4r::math::MTX34& transform) {
    mFlags.setBit(cFlag_HasTransform);
    mTransform = transform;
}

/**
 * @brief Switches particle animations of the effect's first emitter on or off
 *
 * This changes the loaded effect file, so it applies to every effect that uses
 * the same emitter.
 *
 * @param track Index of the animation (negative for all of them)
 * @param enable Whether to switch it on
 */
void RPSysEffect::setPtclAnim(int track, bool enable) {
    bool stop = !enable;

    if (isValid()) {
        if (mHandle.GetPtr()->GetNumEmitter() > 0) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(0);

            if (pEmitter != NULL && pEmitter->mResource != NULL) {
                RP_ASSERT(track < pEmitter->mResource->NumPtclTrack());

                if (track < 0) {
                    for (int i = 0; i < pEmitter->mResource->NumPtclTrack();
                         i++) {

                        nw4r::ef::ResAnimCurve res(
                            pEmitter->mResource->GetPtclTrack(i));
                        res.SetStop(stop);
                    }
                } else {
                    nw4r::ef::ResAnimCurve res(
                        pEmitter->mResource->GetPtclTrack(track));
                    res.SetStop(stop);
                }

                return;
            }
        }
    }

    nw4r::ef::Resource* pResource = nw4r::ef::Resource::GetInstance();
    RP_ASSERT(pResource != NULL);

    nw4r::ef::ResEmitter res = pResource->FindEmitter(mName, NULL);
    RP_ASSERT(res.IsValid());
    RP_ASSERT(track < res.NumPtclTrack());

    if (track < 0) {
        for (int i = 0; i < res.NumPtclTrack(); i++) {
            res.GetPtclTrack(i).SetStop(stop);
        }
    } else {
        res.GetPtclTrack(track).SetStop(stop);
    }
}

/**
 * @brief Moves the effect to the matrix, scale and position that were set, or
 * lets go of it if it has finished
 */
void RPSysEffect::update() {
    if (isValid()) {
        nw4r::math::MTX34 mtx;

        if (isAlive()) {
            if (mFlags.onBit(cFlag_HasTransform)) {
                nw4r::math::MTX34Copy(&mtx, &mTransform);
            } else {
                nw4r::math::MTX34Identity(&mtx);
            }

            if (mFlags.onBit(cFlag_HasScale)) {
                mtx._00 *= mScale.x;
                mtx._10 *= mScale.x;
                mtx._20 *= mScale.x;

                mtx._01 *= mScale.y;
                mtx._11 *= mScale.y;
                mtx._21 *= mScale.y;

                mtx._02 *= mScale.z;
                mtx._12 *= mScale.z;
                mtx._22 *= mScale.z;
            }

            if (mFlags.onBit(cFlag_HasPosition)) {
                mtx._03 = mPosition.x;
                mtx._13 = mPosition.y;
                mtx._23 = mPosition.z;
            }

            mHandle.GetPtr()->SetRootMtx(mtx);
        } else {
            mHandle = cInvalidHandle;
        }
    }
}

/**
 * @brief Tests a flag in the user data of the effect's first emitter
 *
 * @param idx Bit index of the flag (see RPSysEffectDefine::EUserDataFlag)
 */
bool RPSysEffect::getUserFlag(int idx) const {
    if (isValid()) {
        if (mHandle.GetPtr()->GetNumEmitter() > 0) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(0);

            if (pEmitter != NULL && pEmitter->mResource != NULL) {
                u16 flags =
                    pEmitter->mResource->GetEmitterDesc()->userdata[2] << 8 |
                    pEmitter->mResource->GetEmitterDesc()->userdata[3];

                return 1 << idx & flags;
            }
        }
    }

    nw4r::ef::ResEmitter res =
        nw4r::ef::Resource::GetInstance()->FindEmitter(mName, NULL);

    u16 flags = res.ptr()->GetEmitterDesc()->userdata[2] << 8 |
                res.ptr()->GetEmitterDesc()->userdata[3];

    return 1 << idx & flags;
}

/**
 * @brief Gets a value from the user data of the effect's first emitter
 *
 * @param idx Index of the value. The two bytes of each pair are swapped.
 * @return Value (0-255)
 */
u8 RPSysEffect::getSlider(int idx) const {
    if (isValid()) {
        if (mHandle.GetPtr()->GetNumEmitter() > 0) {
            nw4r::ef::Emitter* pEmitter = mHandle.GetPtr()->GetEmitter(0);

            if (pEmitter != NULL && pEmitter->mResource != NULL) {
                return pEmitter->mResource->GetEmitterDesc()->userdata[idx ^ 1];
            }
        }
    }

    nw4r::ef::ResEmitter res =
        nw4r::ef::Resource::GetInstance()->FindEmitter(mName, NULL);

    return res.ptr()->GetEmitterDesc()->userdata[idx ^ 1];
}

/**
 * @brief Lets go of the effect without stopping it, and clears the position,
 * scale and matrix
 */
void RPSysEffect::reset() {
    mFlags.makeAllZero();

    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mScale.z = 1.0f;

    mPosition.x = 0.0f;
    mPosition.y = 0.0f;
    mPosition.z = 0.0f;

    nw4r::math::MTX34Identity(&mTransform);

    mHandle = cInvalidHandle;
}
