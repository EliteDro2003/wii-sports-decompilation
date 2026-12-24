#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

const RPGolDir RPGolUtlMtx::IDENTITY(RPGolVec3(1.0f, 1.0f, 1.0f));

/**
 * @brief Makes the X and Y axes from the Z axis
 * @details X is level, and Y points up. If Z rises or falls by 45 degrees or
 * more, Y has no X component instead.
 */
void RPGolUtlMtx::MakeFromZ(RPGolDir* pDir) {
    f32 y = pDir->z.y > 0.0f ? pDir->z.y : -pDir->z.y;
    if (1.4142135f * y < 1.0f) {
        pDir->x.Set(pDir->z.z, 0.0f, -pDir->z.x);
        RPGolUtlVec::Normalize(pDir->x, &pDir->x);
        nw4r::math::VEC3Cross(&pDir->y, &pDir->z, &pDir->x);
    } else {
        pDir->y.Set(0.0f, pDir->z.z, -pDir->z.y);
        RPGolUtlVec::Normalize(pDir->y, &pDir->y);
        nw4r::math::VEC3Cross(&pDir->x, &pDir->y, &pDir->z);
    }
}

/**
 * @brief Makes the axes unit length and normal to each other again
 * @details Y keeps its direction and its length, so it must have unit length.
 */
void RPGolUtlMtx::Normalize(RPGolDir* pDir) {
    nw4r::math::VEC3Cross(&pDir->x, &pDir->y, &pDir->z);
    RPGolUtlVec::Normalize(pDir->x, &pDir->x);
    nw4r::math::VEC3Cross(&pDir->z, &pDir->x, &pDir->y);
}

/**
 * @brief Gets the rotation that turns orientation B into orientation A
 * @details This is A times the transpose of B.
 */
void RPGolUtlMtx::MultTranspose(RPGolDir* pOut, const RPGolDir& rA,
                                const RPGolDir& rB) {
    pOut->x.Set(rB.x.x * rA.x.x + rB.y.x * rA.y.x + rB.z.x * rA.z.x,
                rB.x.x * rA.x.y + rB.y.x * rA.y.y + rB.z.x * rA.z.y,
                rB.x.x * rA.x.z + rB.y.x * rA.y.z + rB.z.x * rA.z.z);
    pOut->y.Set(rB.x.y * rA.x.x + rB.y.y * rA.y.x + rB.z.y * rA.z.x,
                rB.x.y * rA.x.y + rB.y.y * rA.y.y + rB.z.y * rA.z.y,
                rB.x.y * rA.x.z + rB.y.y * rA.y.z + rB.z.y * rA.z.z);
    pOut->z.Set(rB.x.z * rA.x.x + rB.y.z * rA.y.x + rB.z.z * rA.z.x,
                rB.x.z * rA.x.y + rB.y.z * rA.y.y + rB.z.z * rA.z.y,
                rB.x.z * rA.x.z + rB.y.z * rA.y.z + rB.z.z * rA.z.z);
}

/**
 * @brief Makes an upright orientation that faces a direction on the ground
 */
void RPGolUtlMtx::FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir) {
    f32 nx, x, y;
    x = rDir.x;
    nx = -x;
    y = rDir.y;
    pOut->z.Set(x, 0.0f, y);
    pOut->x.Set(y, 0.0f, nx);
    pOut->y.Set(0.0f, 1.0f, 0.0f);
}

/**
 * @brief Makes an orientation that faces a direction
 */
void RPGolUtlMtx::FromDir(RPGolDir* pOut, const RPGolVec3& rDir) {
    pOut->z.x = rDir.x;
    pOut->z.y = rDir.y;
    pOut->z.z = rDir.z;
    MakeFromZ(pOut);
}

/**
 * @brief Makes an orientation that faces a direction on the ground, raised
 * by an angle
 *
 * @param rad Angle, in radians
 */
void RPGolUtlMtx::FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir, f32 rad) {
    RPGolMath::MakeDir(rDir, &pOut->z, rad);
    MakeFromZ(pOut);
}

/**
 * @brief Makes a rotation around the X axis
 *
 * @param rad Angle, in radians
 */
void RPGolUtlMtx::FromRotX(RPGolDir* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x.Set(1.0f, 0.0f, 0.0f);
    pOut->y.Set(0.0f, cos, sin);
    pOut->z.Set(0.0f, -sin, cos);
}

/**
 * @brief Makes a rotation around the Y axis
 *
 * @param rad Angle, in radians
 */
void RPGolUtlMtx::FromRotY(RPGolDir* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x.Set(cos, 0.0f, -sin);
    pOut->y.Set(0.0f, 1.0f, 0.0f);
    pOut->z.Set(sin, 0.0f, cos);
}

/**
 * @brief Makes an orientation that faces a direction and keeps close to an
 * up vector
 */
void RPGolUtlMtx::FromDirUp(RPGolDir* pOut, const RPGolVec3& rDir,
                            const RPGolVec3& rUp) {
    pOut->z.x = rDir.x;
    pOut->z.y = rDir.y;
    pOut->z.z = rDir.z;
    nw4r::math::VEC3Cross(&pOut->x, &rUp, &pOut->z);
    RPGolUtlVec::Normalize(pOut->x, &pOut->x);
    nw4r::math::VEC3Cross(&pOut->y, &pOut->z, &pOut->x);
}

/**
 * @brief Makes an orientation that keeps its up vector and faces a
 * direction as closely as it can
 */
void RPGolUtlMtx::FromUpDir(RPGolDir* pOut, const RPGolVec3& rUp,
                            const RPGolVec3& rDir) {
    pOut->y.x = rUp.x;
    pOut->y.y = rUp.y;
    pOut->y.z = rUp.z;
    nw4r::math::VEC3Scale(&pOut->z, &pOut->y,
                          RPGolUtlVec::Dot(rDir, pOut->y));
    nw4r::math::VEC3Sub(&pOut->z, &rDir, &pOut->z);
    RPGolUtlVec::Normalize(pOut->z, &pOut->z);
    nw4r::math::VEC3Cross(&pOut->x, &pOut->y, &pOut->z);
}

/**
 * @brief Makes the matrix that turns world space into the space of an
 * orientation at a position
 */
void RPGolUtlMtx::MakeInvMtx(RPGolDir& rDir, const RPGolVec3& rPos,
                             nw4r::math::MTX34* pOut) {
    pOut->_00 = rDir.x.x;
    pOut->_01 = rDir.x.y;
    pOut->_02 = rDir.x.z;
    pOut->_03 = -RPGolUtlVec::Dot(rDir.x, rPos);
    pOut->_10 = rDir.y.x;
    pOut->_11 = rDir.y.y;
    pOut->_12 = rDir.y.z;
    pOut->_13 = -RPGolUtlVec::Dot(rDir.y, rPos);
    pOut->_20 = rDir.z.x;
    pOut->_21 = rDir.z.y;
    pOut->_22 = rDir.z.z;
    pOut->_23 = -RPGolUtlVec::Dot(rDir.z, rPos);
}

/**
 * @brief Multiplies a row of a rotation with a column of a matrix
 */
static inline f32 MultRow(const RPGolVec3& rRow, const nw4r::math::MTX34& rMtx,
                          int col) {
    return rRow.x * rMtx.m[0][col] + rRow.y * rMtx.m[1][col] +
           rRow.z * rMtx.m[2][col];
}

/**
 * @brief Applies a rotation in the local space of an orientation (dir * mtx)
 *
 * @param rMtx Rotation. Its translation is not used
 */
void RPGolUtlMtx::Rotate(RPGolDir* pDir, const nw4r::math::MTX34& rMtx) {
    RPGolDir dir;
    dir.x.Set(pDir->x.x, pDir->y.x, pDir->z.x);
    dir.y.Set(pDir->x.y, pDir->y.y, pDir->z.y);
    dir.z.Set(pDir->x.z, pDir->y.z, pDir->z.z);
    pDir->x.Set(MultRow(dir.x, rMtx, 0), MultRow(dir.y, rMtx, 0),
                MultRow(dir.z, rMtx, 0));
    pDir->y.Set(MultRow(dir.x, rMtx, 1), MultRow(dir.y, rMtx, 1),
                MultRow(dir.z, rMtx, 1));
    pDir->z.Set(MultRow(dir.x, rMtx, 2), MultRow(dir.y, rMtx, 2),
                MultRow(dir.z, rMtx, 2));
}

/**
 * @brief Converts an orientation to a quaternion
 */
void RPGolUtlMtx::ToQuat(const RPGolDir& rDir, nw4r::math::QUAT* pOut) {
    nw4r::math::MTX34 mtx(rDir.x.x, rDir.y.x, rDir.z.x, 0.0f,
                          rDir.x.y, rDir.y.y, rDir.z.y, 0.0f,
                          rDir.x.z, rDir.y.z, rDir.z.z, 0.0f);
    nw4r::math::MTX34ToQUAT(pOut, &mtx);
}

/**
 * @brief Converts a quaternion to an orientation
 */
void RPGolUtlMtx::FromQuat(RPGolDir* pOut, const nw4r::math::QUAT& rQuat) {
    nw4r::math::MTX34 mtx;
    nw4r::math::QUATToMTX34(&mtx, &rQuat);
    pOut->x.Set(mtx._00, mtx._10, mtx._20);
    pOut->y.Set(mtx._01, mtx._11, mtx._21);
    pOut->z.Set(mtx._02, mtx._12, mtx._22);
}
