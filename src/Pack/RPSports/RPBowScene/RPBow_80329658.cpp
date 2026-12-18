#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. These functions belong to
// PinPhysicsBody. Names are guesses.
// TODO: fn_80329658, fn_8032A0A0 (virtual call
// through an object whose vtable is at offset 0x78), fn_8032A0BC,
// fn_8032A404, fn_8032A81C and the constructor fn_8032A9C8 are not
// decompiled.

extern "C" {

void fn_8032A9E4() {}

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

} // extern "C"

/**
 * @brief Decides whether the pin has come to rest. A pin that fell off the
 * back of the deck counts as settled at once; otherwise it must stay still
 * for more than 20 frames.
 */
extern "C" void fn_80329F18(PinPhysicsBody* pBody) {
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
