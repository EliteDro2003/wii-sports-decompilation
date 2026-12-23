#include <Pack/RPGraphics/IRPGrpDrawObject.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>

#include <egg/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.


inline RPSportsUtlModel::~RPSportsUtlModel() {}

inline RPSportsUtlModelRigidParam::RPSportsUtlModelRigidParam() {
    unk10 = FLT_EPSILON;
    unk14 = FLT_EPSILON;
    unk18 = 0.0f;
    unk1C = 0.0f;
}

inline RPSportsUtlModelRigidVecPair::RPSportsUtlModelRigidVecPair()
    : first(EGG::Vector3f::zero), second(EGG::Vector3f::zero) {}

namespace {
inline void SetAxes(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3& rX,
                    const nw4r::math::VEC3& rY, const nw4r::math::VEC3& rZ) {
    pMtx->_00 = rX.x;
    pMtx->_10 = rX.y;
    pMtx->_20 = rX.z;
    pMtx->_01 = rY.x;
    pMtx->_11 = rY.y;
    pMtx->_21 = rY.z;
    pMtx->_02 = rZ.x;
    pMtx->_12 = rZ.y;
    pMtx->_22 = rZ.z;
    pMtx->_03 = EGG::Vector3f::zero.x;
    pMtx->_13 = EGG::Vector3f::zero.y;
    pMtx->_23 = EGG::Vector3f::zero.z;
}

inline void SetMtx12(nw4r::math::MTX34* pMtx, f32 xx, f32 xy, f32 xz, f32 yx,
                     f32 yy, f32 yz, f32 zx, f32 zy, f32 zz, f32 tx, f32 ty,
                     f32 tz) {
    pMtx->_00 = xx;
    pMtx->_10 = xy;
    pMtx->_20 = xz;
    pMtx->_01 = yx;
    pMtx->_11 = yy;
    pMtx->_21 = yz;
    pMtx->_02 = zx;
    pMtx->_12 = zy;
    pMtx->_22 = zz;
    pMtx->_03 = tx;
    pMtx->_13 = ty;
    pMtx->_23 = tz;
}

inline void SetMtx12R(nw4r::math::MTX34* pMtx, f32 tz, f32 ty, f32 tx, f32 zz,
                      f32 zy, f32 zx, f32 yz, f32 yy, f32 yx, f32 xz, f32 xy,
                      f32 xx) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, tx, ty, tz);
}

inline void SetMtx9R(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3& rT,
                     f32 zz, f32 zy, f32 zx, f32 yz, f32 yy, f32 yx, f32 xz,
                     f32 xy, f32 xx) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, rT.x, rT.y, rT.z);
}

inline void SetMtx9RT(nw4r::math::MTX34* pMtx, f32 zz, f32 zy, f32 zx, f32 yz,
                      f32 yy, f32 yx, f32 xz, f32 xy, f32 xx,
                      const nw4r::math::VEC3& rT) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, rT.x, rT.y, rT.z);
}

inline bool IsZeroSq(const EGG::Vector3f& rVec) {
    return rVec.squaredLength() <= FLT_EPSILON;
}

inline void Transpose(nw4r::math::MTX34* pDst, const nw4r::math::MTX34* pSrc) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            pDst->m[i][j] = pSrc->m[j][i];
        }
    }
    pDst->_03 = EGG::Vector3f::zero.x;
    pDst->_13 = EGG::Vector3f::zero.y;
    pDst->_23 = EGG::Vector3f::zero.z;
}
inline EGG::Vector3f& AsVec(nw4r::math::VEC3& rVec) {
    return static_cast<EGG::Vector3f&>(rVec);
}
} // namespace

// Sum of a box's corners (in RPUtility)
extern "C" EGG::Vector3f fn_801C32B4(const RPSportsUtlModelRigidVecPair* pBox);

// Multiplies a vector by a matrix (in RPUtility)
extern "C" EGG::Vector3f fn_801C3250(const nw4r::math::MTX34& rMtx,
                                     const EGG::Vector3f& rVec);

RPSportsUtlModelRigid::~RPSportsUtlModelRigid() {}

RPSportsUtlModelRigid::RPSportsUtlModelRigid(
    const RPSportsUtlModelRigidParam& rParam) {
    mParam.unk0 = rParam.unk0;
    mParam.mass = rParam.mass;
    mParam.unk8 = rParam.unk8;
    mParam.radius = rParam.radius;
    mParam.unk10 = rParam.unk10;
    mParam.unk14 = rParam.unk14;
    mParam.unk18 = rParam.unk18;
    mParam.unk1C = rParam.unk1C;

    mVecE0 = EGG::Vector3f::zero;
    mInertia = 0.4f * mParam.mass * mParam.radius * mParam.radius;

    mPos = EGG::Vector3f::zero;
    mVec1C = EGG::Vector3f::zero;
    nw4r::math::VEC3 axisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 axisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 axisZ(0.0f, 0.0f, 1.0f);

    mAxisX = axisX;
    mAxisY = axisY;
    mAxisZ = axisZ;

    SetAxes(&mMtx, mAxisX, mAxisY, mAxisZ);

    Transpose(&mInvMtx, &mMtx);

    mpPair0 = new RPSportsUtlModelRigidVecPair();
    mpPair1 = new RPSportsUtlModelRigidVecPair();
    mpPair2 = new RPSportsUtlModelRigidVecPair();
}

void RPSportsUtlModelRigid::Step() {
    mPrevPos = AsVec(mPos);

    bool rest;
    if (AsVec(mVec1C).length() > mParam.unk14) {
        rest = false;
    } else {
        rest = !(mVecE0.length() > mParam.unk14 / mParam.mass);
    }

    if (rest) {
        AsVec(mVec1C) = EGG::Vector3f::zero;
        mVecE0 = EGG::Vector3f::zero;
    }

    AsVec(mVec1C) -= AsVec(mVec1C) * mParam.unk18;
    mVecE0 -= mVecE0 * mParam.unk18;
    mVec1C.y -= mParam.unk8;
    AsVec(mPos) += AsVec(mVec1C);

    EGG::Matrix34f mtx;
    mtx.setBase(0, AsVec(mAxisX));
    mtx.setBase(1, AsVec(mAxisY));
    mtx.setBase(2, AsVec(mAxisZ));

    EGG::Matrix34f rot;
    EGG::Vector3f axis = fn_801C3250(mtx, mVecE0);
    f32 angle = axis.normalise();
    if (angle > FLT_EPSILON) {
        EGG::Vector3f newX;
        EGG::Vector3f newY;
        EGG::Vector3f newZ;

        rot.setAxisRotation(axis, angle);
        newX = fn_801C3250(rot, AsVec(mAxisX));
        newY = fn_801C3250(rot, AsVec(mAxisY));
        newZ = fn_801C3250(rot, AsVec(mAxisZ));

        newZ.normalise();
        if (IsZeroSq(newZ)) {
            newZ = AsVec(mAxisZ);
        }

        newY.normalise();
        if (IsZeroSq(newY)) {
            newY = AsVec(mAxisY);
        }

        newX = newY.cross(newZ);
        newX.normalise();
        if (IsZeroSq(newX)) {
            newX = EGG::Vector3f(-newZ.z, 0.0f, newZ.x);
            newX.normalise();
            newY = newZ.cross(newX);
            newX = newY.cross(newZ);
            newX.normalise();
        } else {
            newY = newZ.cross(newX);
        }

        AsVec(mAxisX) = newX;
        AsVec(mAxisY) = newY;
        AsVec(mAxisZ) = newZ;
    }

    UpdateMtx();
}

void RPSportsUtlModelRigid::UpdateMtx() {
    SetAxes(&mMtx, mAxisX, mAxisY, mAxisZ);
    Transpose(&mInvMtx, &mMtx);
}

// TODO: The original enters the loop with a branch to the test at its end and
// loads the constants before it. Ours tests num first (8 bytes more). Tried:
// while, !=, u32, counting down, a break in the body, continue, indexing instead
// of the two pointers, and the parameter as the pointer.
void RPSportsUtlModelRigid::Collide(int num,
                                    const RPSportsUtlModelRigidContact* pContacts,
                                    EGG::Vector3f* pResponse,
                                    RPSportsUtlModelRigidHit* pHits,
                                    int noBounce) {
    f32 zero = 0.0f;
    mpPair0->Reset(EGG::Vector3f::zero);
    mpPair1->Reset(EGG::Vector3f::zero);
    mpPair2->Reset(EGG::Vector3f::zero);

    const RPSportsUtlModelRigidContact* pContact = pContacts;
    RPSportsUtlModelRigidHit* pHit = pHits;
    for (int i = 0; i < num; i++) {
        mpPair0->Extend(pContact->normal * pContact->depth);

        if (AsVec(mVec1C).dot(pContact->normal) < zero) {
            EGG::Vector3f linVel(EGG::Vector3f::zero);
            EGG::Vector3f angVel(EGG::Vector3f::zero);
            EGG::Plane3f plane(pContact->normal, EGG::Vector3f::zero);

            EGG::Vector3f slideVel = plane.project(AsVec(mVec1C));
            int state = GetContactState(pContact->normal, NULL);
            EGG::Vector3f arm = -pContact->normal * mParam.radius;
            EGG::Vector3f spin = fn_801C3250(mMtx, mVecE0);
            EGG::Vector3f spinVel = spin.cross(arm);
            f32 spinSpeed = spinVel.length();
            EGG::Vector3f vel = slideVel + spinVel;
            f32 speed = vel.length();

            EGG::Vector3f normVel =
                pContact->normal * AsVec(mVec1C).dot(pContact->normal);
            EGG::Vector3f bounceVel = -normVel;
            EGG::Vector3f negNormal = -pContact->normal;
            f32 impulse = (1.0f + pContact->restitution) *
                          -bounceVel.length() /
                          (1.0f / mParam.mass + zero);

            f32 friction = pContact->staticFriction;
            if (state == 1) {
                friction = pContact->kineticFriction;
            }

            EGG::Vector3f dir(EGG::Vector3f::zero);
            if (state == 2) {
                dir = slideVel;
            } else {
                dir = vel;
            }
            dir.normalise();

            EGG::Vector3f force =
                negNormal * impulse + (dir * friction) * impulse;
            EGG::Vector3f dLin = force / mParam.mass;
            EGG::Vector3f dAng = arm.cross(force) / mInertia;
            EGG::Vector3f dLinPlane = plane.project(dLin);
            f32 slide = dLinPlane.length();
            if (slide <= FLT_EPSILON) {
                slide = FLT_EPSILON;
            }

            if (state == 2) {
                dAng *= -0.4f;
            }

            EGG::Vector3f dAngLocal = fn_801C3250(mInvMtx, dAng);

            if (state == 2) {
                EGG::Vector3f next = plane.project(AsVec(mVec1C) + dLin);
                if (slideVel.dot(next) < zero) {
                    dLin = -slideVel +
                           pContact->normal * dLin.dot(pContact->normal);
                    dAngLocal *= plane.project(dLin).length() / slide;
                }
            }

            if (state == 1) {
                EGG::Vector3f next = dLin + dAng.cross(arm);
                next = plane.project(next);
                f32 nextSpeed = next.length();
                if (nextSpeed > speed) {
                    if (nextSpeed <= FLT_EPSILON) {
                        dLin = -slideVel +
                               pContact->normal * dLin.dot(pContact->normal);
                        dAngLocal *= plane.project(dLin).length() / slide;
                    } else {
                        EGG::Vector3f tan = plane.project(dLin);
                        dLin -= tan * (1.0f - speed / nextSpeed);
                        dAngLocal *= plane.project(dLin).length() / slide;
                    }
                }
            }

            EGG::Vector3f localNormal = fn_801C3250(mInvMtx, pContact->normal);
            EGG::Vector3f normSpin = localNormal * mVecE0.dot(localNormal);
            if (state == 0) {
                dLin += pContact->normal * AsVec(mVec1C).dot(pContact->normal) -
                        AsVec(mVec1C);
                dAngLocal = normSpin - mVecE0;
            }

            EGG::Vector3f spinDir = normSpin;
            if (spinDir.normalise() <= pContact->spinFriction) {
                angVel -= normSpin;
            } else {
                angVel -= spinDir * pContact->spinFriction;
            }

            linVel += dLin;
            angVel += dAngLocal;
            mpPair1->Extend(linVel);
            mpPair2->Extend(angVel);

            if (pHits != NULL) {
                pHit->hit = true;
                pHit->pos = AsVec(mPos) + arm;
                pHit->impulse = mParam.mass * linVel.length();
            }
        } else if (pHits != NULL) {
            pHit->hit = false;
        }
        pContact++;
        pHit++;
    }

    pResponse[0] = fn_801C32B4(mpPair0);
    pResponse[1] = fn_801C32B4(mpPair1);
    pResponse[2] = fn_801C32B4(mpPair2);

    if (noBounce) {
        f32 y = mVec1C.y + pResponse[1].y;
        if (y > 0.0f && y <= mParam.unk8) {
            pResponse[1].y = -mVec1C.y;
        }
    }
}

int RPSportsUtlModelRigid::GetContactState(const EGG::Vector3f& rNormal,
                                           EGG::Vector3f* pVel) {
    EGG::Plane3f plane(rNormal, EGG::Vector3f::zero);
    EGG::Vector3f slideVel = plane.project(AsVec(mVec1C));
    EGG::Vector3f arm = -rNormal * mParam.radius;
    EGG::Vector3f spin = fn_801C3250(mMtx, mVecE0);
    EGG::Vector3f spinVel = spin.cross(arm);
    EGG::Vector3f vel = slideVel + spinVel;

    if (pVel != NULL) {
        *pVel = vel;
    }

    f32 slideSpeed = slideVel.length();
    f32 spinSpeed = spinVel.length();
    if (slideSpeed <= mParam.unk14 && spinSpeed <= mParam.unk14) {
        return 0;
    }

    f32 speed = vel.length();
    if (slideSpeed > mParam.unk14 && spinSpeed > mParam.unk14 &&
        speed <= mParam.unk14) {
        return 2;
    }

    return 1;
}

void RPSportsUtlModelRigid::ApplyContact(const EGG::Vector3f& rPoint,
                                         const EGG::Vector3f& rVel,
                                         f32 linRate, f32 angRate,
                                         f32 friction) {
    EGG::Vector3f linVel;
    EGG::Vector3f angVel;
    CalcContact(&linVel, &angVel, rPoint, rVel, linRate, angRate, friction);
    AsVec(mVec1C) += linVel;
    mVecE0 += angVel;
}

void RPSportsUtlModelRigid::CalcContact(EGG::Vector3f* pLinVel,
                                        EGG::Vector3f* pAngVel,
                                        const EGG::Vector3f& rPoint,
                                        const EGG::Vector3f& rVel,
                                        f32 linRate, f32 angRate,
                                        f32 friction) {
    EGG::Vector3f arm = AsVec(mPos) - rPoint;
    arm.normalise();
    EGG::Vector3f normal = arm;
    arm *= mParam.radius;

    EGG::Vector3f dir = rVel;
    dir.normalise();
    bool zero = dir.squaredLength() <= FLT_EPSILON;
    if (zero) {
        return;
    }

    EGG::Vector3f normVel = normal * rVel.dot(normal);
    EGG::Vector3f dirVel = dir * normVel.dot(dir);
    dirVel += (normVel - dirVel) * friction;
    *pLinVel = (dirVel * linRate) / mParam.mass;

    EGG::Vector3f tanVel = rVel - normVel;
    tanVel *= angRate;
    nw4r::math::MTX34& rInv = mInvMtx;
    UpdateMtx();
    EGG::Vector3f localVel = fn_801C3250(rInv, tanVel);
    EGG::Vector3f localArm = fn_801C3250(mInvMtx, -arm);
    *pAngVel = localArm.cross(localVel) / mInertia;
}

// TODO: The original schedules the first three loads before the prologue stores.
// Tried: the other matrix helpers, zero without the reference, setBase, and the
// cross product without a local. Also the matrix constructor and SetMtx12.
EGG::Vector3f
RPSportsUtlModelRigid::GetSpinVelocity(const EGG::Vector3f& rOffset) {
    nw4r::math::MTX34 mtx;
    const EGG::Vector3f& z0 = EGG::Vector3f::zero;
    SetMtx12R(&mtx, z0.z, z0.y, z0.x, mAxisZ.z, mAxisZ.y, mAxisZ.x, mAxisY.z, mAxisY.y, mAxisY.x, mAxisX.z, mAxisX.y, mAxisX.x);
    EGG::Vector3f spin = fn_801C3250(mtx, mVecE0);
    return spin.cross(rOffset);
}
