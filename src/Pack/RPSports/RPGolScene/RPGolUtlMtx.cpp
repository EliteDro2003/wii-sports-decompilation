#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

const RPGolDir RPGolUtlMtx::IDENTITY(RPGolVec3(1.0f, 1.0f, 1.0f));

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

void RPGolUtlMtx::Normalize(RPGolDir* pDir) {
    nw4r::math::VEC3Cross(&pDir->x, &pDir->y, &pDir->z);
    RPGolUtlVec::Normalize(pDir->x, &pDir->x);
    nw4r::math::VEC3Cross(&pDir->z, &pDir->x, &pDir->y);
}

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

void RPGolUtlMtx::FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir) {
    f32 nx, x, y;
    x = rDir.x;
    nx = -x;
    y = rDir.y;
    pOut->z.Set(x, 0.0f, y);
    pOut->x.Set(y, 0.0f, nx);
    pOut->y.Set(0.0f, 1.0f, 0.0f);
}

void RPGolUtlMtx::FromDir(RPGolDir* pOut, const RPGolVec3& rDir) {
    pOut->z.x = rDir.x;
    pOut->z.y = rDir.y;
    pOut->z.z = rDir.z;
    MakeFromZ(pOut);
}

void RPGolUtlMtx::FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir, f32 rad) {
    RPGolMath::MakeDir(rDir, &pOut->z, rad);
    MakeFromZ(pOut);
}

void RPGolUtlMtx::FromRotX(RPGolDir* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x.Set(1.0f, 0.0f, 0.0f);
    pOut->y.Set(0.0f, cos, sin);
    pOut->z.Set(0.0f, -sin, cos);
}

void RPGolUtlMtx::FromRotY(RPGolDir* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x.Set(cos, 0.0f, -sin);
    pOut->y.Set(0.0f, 1.0f, 0.0f);
    pOut->z.Set(sin, 0.0f, cos);
}

void RPGolUtlMtx::FromDirUp(RPGolDir* pOut, const RPGolVec3& rDir,
                            const RPGolVec3& rUp) {
    pOut->z.x = rDir.x;
    pOut->z.y = rDir.y;
    pOut->z.z = rDir.z;
    nw4r::math::VEC3Cross(&pOut->x, &rUp, &pOut->z);
    RPGolUtlVec::Normalize(pOut->x, &pOut->x);
    nw4r::math::VEC3Cross(&pOut->y, &pOut->z, &pOut->x);
}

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

// TODO: The original computes the last sums of the X and Y axes in another
// order. Tried: about 45 forms (local matrix, rows, arrays, loops, setters with
// three and nine values, other term orders).
void RPGolUtlMtx::Rotate(RPGolDir* pDir, const nw4r::math::MTX34& rMtx) {
    RPGolDir dir;
    dir.x.Set(pDir->x.x, pDir->y.x, pDir->z.x);
    dir.y.Set(pDir->x.y, pDir->y.y, pDir->z.y);
    dir.z.Set(pDir->x.z, pDir->y.z, pDir->z.z);
    pDir->x.Set(dir.x.x * rMtx._00 + dir.x.y * rMtx._10 + dir.x.z * rMtx._20,
                dir.y.x * rMtx._00 + dir.y.y * rMtx._10 + dir.y.z * rMtx._20,
                dir.z.x * rMtx._00 + dir.z.y * rMtx._10 + dir.z.z * rMtx._20);
    pDir->y.Set(dir.x.x * rMtx._01 + dir.x.y * rMtx._11 + dir.x.z * rMtx._21,
                dir.y.x * rMtx._01 + dir.y.y * rMtx._11 + dir.y.z * rMtx._21,
                dir.z.x * rMtx._01 + dir.z.y * rMtx._11 + dir.z.z * rMtx._21);
    pDir->z.Set(dir.x.x * rMtx._02 + dir.x.y * rMtx._12 + dir.x.z * rMtx._22,
                dir.y.x * rMtx._02 + dir.y.y * rMtx._12 + dir.y.z * rMtx._22,
                dir.z.x * rMtx._02 + dir.z.y * rMtx._12 + dir.z.z * rMtx._22);
}

void RPGolUtlMtx::ToQuat(const RPGolDir& rDir, nw4r::math::QUAT* pOut) {
    nw4r::math::MTX34 mtx(rDir.x.x, rDir.y.x, rDir.z.x, 0.0f,
                          rDir.x.y, rDir.y.y, rDir.z.y, 0.0f,
                          rDir.x.z, rDir.y.z, rDir.z.z, 0.0f);
    nw4r::math::MTX34ToQUAT(pOut, &mtx);
}

void RPGolUtlMtx::FromQuat(RPGolDir* pOut, const nw4r::math::QUAT& rQuat) {
    nw4r::math::MTX34 mtx;
    nw4r::math::QUATToMTX34(&mtx, &rQuat);
    pOut->x.Set(mtx._00, mtx._10, mtx._20);
    pOut->y.Set(mtx._01, mtx._11, mtx._21);
    pOut->z.Set(mtx._02, mtx._12, mtx._22);
}
