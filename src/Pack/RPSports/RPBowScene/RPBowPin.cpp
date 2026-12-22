#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>

#include <Pack/RPKernel/RPSysEffectBase.h>

#include <egg/gfxe/eggDrawGX.h>

#include <nw4r/math.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. These functions belong to
// PinPhysicsBody. Names are guesses.

extern "C" void fn_80328D98(PhysicsBody* pBody);

// The pin's run-time state. RPBowPhysics.h still gives most of these fields
// placeholder types.
struct PinRunState {
    s32 field_0x264; // at 0x264
    u8 flag_0x268;   // at 0x268
    u8 flag_0x269;   // at 0x269
    u8 flag_0x26A;   // at 0x26A
    s32 field_0x26C; // at 0x26C
    s32 field_0x270; // at 0x270
    s32 field_0x274; // at 0x274
    s32 field_0x278; // at 0x278
    u8 _27C[0x2B0 - 0x27C];
    s32 field_0x2B0; // at 0x2B0
};

// The sound object's virtual functions by slot. TRPSndObject puts
// set3DPosition one slot too low, so the position call goes through this.
struct RPBowSoundBase {
    u8 _00[0x78];
};

struct RPBowSoundView : public RPBowSoundBase {
    virtual void VF_0x08();
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void Set3DPosition(const nw4r::math::VEC3& rPos); // at 0x48
};

static inline PinRunState& GetRunState(PinPhysicsBody* pBody) {
    return *reinterpret_cast<PinRunState*>(&pBody->field_0x264);
}

static inline void CopyVec(nw4r::math::VEC3& rOut,
                           const nw4r::math::VEC3& rIn) {
    rOut.x = rIn.x;
    rOut.y = rIn.y;
    rOut.z = rIn.z;
}

static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(
        st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
        st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
        st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

extern "C" {

/**
 * @brief Loads the pin's sound object and tail effect
 */
void fn_8032A81C(PinPhysicsBody* pBody) {
    pBody->unkPtr_0x298 = new RPBowSoundObject();
    pBody->unkPtr_0x2A0 = new RPSysEffect("Bow_pinltail", 0, 0);
}

/**
 * @brief Sets up a pin's start position and parameters
 */
void fn_8032A7E4(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                 f32 param168, f32 param16C, void* p258, void* p260,
                 void* p254, f32 param294, void* p25C) {
    pBody->field_0xFC.x = pPos->x;
    pBody->field_0xFC.y = pPos->y;
    pBody->field_0xFC.z = pPos->z;
    pBody->field_0x168 = param168;
    pBody->field_0x16C = param16C;
    pBody->unkPtr_0x254 = p254;
    pBody->unkPtr_0x258 = p258;
    pBody->unkPtr_0x260 = p260;
    pBody->field_0x294 = param294;
    pBody->unkPtr_0x25C = p25C;
}

static inline void ResetRigid(PinPhysicsBody* pBody) {
    pBody->state.position = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.linearVelocity = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.basisX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.basisY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.basisZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.angularVelXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.angularVelYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.angularVelZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.minPositionDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.maxPositionDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.minVelocityDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.maxVelocityDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.minAngularDeltaXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.maxAngularDeltaXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.minAngularDeltaYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.maxAngularDeltaYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.minAngularDeltaZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.maxAngularDeltaZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pBody->state.previousPosition = pBody->state.position;
}

/**
 * @brief Puts the pin back at its start position and clears its state
 */
void fn_8032A404(PinPhysicsBody* pBody) {
    PinRunState& rRun = GetRunState(pBody);

    ResetRigid(pBody);
    std::memset(pBody->pinVecs, 0, sizeof(pBody->pinVecs));

    f32 y;
    f32 z;
    f32 x;
    x = pBody->field_0xFC.x;
    y = pBody->field_0xFC.y + pBody->field_0x16C;
    z = pBody->field_0xFC.z;
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    nw4r::math::MTX34 mtx(axisX.x, axisY.x, axisZ.x, x,
                          axisX.y, axisY.y, axisZ.y, y,
                          axisX.z, axisY.z, axisZ.z, z);

    pBody->state.position.x = x;
    pBody->state.position.z = z;
    pBody->state.position.y = y;
    pBody->state.basisX = axisX;
    pBody->state.basisY = axisY;
    pBody->state.basisZ = axisZ;
    pBody->restMtx = mtx;

    pBody->unkFlag_0x250 = false;
    rRun.field_0x264 = 0;
    rRun.flag_0x268 = 0;
    rRun.flag_0x269 = 0;
    rRun.field_0x26C = 0;
    rRun.field_0x270 = 0;
    rRun.field_0x274 = 0;
    rRun.field_0x278 = 0;
    rRun.flag_0x26A = 0;
    pBody->field_0x27C = 0.0f;
    pBody->field_0x280 = 0.0f;
    pBody->flag_0x290 = 0;
    pBody->mode_0x28C = 0;
    pBody->flag_0x29C = 0;
    pBody->unkCounter_0x2A4 = 0;
    pBody->isSettled = false;
    pBody->unkCounter_0x2AC = 0;
    rRun.field_0x2B0 = 0;
}

/**
 * @brief Gets one of the pin's stored vector pairs
 */
void fn_8032A3C0(PinPhysicsBody* pBody, int idx, nw4r::math::VEC3* pVec1,
                 f32* pValue, nw4r::math::VEC3* pVec2) {
    pVec1->x = pBody->pinVecs[idx].vec1.x;
    pVec1->y = pBody->pinVecs[idx].vec1.y;
    pVec1->z = pBody->pinVecs[idx].vec1.z;
    pVec2->x = pBody->pinVecs[idx].vec2.x;
    pVec2->y = pBody->pinVecs[idx].vec2.y;
    pVec2->z = pBody->pinVecs[idx].vec2.z;
    *pValue = pBody->pinVecs[idx].field_0x18;
}

static inline void LimitSpin(nw4r::math::VEC3& rSpin, f32 maxSq,
                             const f32& rMax) {
    if (rSpin.x * rSpin.x + rSpin.y * rSpin.y > maxSq) {
        nw4r::math::VEC3Normalize(&rSpin, &rSpin);
        rSpin *= rMax;
    }
}

/**
 * @brief Steps the pin and moves its eight collision spheres along with it
 */
void fn_8032A0BC(PinPhysicsBody* pBody, f32 step) {
    pBody->restMtx = GetBodyMtx(*pBody);
    fn_80328D98(pBody);

    f32 y = -pBody->field_0x16C + static_cast<f32*>(pBody->unkPtr_0x258)[0];

    for (int i = 0; i < 8; i++) {
        nw4r::math::VEC3 last = pBody->pinVecs[i].vec1;

        CopyVec(pBody->pinVecs[i].vec1,
                pBody->state.position + pBody->state.basisY * y);

        f32 from = static_cast<f32*>(pBody->unkPtr_0x258)[i];
        f32 to = static_cast<f32*>(pBody->unkPtr_0x25C)[i];
        pBody->pinVecs[i].field_0x18 = from + step * (to - from);

        CopyVec(pBody->pinVecs[i].vec2, pBody->pinVecs[i].vec1 - last);
        y += static_cast<f32*>(pBody->unkPtr_0x260)[i];
    }

    if (GetRunState(pBody).field_0x2B0 != 0) {
        GetRunState(pBody).field_0x2B0--;
        pBody->pinVecs[7].field_0x18 = 2.0f;
    }

    f32 maxSq = pBody->field_0x294 * pBody->field_0x294;
    LimitSpin(pBody->state.angularVelXY, maxSq, pBody->field_0x294);
    LimitSpin(pBody->state.angularVelYZ, maxSq, pBody->field_0x294);
    LimitSpin(pBody->state.angularVelZX, maxSq, pBody->field_0x294);

    if (pBody->unkCounter_0x2AC != 0) {
        pBody->unkCounter_0x2AC++;
    }
}

/**
 * @brief Moves the pin's sound object to the pin
 */
void fn_8032A0A0(PinPhysicsBody* pBody) {
    static_cast<RPBowSoundView*>(pBody->unkPtr_0x298)
        ->Set3DPosition(pBody->state.position);
}

/**
 * @brief Decides whether the pin has come to rest. A pin that fell off the
 * back of the deck counts as settled at once; otherwise it must stay still
 * for more than 20 frames.
 */
void fn_80329F18(PinPhysicsBody* pBody) {
    if (pBody->state.position.y < -0.2f && pBody->state.position.z < -193.1f) {
        pBody->isSettled = true;
        return;
    }

    f32 scale = 1.0f;
    if (pBody->state.basisY.y < 0.5f) {
        scale = 2.0f;
    }

    f32 maxMove;
    f32 maxSpin;
    if (pBody->unkFlag_0x250) {
        maxMove = 0.7f * (pBody->field_0x27C * scale);
        maxSpin = 0.7f * (pBody->field_0x280 * scale);
    } else {
        maxMove = 0.2f * pBody->field_0x284;
        maxSpin = 0.15f * pBody->field_0x288;
    }

    nw4r::math::VEC3 move = pBody->state.position - pBody->state.previousPosition;
    if (PSVECMag(move) > maxMove) {
        pBody->unkCounter_0x2A4 = 0;
        pBody->isSettled = false;
        return;
    }

    if (PSVECMag(pBody->state.angularVelXY) > maxSpin ||
        PSVECMag(pBody->state.angularVelYZ) > maxSpin ||
        PSVECMag(pBody->state.angularVelZX) > maxSpin) {
        pBody->unkCounter_0x2A4 = 0;
        pBody->isSettled = false;
        return;
    }

    if (++pBody->unkCounter_0x2A4 > 20 || pBody->unkFlag_0x250) {
        pBody->isSettled = true;
        return;
    }

    pBody->isSettled = false;
}

/**
 * @brief Stands the pin upright at its rest height
 */
void fn_80329E04(PinPhysicsBody* pBody) {
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);
    f32 y = pBody->field_0xFC.y + pBody->field_0x16C;
    f32 x = pBody->state.position.x;
    f32 z = pBody->state.position.z;
    nw4r::math::MTX34 mtx(axisX.x, axisY.x, axisZ.x, x,
                          axisX.y, axisY.y, axisZ.y, y,
                          axisX.z, axisY.z, axisZ.z, z);

    pBody->state.basisX = axisX;
    pBody->state.basisY = axisY;
    pBody->state.basisZ = axisZ;
    pBody->state.position.y = y;
    pBody->restMtx = mtx;
}

/**
 * @brief Draws the pin's debug view
 *
 * @param showSpheres Draw the collision spheres
 * @param showOutline Draw the pin's outline
 * @param showState Draw the hit and settled markers
 */
void fn_80329658(PinPhysicsBody* pBody, BOOL showSpheres, BOOL showOutline,
                 BOOL showState) {
    GXColor color;
    nw4r::math::VEC3 line[2];
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 bodyMtx = GetBodyMtx(*pBody);
    nw4r::math::MTX34 invMtx;
    nw4r::math::MTX34Inv(&invMtx, &bodyMtx);

    if (showState) {
        EGG::DrawGX::BeginDrawSphere();

        if (GetRunState(pBody).field_0x264 != 0) {
            color.r = 255; color.g = 255; color.b = 0; color.a = 96;

            nw4r::math::MTX34Identity(&mtx);
            nw4r::math::VEC3 scale(0.5f, 0.5f, 0.5f);
            nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
            nw4r::math::VEC3 pos =
                pBody->state.position +
                pBody->state.basisY *
                    (0.5f + (pBody->field_0x168 - pBody->field_0x16C)) +
                pBody->state.basisX * -0.5f;
            nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
            EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx, color);
        }

        if (pBody->isSettled) {
            color.r = 0; color.g = 0; color.b = 255; color.a = 96;

            nw4r::math::MTX34Identity(&mtx);
            nw4r::math::VEC3 scale(0.5f, 0.5f, 0.5f);
            nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
            nw4r::math::VEC3 pos =
                pBody->state.position +
                pBody->state.basisY *
                    (0.5f + (pBody->field_0x168 - pBody->field_0x16C)) +
                pBody->state.basisX * 0.5f;
            nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
            EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx, color);
        }
    }

    if (showSpheres) {
        EGG::DrawGX::BeginDrawSphere();

        for (int i = 0; i < 8; i++) {
            color.r = 0; color.g = 0; color.b = 255; color.a = 160;

            nw4r::math::VEC3 pos;
            nw4r::math::VEC3 move;
            f32 radius;
            fn_8032A3C0(pBody, i, &pos, &radius, &move);

            nw4r::math::MTX34Identity(&mtx);
            nw4r::math::VEC3 scale(radius, radius, radius);
            nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
            nw4r::math::VEC3 trans(pos.x, pos.y, pos.z);
            nw4r::math::MTX34Trans(&mtx, &trans, &mtx);
            EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx, color);
        }
    }

    if (showOutline) {
        EGG::DrawGX::BeginDrawSphere();

        for (int i = 0; i < 11; i++) {
            for (int j = 0; j < 16; j++) {
                color.r = 255; color.g = 255; color.b = 0; color.a = 255;

                f32 angle = 2.0f * (3.14159f * (j / 16.0f));

                nw4r::math::MTX34Identity(&mtx);
                nw4r::math::VEC3 scale(0.05f, 0.05f, 0.05f);
                nw4r::math::MTX34Scale(&mtx, &scale, &mtx);

                nw4r::math::VEC3 pos(
                    static_cast<f32*>(pBody->unkPtr_0x254)[i] * std::cosf(angle),
                    pBody->field_0x168 / 10.0f * i - pBody->field_0x16C,
                    static_cast<f32*>(pBody->unkPtr_0x254)[i] * std::sinf(angle));
                nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
                nw4r::math::MTX34Mult(&mtx, &bodyMtx, &mtx);

                EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_4X8, mtx, color);
            }
        }
    }

    if (showSpheres || showOutline) {
        CopyVec(line[0], -pBody->state.basisX * 1.6f + pBody->state.position);
        CopyVec(line[1], pBody->state.basisX * 1.6f + pBody->state.position);
        color.r = 255; color.g = 0; color.b = 0; color.a = 255;
        EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_OPA);
        EGG::DrawGX::DrawLine(line, 2, color, 8);

        CopyVec(line[0], -pBody->state.basisZ * 1.6f + pBody->state.position);
        CopyVec(line[1], pBody->state.basisZ * 1.6f + pBody->state.position);
        color.r = 0; color.g = 255; color.b = 0; color.a = 255;
        EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_OPA);
        EGG::DrawGX::DrawLine(line, 2, color, 8);
    }
}

} // extern "C"
