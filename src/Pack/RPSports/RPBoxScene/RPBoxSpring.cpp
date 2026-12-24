#include <Pack/RPSports/RPBoxScene/RPBoxSpring.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRigid.h>

/**
 * @brief Limits the turn of a matrix against another one
 * @details Splits the turn into the tilt of the Y axis and the twist around it,
 * and limits each of them. The position does not change.
 *
 * @param[in,out] pMtx Matrix
 * @param pBase Matrix to stay close to
 * @param maxTilt Most that the Y axis can tilt, as a sine (negative for no
 * limit)
 * @param maxTwist Most turn around the Y axis, in units of half a circle
 * (negative for no limit)
 */
void RPBoxMtxLimit(nw4r::math::MTX34* pMtx, const nw4r::math::MTX34* pBase,
                   f32 maxTilt, f32 maxTwist) {
    nw4r::math::MTX34 invBase;
    PSMTXInverse(*pBase, invBase);

    nw4r::math::VEC3 trans;
    trans.x = pMtx->_03;
    trans.y = pMtx->_13;
    trans.z = pMtx->_23;

    nw4r::math::MTX34 local;
    PSMTXConcat(invBase, *pMtx, local);

    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;
    RPBoxMtxGetAxes(&local, &axisX, &axisY, &axisZ);

    // Never read
    nw4r::math::VEC3 baseX;
    nw4r::math::VEC3 baseY;
    nw4r::math::VEC3 baseZ;
    RPBoxMtxGetAxes(pBase, &baseX, &baseY, &baseZ);

    // The part of the Y axis across the base is the sine of the tilt
    if (maxTilt >= 0.0f) {
        f32 tilt = nw4r::math::FSqrt(axisY.x * axisY.x + axisY.z * axisY.z);

        if (tilt >= maxTilt) {
            f32 scale = maxTilt / tilt;
            axisY.x *= scale;
            axisY.z *= scale;
            axisY.y = nw4r::math::FSqrt(1.0f - maxTilt * maxTilt);
        }
    }

    // The twist is the angle from the Z axis that a tilt alone would give
    nw4r::math::MTX34 noTwist;
    RPBoxMtxSetAxes(&noTwist, NULL, &axisY, &RPUtlDohMath::AXIS_ZP);
    RPUtlDohMath::MTX34Normalize(&noTwist, &noTwist,
                                 RPUtlDohMath::AxisOrder_YZ);

    RPBoxMtxSetAxes(&local, NULL, &axisY, &axisZ);
    RPUtlDohMath::MTX34Normalize(&local, &local, RPUtlDohMath::AxisOrder_YZ);

    nw4r::math::VEC3 noTwistZ;
    noTwistZ.x = noTwist._02;
    noTwistZ.y = noTwist._12;
    noTwistZ.z = noTwist._22;
    axisZ.x = local._02;
    axisZ.y = local._12;
    axisZ.z = local._22;

    f32 cos = nw4r::math::VEC3Dot(&noTwistZ, &axisZ);
    nw4r::math::VEC3 cross;
    nw4r::math::VEC3Cross(&cross, &noTwistZ, &axisZ);
    f32 sin = nw4r::math::VEC3Dot(&cross, &axisY);

    f32 twist = RPBoxWrapTurn(nw4r::math::Atan2Rad(sin, cos) / NW4R_MATH_PI);

    // Both twists are in half turns
    if (maxTwist >= 0.0f && nw4r::math::FAbs(twist) > maxTwist) {
        nw4r::math::MTX34 rot;
        PSMTXRotAxisRad(rot, axisY,
                        maxTwist *
                            (NW4R_MATH_PI * (twist > 0.0f ? 1.0f : -1.0f)));
        nw4r::math::VEC3TransformNormal(&axisZ, &rot, &noTwistZ);
    }

    RPBoxMtxSetAxes(&local, NULL, &axisY, &axisZ);
    RPUtlDohMath::MTX34Normalize(&local, &local, RPUtlDohMath::AxisOrder_ZY);
    PSMTXConcat(*pBase, local, *pMtx);

    pMtx->_03 = trans.x;
    pMtx->_13 = trans.y;
    pMtx->_23 = trans.z;
}

/**
 * @brief Pulls or pushes the two bodies
 * @details The damping works against the movement of each end since the last
 * call, along the spring.
 *
 * @param pull Strength when longer than the rest length
 * @param pullDamp Damping when longer than the rest length
 * @param push Strength when shorter than the rest length
 * @param pushDamp Damping when shorter than the rest length
 * @param linRate Scale of the force that moves the bodies
 * @param angRate Scale of the force that turns the bodies
 */
void RPBoxSpring::Calc(f32 pull, f32 pullDamp, f32 push, f32 pushDamp,
                       f32 linRate, f32 angRate) {
    nw4r::math::VEC3 moves[2];

    for (int i = 0; i < 2; i++) {
        nw4r::math::MTX34 mtx;
        mpRigids[i]->getMatrix(&mtx);
        PSMTXMultVec(mtx, mOffsets[i], mPositions[i]);

        nw4r::math::VEC3Sub(&moves[i], &mPositions[i], &mLastPositions[i]);

        mLastPositions[i].x = mPositions[i].x;
        mLastPositions[i].y = mPositions[i].y;
        mLastPositions[i].z = mPositions[i].z;
    }

    // From end 1 to end 0
    nw4r::math::VEC3 dir(mPositions[0].x - mPositions[1].x,
                         mPositions[0].y - mPositions[1].y,
                         mPositions[0].z - mPositions[1].z);
    mLength = PSVECMag(dir);

    if (mLength > 0.0f) {
        f32 stretch = mLength - mRestLength;
        f32 rate;
        f32 damping;
        if (stretch >= 0.0f) {
            rate = pull;
            damping = pullDamp;
        } else {
            rate = push;
            damping = pushDamp;
        }

        f32 power = -rate * stretch;
        f32 scale = 1.0f / mLength;
        dir.x *= scale;
        dir.y *= scale;
        dir.z *= scale;

        for (int i = 0; i < 2; i++) {
            nw4r::math::VEC3 force;
            nw4r::math::VEC3Scale(&force, &dir,
                                  power * (i == 0 ? 1.0f : -1.0f));

            f32 speed = nw4r::math::VEC3Dot(&dir, &moves[i]);
            nw4r::math::VEC3 damp;
            damp.x = speed * dir.x;
            damp.y = speed * dir.y;
            damp.z = speed * dir.z;
            force.x += damp.x * -damping;
            force.y += damp.y * -damping;
            force.z += damp.z * -damping;

            if (mRates[i] > 0.0f) {
                mpRigids[i]->applyForceAt(mPositions[i], linRate * mRates[i],
                                          angRate * mRates[i], force);
            }
        }
    }
}

/**
 * @brief Clears the length and the positions, both bodies can move
 * @details The first Calc sees the whole way from the origin as a movement, so
 * its damping is too strong. RPBoxSandbag runs it once with only zeros first.
 */
void RPBoxSpring::Reset() {
    for (int i = 0; i < 2; i++) {
        mPositions[i] = mLastPositions[i] = RPUtlDohMath::VEC3_ZERO;
        mRates[i] = 1.0f;
    }
    mLength = mRestLength = 0.0f;
}

RPBoxSpring::RPBoxSpring(RPUtlRigid* pRigid0, RPUtlRigid* pRigid1) {
    mpRigids[0] = pRigid0;
    mpRigids[1] = pRigid1;
    mOffsets[0] = RPUtlDohMath::VEC3_ZERO;
    mOffsets[1] = RPUtlDohMath::VEC3_ZERO;
}
