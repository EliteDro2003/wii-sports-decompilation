#include <nw4r/ef.h>
#include <nw4r/math.h>
#include <nw4r/ut.h>

#include <cmath>
#include <cstring>

namespace nw4r {
namespace ef {

math::MTX34 ParticleManager::smDrawMtxPMtoEM;
math::MTX34 ParticleManager::smMtxInv;

s32 ParticleManager::smMtxInvId = 0;

ParticleManager::ParticleManager()
    : mActivityList(offsetof(Particle, mActivityLink)) {}

void ParticleManager::SendClosing() {
    mManagerEM->Closing(this);
}

void ParticleManager::DestroyFunc() {}

bool ParticleManager::Closing(Particle* pParticle) {
    pParticle->mParticleManager->UnRef();

    mActivityList.ToClosing(pParticle);
    pParticle->mLifeStatus = NW4R_EF_LS_CLOSING;

    return true;
}

int ParticleManager::RetireParticle(Particle* pParticle) {
    if (pParticle->mLifeStatus != NW4R_EF_LS_ACTIVE) {
        return 0;
    }

    mActivityList.ToWait(pParticle);
    pParticle->Destroy();
    return 1;
}

int ParticleManager::RetireParticleAll() {
    int num = 0;

    Particle* pIt;
    Particle* pNext;

    for (pIt = static_cast<Particle*>(mActivityList.mActiveList.headObject);
         pIt != NULL; pIt = pNext) {

        pNext = static_cast<Particle*>(
            NW4R_UT_LIST_GET_LINK(mActivityList.mActiveList, pIt)->nextObject);

        if (pIt->mLifeStatus == NW4R_EF_LS_ACTIVE) {
            num += RetireParticle(pIt);
        }
    }

    return num;
}

bool ParticleManager::Initialize(Emitter* pParent, EmitterResource* pResource) {
    ReferencedObject::Initialize();

    mActivityList.Initialize();

    mModifier.mScale.x = 1.0f;
    mModifier.mScale.y = 1.0f;

    mModifier.mRotate.x = 0.0f;
    mModifier.mRotate.y = 0.0f;
    mModifier.mRotate.z = 0.0f;

    mManagerEM = pParent;
    pParent->Ref();

    mResource = pResource;
    mFlag = 0;
    SetMtxDirty();

    EmitterDesc* pDesc = mResource->GetEmitterDesc();

    mDrawStrategy =
        mManagerEM->mManagerEF->mManagerES->mDrawStrategyBuilder->Create(
            pDesc->drawSetting.ptcltype);

    mLastCalced = NULL;

    Modifier_SetSimpleLightParameter(pDesc->drawSetting);

    return true;
}

ParticleManager::~ParticleManager() {}

Particle*
ParticleManager::CreateParticle(u16 life, math::VEC3 pos, math::VEC3 vel,
                                const math::MTX34* pSpace, f32 momentum,
                                const EmitterInheritSetting* pSetting,
                                Particle* pReferencePtcl, u16 calcRemain) {

    Particle* pParticle =
        mManagerEM->mManagerEF->mManagerES->GetMemoryManager()->AllocParticle();

    if (pParticle == NULL) {
        return NULL;
    }

    if (!pParticle->Initialize(life, pos, vel, this, pSpace, momentum, pSetting,
                               pReferencePtcl)) {
        return NULL;
    }

    pParticle->mCalcRemain += calcRemain;
    mActivityList.ToActive(pParticle);
    pParticle->mLifeStatus = NW4R_EF_LS_ACTIVE;

    return pParticle;
}

// The helpers below and all names in the field code are guesses

template <typename T> inline const T* GetField(const AnimCurveHeader* pHeader) {
    return reinterpret_cast<const T*>(
        reinterpret_cast<const u8*>(pHeader) + sizeof(AnimCurveHeader) +
        pHeader->keyTable + pHeader->rangeTable + pHeader->randomTable +
        pHeader->nameTable);
}

static inline u32 CalcFieldSeed(u16 seed, u16 curveSeed, u16 tick) {
    union {
        u32 value;
        u8 bytes[4];
    } mix;

    mix.value = seed * 0x3F81F635 + curveSeed * 0x30A74193 + tick * 0x371097E7 + 0x4BF53;

    mix.bytes[2] ^= mix.bytes[3];
    mix.bytes[1] ^= mix.bytes[2];
    mix.bytes[0] ^= mix.bytes[1];

    return mix.value;
}

static inline u32 NextRandom(u32 random) {
    return random * 0x343FD + 0x269EC3;
}

// Macros, because MWCC orders the factors of a product differently when the value
// comes from an inline function

// From -1 to 1
#define RANDOM_TO_SIGNED(random) (static_cast<s16>((random) >> 16) / 32768.0f)

// From 0 to 1
#define RANDOM_TO_UNSIGNED(random) (((random) >> 16) / 65535.0f)

void ParticleManager::Calc() {
    Particle* pFirst = static_cast<Particle*>(
        ut::List_GetNext(&mActivityList.mActiveList, mLastCalced));

    if (pFirst == NULL) {
        return;
    }

    Particle* pIt = pFirst;

    if (mManagerEM->mManagerEF->mCallBack.mPrevPtclCalc != NULL) {
        mManagerEM->mManagerEF->mCallBack.mPrevPtclCalc(
            this, &mActivityList.mActiveList, pFirst);
    }

    math::MTX34 mtxLocToGlb;
    CalcGlobalMtx(&mtxLocToGlb);

    math::MTX34 mtxGlbToLoc;
    math::MTX34Inv(&mtxGlbToLoc, &mtxLocToGlb);

    math::MTX34 mtxEmToGlb;
    mManagerEM->CalcGlobalMtx(&mtxEmToGlb);

    math::MTX34 mtxEmToLoc;
    math::MTX34Mult(&mtxEmToLoc, &mtxGlbToLoc, &mtxEmToGlb);

    math::MTX34 mtxLocToEm;
    math::MTX34Inv(&mtxLocToEm, &mtxEmToLoc);

    math::MTX34 mtxGlbToLocNoTrans = mtxGlbToLoc;
    mtxGlbToLocNoTrans._03 = 0.0f;
    mtxGlbToLocNoTrans._13 = 0.0f;
    mtxGlbToLocNoTrans._23 = 0.0f;

    math::MTX34 mtxLocToEmNoTrans = mtxLocToEm;
    mtxLocToEmNoTrans._03 = 0.0f;
    mtxLocToEmNoTrans._13 = 0.0f;
    mtxLocToEmNoTrans._23 = 0.0f;

    math::MTX34 mtxEmToLocNoTrans = mtxEmToLoc;
    mtxEmToLocNoTrans._03 = 0.0f;
    mtxEmToLocNoTrans._13 = 0.0f;
    mtxEmToLocNoTrans._23 = 0.0f;

    Particle* pNext;

    for (; pIt != NULL; pIt = pNext) {
        pNext = static_cast<Particle*>(
            NW4R_UT_LIST_GET_LINK(mActivityList.mActiveList, pIt)->nextObject);

        if (pIt->mLifeStatus != NW4R_EF_LS_ACTIVE) {
            continue;
        }

        if (pIt->mEvalStatus != NW4R_EF_ES_WAIT) {
            continue;
        }

        pIt->mEvalStatus = NW4R_EF_ES_DONE;

        if (pIt->mCalcRemain != 0) {
            mManagerEM->mManagerEF->SetFlagExistCalcRemain(true);
        }

        math::VEC3 prevPos = pIt->mParameter.mPosition;
        math::VEC3 prevVel = pIt->mParameter.mVelocity;

        math::VEC3 prevDir;
        pIt->GetMoveDir(&prevDir);

        pIt->mParameter.mPrevPosition = pIt->mParameter.mPosition;

        if (pIt->mLife <= pIt->mTick) {
            RetireParticle(pIt);
            continue;
        }

        math::VEC3 addVel(0.0f, 0.0f, 0.0f);
        math::VEC3 addPos(0.0f, 0.0f, 0.0f);

        bool findEmitterTiming = false;

        for (u16 i = pIt->mTick == 0 ? 0 : mResource->NumPtclInitTrack();
             i < mResource->NumPtclTrack(); i++) {

            u8* pPtclTrack = mResource->GetPtclTrack(i);

#define pTrackAsHeader reinterpret_cast<AnimCurveHeader*>(pPtclTrack)

            if (pTrackAsHeader->processFlag & AnimCurveHeader::PROC_FLAG_STOP) {
                continue;
            }

            if (pIt->mTick != 0 && pTrackAsHeader->frameLength <= 1 &&
                pTrackAsHeader->kindType < AC_TARGET_TEXTUREINDTRANSLATE + 1) {
                continue;
            }

            u32 tick;
            u32 life;
            u16 seed;

            if (pTrackAsHeader->processFlag &
                AnimCurveHeader::PROC_FLAG_TIMING) {

                findEmitterTiming = true;

                tick = pIt->mParticleManager->mManagerEM->mTick;

                if (pIt->mParticleManager->mManagerEM->mParameter.mComFlags &
                    EmitterDesc::CMN_FLAG_MAX_LIFE) {
                    life = 0xFFFFFFFF;
                } else {
                    life =
                        pIt->mParticleManager->mManagerEM->mParameter.mEmitSpan;
                }

                seed = pIt->mParticleManager->mManagerEM->mRandSeed;
            } else {
                tick = pIt->mTick;
                life = pIt->mLife;
                seed = pIt->mRandSeed;
            }

            if (pTrackAsHeader->magic != NW4R_EF_MAGIC_ANIMCURVE) {
                continue;
            }

            // Load curveFlag and kindEnable
            u16 ctrl = *reinterpret_cast<u16*>(&pTrackAsHeader->curveFlag);
            u8 kind = pTrackAsHeader->kindType;

            switch (ctrl >> 8) {
            case AC_TYPE_PARTICLE_U8: {
                u8* pTarget;

                switch (kind) {
                case AC_TARGET_ALPHA0PRI: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_0][COLOR_IDX_PRI].a;
                    break;
                }
                case AC_TARGET_ALPHA0SEC: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_0][COLOR_IDX_SEC].a;
                    break;
                }
                case AC_TARGET_ALPHA1PRI: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_1][COLOR_IDX_PRI].a;
                    break;
                }
                case AC_TARGET_ALPHA1SEC: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_1][COLOR_IDX_SEC].a;
                    break;
                }

                case AC_TARGET_ACMPREF0: {
                    pTarget = &pIt->mParameter.mACmpRef0;
                    break;
                }
                case AC_TARGET_ACMPREF1: {
                    pTarget = &pIt->mParameter.mACmpRef1;
                    break;
                }

                case AC_TARGET_COLOR0PRI: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_0][COLOR_IDX_PRI].r;
                    break;
                }
                case AC_TARGET_COLOR0SEC: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_0][COLOR_IDX_SEC].r;
                    break;
                }
                case AC_TARGET_COLOR1PRI: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_1][COLOR_IDX_PRI].r;
                    break;
                }
                case AC_TARGET_COLOR1SEC: {
                    pTarget =
                        &pIt->mParameter.mColor[COLOR_LAYER_1][COLOR_IDX_SEC].r;
                    break;
                }

                default: {
                    continue;
                }
                }

                AnimCurveExecuteU8(pPtclTrack, pTarget, tick, seed, life);
                break;
            }

            case AC_TYPE_PARTICLE_F32: {
                f32* pTarget;

                switch (kind) {
                case AC_TARGET_SIZE: {
                    pTarget = reinterpret_cast<f32*>(&pIt->mParameter.mSize);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_SCALE: {
                    pTarget = reinterpret_cast<f32*>(&pIt->mParameter.mScale);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTURE1SCALE: {
                    pTarget = reinterpret_cast<f32*>(
                        &pIt->mParameter.mTextureScale[TEX_LAYER_1]);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTURE2SCALE: {
                    pTarget = reinterpret_cast<f32*>(
                        &pIt->mParameter.mTextureScale[TEX_LAYER_2]);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTUREINDSCALE: {
                    pTarget = reinterpret_cast<f32*>(
                        &pIt->mParameter.mTextureScale[TEX_LAYER_IND]);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTURE1TRANSLATE: {
                    pTarget = reinterpret_cast<f32*>(
                        &pIt->mParameter.mTextureTranslate[TEX_LAYER_1]);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTURE2TRANSLATE: {
                    pTarget = reinterpret_cast<f32*>(
                        &pIt->mParameter.mTextureTranslate[TEX_LAYER_2]);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTUREINDTRANSLATE: {
                    pTarget = reinterpret_cast<f32*>(
                        &pIt->mParameter.mTextureTranslate[TEX_LAYER_IND]);
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTURE1ROTATE: {
                    pTarget = &pIt->mParameter.mTextureRotate[TEX_LAYER_1];
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTURE2ROTATE: {
                    pTarget = &pIt->mParameter.mTextureRotate[TEX_LAYER_2];
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_TEXTUREINDROTATE: {
                    pTarget = &pIt->mParameter.mTextureRotate[TEX_LAYER_IND];
                    AnimCurveExecuteF32(pPtclTrack, pTarget, tick, seed, life);
                    break;
                }

                case AC_TARGET_FIELD_SPEED: {
                    f32 speed;
                    AnimCurveExecuteF32(pPtclTrack, &speed, tick, seed, life);

                    math::VEC3 affect;
                    math::VEC3Scale(&affect, &prevVel, speed - 1.0f);
                    addVel += affect;
                    break;
                }

                case AC_TARGET_FIELD_GRAVITY: {
                    const FieldGravity* pField =
                        GetField<FieldGravity>(pTrackAsHeader);

                    f32 power = pField->power;
                    AnimCurveExecuteF32(pPtclTrack, &power, tick, seed, life);

                    math::VEC3 affect;
                    affect.x = pField->dir.x * power;
                    affect.y = pField->dir.y * power;
                    affect.z = pField->dir.z * power;

                    if (pField->local) {
                        math::VEC3TransformCoord(&affect, &mtxEmToLocNoTrans,
                                                 &affect);
                    } else {
                        math::VEC3TransformCoord(&affect, &mtxGlbToLocNoTrans,
                                                 &affect);
                    }

                    switch (pField->output) {
                    case FIELD_OUTPUT_VELOCITY: {
                        addVel += affect;
                        break;
                    }

                    case FIELD_OUTPUT_POSITION: {
                        addPos += affect;
                        break;
                    }
                    }
                    break;
                }

                case AC_TARGET_FIELD_RANDOM: {
                    const FieldRandom* pField =
                        GetField<FieldRandom>(pTrackAsHeader);

                    u32 random =
                        CalcFieldSeed(seed, pTrackAsHeader->randomSeed, tick);

                    if (!(pTrackAsHeader->processFlag &
                          AnimCurveHeader::PROC_FLAG_TIMING)) {
                        if (tick == 0) {
                            break;
                        }

                        if (tick % (pField->interval + 1) != 0) {
                            break;
                        }
                    } else {
                        if (pIt->mTick != 0 &&
                            tick % (pField->interval + 1) != 0) {
                            break;
                        }
                    }

                    f32 power = pField->power;
                    AnimCurveExecuteF32(pPtclTrack, &power, tick, seed, life);

                    math::VEC3 affect;

                    if (pField->flags & FieldRandom::FLAG_BOX) {
                        affect.x = RANDOM_TO_SIGNED(random) * power;
                        random = NextRandom(random);
                        affect.y = RANDOM_TO_SIGNED(random) * power;
                        random = NextRandom(random);
                        affect.z = RANDOM_TO_SIGNED(random) * power;
                    } else {
                        math::VEC3 dir;

                        if (pIt->mTick == 0) {
                            dir.x = prevVel.x;
                            dir.y = prevVel.y;
                            dir.z = prevVel.z;
                        } else {
                            dir.x = prevDir.x;
                            dir.y = prevDir.y;
                            dir.z = prevDir.z;
                        }

                        math::VEC3TransformCoord(&dir, &mtxLocToEmNoTrans,
                                                 &dir);

                        if (math::VEC3LenSq(&dir) < NW4R_MATH_FLT_MIN) {
                            dir.y = 1.0f;
                        } else {
                            math::VEC3Normalize(&dir, &dir);
                        }

                        math::MTX34 mtxDir;
                        GetDirMtxY(&mtxDir, dir);

                        if (0.0f != pField->spread) {
                            f32 phi = RANDOM_TO_UNSIGNED(random) * pField->spread;
                            random = NextRandom(random);
                            f32 theta =
                                2.0f * (NW4R_MATH_PI * RANDOM_TO_UNSIGNED(random));

                            affect.x = std::sinf(phi) * std::sinf(theta);
                            affect.y = std::cosf(phi);
                            affect.z = std::sinf(phi) * std::cosf(theta);

                            random = NextRandom(random);
                            affect *= RANDOM_TO_UNSIGNED(random) * power;

                            math::VEC3TransformCoord(&affect, &mtxDir,
                                                     &affect);
                        } else {
                            affect.x = 0.0f;
                            affect.y = RANDOM_TO_SIGNED(random) * power;
                            affect.z = 0.0f;

                            math::VEC3TransformCoord(&affect, &mtxDir,
                                                     &affect);
                        }
                    }

                    math::VEC3TransformCoord(&affect, &mtxEmToLocNoTrans,
                                             &affect);

                    switch (pField->output) {
                    case FIELD_OUTPUT_VELOCITY: {
                        addVel += affect;
                        break;
                    }

                    case FIELD_OUTPUT_POSITION: {
                        addPos += affect;
                        break;
                    }
                    }
                    break;
                }

                case AC_TARGET_FIELD_SPIN: {
                    FieldSpin spin =
                        *GetField<FieldSpin>(pTrackAsHeader);
                    AnimCurveExecuteF32(pPtclTrack, &spin.speed, tick, seed,
                                        life);

                    math::VEC3 axis;
                    Rotation2VecY(spin.rotate, &axis);

                    math::MTX34 mtxSpin;
                    math::MTX34RotAxisRad(&mtxSpin, &axis, spin.speed);

                    math::VEC3 pos;
                    if (spin.local) {
                        math::VEC3TransformCoord(&pos, &mtxLocToEm, &prevPos);
                    } else {
                        math::VEC3TransformCoord(&pos, &mtxLocToGlb, &prevPos);

                        math::VEC3 origin(0.0f, 0.0f, 0.0f);
                        math::VEC3TransformCoord(&origin, &mtxEmToGlb, &origin);
                        math::VEC3Sub(&pos, &pos, &origin);
                    }

                    math::VEC3 affect;
                    math::VEC3TransformCoord(&affect, &mtxSpin, &pos);
                    math::VEC3Sub(&affect, &affect, &pos);

                    if (spin.local) {
                        math::VEC3TransformCoord(&affect, &mtxEmToLocNoTrans,
                                                 &affect);
                    } else {
                        math::VEC3TransformCoord(&affect, &mtxGlbToLocNoTrans,
                                                 &affect);
                    }

                    switch (spin.output) {
                    case FIELD_OUTPUT_VELOCITY: {
                        addVel += affect;
                        break;
                    }

                    case FIELD_OUTPUT_POSITION: {
                        addPos += affect;
                        break;
                    }
                    }
                    break;
                }

                case AC_TARGET_FIELD_MAGNET: {
                    FieldMagnet magnet =
                        *GetField<FieldMagnet>(pTrackAsHeader);
                    AnimCurveExecuteF32(pPtclTrack, &magnet.power, tick, seed,
                                        life);

                    math::VEC3 pos;
                    if (magnet.local) {
                        math::VEC3TransformCoord(&pos, &mtxLocToEm, &prevPos);
                    } else {
                        math::VEC3TransformCoord(&pos, &mtxLocToGlb, &prevPos);

                        math::VEC3 origin(0.0f, 0.0f, 0.0f);
                        math::VEC3TransformCoord(&origin, &mtxEmToGlb, &origin);
                        math::VEC3Sub(&pos, &pos, &origin);
                    }

                    math::VEC3 affect;
                    math::VEC3Sub(&affect, &magnet.pos, &pos);

                    if (0.0f != affect.x || 0.0f != affect.y ||
                        0.0f != affect.z) {
                        math::VEC3Normalize(&affect, &affect);
                    }

                    math::VEC3Scale(&affect, &affect, magnet.power);

                    if (magnet.local) {
                        math::VEC3TransformCoord(&affect, &mtxEmToLocNoTrans,
                                                 &affect);
                    } else {
                        math::VEC3TransformCoord(&affect, &mtxGlbToLocNoTrans,
                                                 &affect);
                    }

                    switch (magnet.output) {
                    case FIELD_OUTPUT_VELOCITY: {
                        addVel += affect;
                        break;
                    }

                    case FIELD_OUTPUT_POSITION: {
                        addPos += affect;
                        break;
                    }
                    }
                    break;
                }

                case AC_TARGET_FIELD_NEWTON: {
                    FieldNewton newton =
                        *GetField<FieldNewton>(pTrackAsHeader);
                    AnimCurveExecuteF32(pPtclTrack, &newton.power, tick, seed,
                                        life);

                    math::VEC3 pos;
                    if (newton.local) {
                        math::VEC3TransformCoord(&pos, &mtxLocToEm, &prevPos);
                    } else {
                        math::VEC3TransformCoord(&pos, &mtxLocToGlb, &prevPos);

                        math::VEC3 origin(0.0f, 0.0f, 0.0f);
                        math::VEC3TransformCoord(&origin, &mtxEmToGlb, &origin);
                        math::VEC3Sub(&pos, &pos, &origin);
                    }

                    math::VEC3 affect;
                    math::VEC3Sub(&affect, &newton.pos, &pos);

                    f32 lenSq = math::VEC3LenSq(&affect);

                    if (0.0f != affect.x || 0.0f != affect.y ||
                        0.0f != affect.z) {
                        math::VEC3Normalize(&affect, &affect);
                    }

                    math::VEC3Scale(&affect, &affect, newton.power);

                    f32 distSq = newton.distance * newton.distance;
                    if (lenSq > distSq) {
                        math::VEC3Scale(&affect, &affect, distSq / lenSq);
                    }

                    if (newton.local) {
                        math::VEC3TransformCoord(&affect, &mtxEmToLocNoTrans,
                                                 &affect);
                    } else {
                        math::VEC3TransformCoord(&affect, &mtxGlbToLocNoTrans,
                                                 &affect);
                    }

                    switch (newton.output) {
                    case FIELD_OUTPUT_VELOCITY: {
                        addVel += affect;
                        break;
                    }

                    case FIELD_OUTPUT_POSITION: {
                        addPos += affect;
                        break;
                    }
                    }
                    break;
                }

                case AC_TARGET_FIELD_VORTEX: {
                    FieldVortex vortex =
                        *GetField<FieldVortex>(pTrackAsHeader);
                    AnimCurveExecuteF32(pPtclTrack, &vortex.innerSpeed, tick, seed,
                                        life);

                    math::VEC3 axis;
                    Rotation2VecY(vortex.rotate, &axis);

                    math::VEC3 pos;
                    if (vortex.local) {
                        math::VEC3TransformCoord(&pos, &mtxLocToEm, &prevPos);
                    } else {
                        math::VEC3TransformCoord(&pos, &mtxLocToGlb, &prevPos);

                        math::VEC3 origin(0.0f, 0.0f, 0.0f);
                        math::VEC3TransformCoord(&origin, &mtxEmToGlb, &origin);
                        math::VEC3Sub(&pos, &pos, &origin);
                    }

                    math::VEC3 radius;
                    math::VEC3Scale(&radius, &axis,
                                    math::VEC3Dot(&axis, &pos));
                    math::VEC3Sub(&radius, &pos, &radius);

                    f32 lenSq = math::VEC3LenSq(&radius);
                    f32 speed = 0.0f;
                    vortex.distance *= vortex.distance;

                    if (0.0f == lenSq) {
                        break;
                    }

                    if (lenSq >= vortex.distance) {
                        speed = vortex.outerSpeed;
                    } else {
                        f32 rate = lenSq / vortex.distance;
                        speed = (1.0f - rate) * vortex.innerSpeed +
                                rate * vortex.outerSpeed;
                    }

                    math::VEC3Normalize(&radius, &radius);

                    math::VEC3 affect;
                    math::VEC3Cross(&affect, &radius, &axis);
                    math::VEC3Scale(&affect, &affect, speed);

                    if (vortex.local) {
                        math::VEC3TransformCoord(&affect, &mtxEmToLocNoTrans,
                                                 &affect);
                    } else {
                        math::VEC3TransformCoord(&affect, &mtxGlbToLocNoTrans,
                                                 &affect);
                    }

                    switch (vortex.output) {
                    case FIELD_OUTPUT_VELOCITY: {
                        addVel += affect;
                        break;
                    }

                    case FIELD_OUTPUT_POSITION: {
                        addPos += affect;
                        break;
                    }
                    }
                    break;
                }
                }
                break;
            }

            case AC_TYPE_PARTICLE_ROTATE: {
                switch (kind) {
                case AC_TARGET_ROTATE: {
                    f32* pTarget =
                        reinterpret_cast<f32*>(&pIt->mParameter.mRotate);
                    AnimCurveExecuteRotate(pPtclTrack, pTarget, tick, seed,
                                           life);
                    break;
                }
                }
                break;
            }

            case AC_TYPE_PARTICLE_TEXTURE: {
                AnimCurveExecuteTexture(pPtclTrack, pIt, tick, seed, life);
                break;
            }

            case AC_TYPE_CHILD: {
                AnimCurveExecuteChild(pPtclTrack, pIt, tick, seed, life);
                break;
            }

            default: {
                break;
            }
            }

#undef pTrackAsHeader
        }

        pIt->mTick++;

        pIt->mParameter.mVelocity += addVel;

        pIt->mParameter.mPosition.x += addPos.x * pIt->mParameter.mMomentum;
        pIt->mParameter.mPosition.y += addPos.y * pIt->mParameter.mMomentum;
        pIt->mParameter.mPosition.z += addPos.z * pIt->mParameter.mMomentum;

        pIt->mParameter.mPosition.x +=
            pIt->mParameter.mVelocity.x * pIt->mParameter.mMomentum;
        pIt->mParameter.mPosition.y +=
            pIt->mParameter.mVelocity.y * pIt->mParameter.mMomentum;
        pIt->mParameter.mPosition.z +=
            pIt->mParameter.mVelocity.z * pIt->mParameter.mMomentum;
    }

    mLastCalced =
        static_cast<Particle*>(ut::List_GetLast(&mActivityList.mActiveList));

    if (mManagerEM->mManagerEF->mCallBack.mPostPtclCalc != NULL) {
        mManagerEM->mManagerEF->mCallBack.mPostPtclCalc(
            this, &mActivityList.mActiveList, pFirst);
    }
}

void ParticleManager::Draw(const DrawInfo& rInfo) {
    const EmitterDesc* pDesc = mResource->GetEmitterDesc();

    if ((pDesc->drawSetting.mFlags & EmitterDrawSetting::FLAG_HIDDEN) ||
        (mManagerEM->mParameter.mComFlags &
         EmitterDesc::CMN_FLAG_DISABLE_DRAW)) {
        return;
    }

    mDrawStrategy->Draw(rInfo, this);
}

math::MTX34* ParticleManager::CalcGlobalMtx(math::MTX34* pResult) {
    if (mMtxDirty) {
        math::MTX34 orig;
        mManagerEM->CalcGlobalMtx(&orig);

        mManagerEM->RestructMatrix(&mMtx, &orig, mFlag & FLAG_MTX_INHERIT_SCALE,
                                   mFlag & FLAG_MTX_INHERIT_ROT,
                                   mInheritTranslate);

        mMtxDirty = false;
    }

    *pResult = mMtx;
    return pResult;
}

void ParticleManager::BeginCalc(bool onlyIfRemain) {
    mLastCalced = NULL;

    Particle* pIt =
        static_cast<Particle*>(mActivityList.mActiveList.headObject);

    // clang-format off
    for (; pIt != NULL; pIt = static_cast<Particle*>(
            NW4R_UT_LIST_GET_LINK(mActivityList.mActiveList, pIt)->nextObject))
    // clang-format on
    {
        if (!onlyIfRemain || pIt->mCalcRemain != 0) {
            if (pIt->mCalcRemain != 0) {
                pIt->mCalcRemain--;
            }

            if (pIt->GetLifeStatus() == NW4R_EF_LS_ACTIVE &&
                pIt->mEvalStatus == NW4R_EF_ES_DONE) {

                pIt->mEvalStatus = NW4R_EF_ES_WAIT;
            }
        }
    }
}

void ParticleManager::EndCalc() {
    Particle* pIt =
        static_cast<Particle*>(mActivityList.mActiveList.headObject);

    // clang-format off
    for (; pIt != NULL; pIt = static_cast<Particle*>(
            NW4R_UT_LIST_GET_LINK(mActivityList.mActiveList, pIt)->nextObject))
    // clang-format on
    {
        if (pIt->GetLifeStatus() == NW4R_EF_LS_ACTIVE &&
            pIt->mEvalStatus == NW4R_EF_ES_SKIP) {

            pIt->mEvalStatus = NW4R_EF_ES_DONE;
        }
    }
}

void ParticleManager::BeginDraw() {
    math::MTX34 emMtx;
    math::MTX34 pmMtx;

    mManagerEM->CalcGlobalMtx(&emMtx);
    CalcGlobalMtx(&pmMtx);

    math::MTX34Inv(&emMtx, &emMtx);
    math::MTX34Mult(&smDrawMtxPMtoEM, &emMtx, &pmMtx);
}

const math::MTX34* ParticleManager::Draw_GetMtxPMtoEM() const {
    return &smDrawMtxPMtoEM;
}

void ParticleManager::EndDraw() {}

void ParticleManager::Draw_ModifyColor(Particle* pParticle, GXColor* pColorPri,
                                       GXColor* pColorSec) {
    switch (mModifier.mLight.mType) {
    case ParticleModifier::SIMPLELIGHT_AMBIENT: {
        pColorPri->r = (pColorPri->r * mModifier.mLight.mAmbient.r + 128) >> 8;
        pColorPri->g = (pColorPri->g * mModifier.mLight.mAmbient.g + 128) >> 8;
        pColorPri->b = (pColorPri->b * mModifier.mLight.mAmbient.b + 128) >> 8;
        pColorPri->a = (pColorPri->a * mModifier.mLight.mAmbient.a + 128) >> 8;

        pColorSec->r = (pColorSec->r * mModifier.mLight.mAmbient.r + 128) >> 8;
        pColorSec->g = (pColorSec->g * mModifier.mLight.mAmbient.g + 128) >> 8;
        pColorSec->b = (pColorSec->b * mModifier.mLight.mAmbient.b + 128) >> 8;
        pColorSec->a = (pColorSec->a * mModifier.mLight.mAmbient.a + 128) >> 8;
        break;
    }

    case ParticleModifier::SIMPLELIGHT_DIFFUSE: {
        if (mModifier.mLight.mRadius < NW4R_MATH_FLT_EPSILON) {
            // clang-format off
            pColorPri->r = (pColorPri->r * mModifier.mLight.mAmbient.r + 128) >> 8;
            pColorPri->g = (pColorPri->g * mModifier.mLight.mAmbient.g + 128) >> 8;
            pColorPri->b = (pColorPri->b * mModifier.mLight.mAmbient.b + 128) >> 8;
            pColorPri->a = (pColorPri->a * mModifier.mLight.mAmbient.a + 128) >> 8;

            pColorSec->r = (pColorSec->r * mModifier.mLight.mAmbient.r + 128) >> 8;
            pColorSec->g = (pColorSec->g * mModifier.mLight.mAmbient.g + 128) >> 8;
            pColorSec->b = (pColorSec->b * mModifier.mLight.mAmbient.b + 128) >> 8;
            pColorSec->a = (pColorSec->a * mModifier.mLight.mAmbient.a + 128) >> 8;
            // clang-format on
        } else {
            const math::MTX34* pMtxPMtoEM = Draw_GetMtxPMtoEM();

            math::VEC3 pos;
            math::VEC3Transform(&pos, pMtxPMtoEM,
                                &pParticle->mParameter.mPosition);

            math::VEC3Sub(&pos, &pos, &mModifier.mLight.mPosition);
            f32 dist = math::VEC3Len(&pos);

            if (dist > mModifier.mLight.mRadius) {
                // clang-format off
                pColorPri->r = (pColorPri->r * mModifier.mLight.mAmbient.r + 128) >> 8;
                pColorPri->g = (pColorPri->g * mModifier.mLight.mAmbient.g + 128) >> 8;
                pColorPri->b = (pColorPri->b * mModifier.mLight.mAmbient.b + 128) >> 8;
                pColorPri->a = (pColorPri->a * mModifier.mLight.mAmbient.a + 128) >> 8;

                pColorSec->r = (pColorSec->r * mModifier.mLight.mAmbient.r + 128) >> 8;
                pColorSec->g = (pColorSec->g * mModifier.mLight.mAmbient.g + 128) >> 8;
                pColorSec->b = (pColorSec->b * mModifier.mLight.mAmbient.b + 128) >> 8;
                pColorSec->a = (pColorSec->a * mModifier.mLight.mAmbient.a + 128) >> 8;
                // clang-format on
            } else {
                s32 attn = (256 * dist) / mModifier.mLight.mRadius;

                u16 lr = mModifier.mLight.mDiffuse.r * 256 +
                         attn * (mModifier.mLight.mAmbient.r -
                                 mModifier.mLight.mDiffuse.r);

                u16 lg = mModifier.mLight.mDiffuse.g * 256 +
                         attn * (mModifier.mLight.mAmbient.g -
                                 mModifier.mLight.mDiffuse.g);

                u16 lb = mModifier.mLight.mDiffuse.b * 256 +
                         attn * (mModifier.mLight.mAmbient.b -
                                 mModifier.mLight.mDiffuse.b);

                u16 la = mModifier.mLight.mDiffuse.a * 256 +
                         attn * (mModifier.mLight.mAmbient.a -
                                 mModifier.mLight.mDiffuse.a);

                pColorPri->r = (pColorPri->r * lr + 128) >> 16;
                pColorPri->g = (pColorPri->g * lg + 128) >> 16;
                pColorPri->b = (pColorPri->b * lb + 128) >> 16;
                pColorPri->a = (pColorPri->a * la + 128) >> 16;

                pColorSec->r = (pColorSec->r * lr + 128) >> 16;
                pColorSec->g = (pColorSec->g * lg + 128) >> 16;
                pColorSec->b = (pColorSec->b * lb + 128) >> 16;
                pColorSec->a = (pColorSec->a * la + 128) >> 16;
            }
        }
        break;
    }

    default: {
        break;
    }
    }
}

} // namespace ef
} // namespace nw4r
