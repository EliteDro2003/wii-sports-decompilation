#include <Pack/RPGraphics.h>

#include <egg/gfxe.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

/**
 * @brief Gets the number of matrices to record
 *
 * @param pModel Owner model
 */
inline u16 RPGrpModelRecord::GetMatrixNum(RPGrpModel* pModel) {
    return pModel->GetJointNum() == 0 ? 1 : pModel->GetJointNum();
}

/**
 * @brief Constructor
 *
 * @param frames Number of frames
 * @param pModel Owner model
 */
RPGrpModelRecord::RPGrpModelRecord(u16 frames, RPGrpModel* pModel) {
    u16 num = GetMatrixNum(pModel);

    mpRecorder = new RPGrpModelJointRecorder(frames, num);
    mFrame.pWorldMtxArray = new EGG::Matrix34f[num];
}

/**
 * @brief Clears the recorded data
 */
void RPGrpModelRecord::Clear() {
    for (int i = 0; i < mpRecorder->GetJointNum(); i++) {
        nw4r::math::MTX34Identity(&mFrame.pWorldMtxArray[i]);
    }

    nw4r::math::MTX34Identity(&mFrame.rootMtx);

    mpRecorder->ClearAll();

    mFlags = 0;
    mPlayFrame = 0.0f;
    mRecordFrame = 0;
}

/**
 * @brief Records or plays back the current frame
 *
 * @param pModel Owner model
 */
void RPGrpModelRecord::Calc(RPGrpModel* pModel) {
    int num = GetMatrixNum(pModel);

    if (mFlags & EFlag_Record) {
        for (int i = 0; i < num; i++) {
            nw4r::math::MTX34Copy(&mFrame.pWorldMtxArray[i],
                                  pModel->ReferWorldMtx(i));
        }

        nw4r::math::MTX34Copy(
            &mFrame.rootMtx,
            pModel->GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL));

        mpRecorder->Record(mRecordFrame, mFrame);

    } else if (mFlags & EFlag_Play) {
        mpRecorder->Play(mPlayFrame, mFrame);

        for (int i = 0; i < num; i++) {
            nw4r::math::MTX34Copy(pModel->ReferWorldMtx(i),
                                  &mFrame.pWorldMtxArray[i]);
        }

        if (pModel->GetScnObj() != NULL) {
            pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                                        &mFrame.rootMtx);
        }
    }

    mFlags = 0;
}

/**
 * @brief Constructor
 *
 * @param frames Number of frames
 * @param joints Number of joints
 */
RPGrpModelJointRecorder::RPGrpModelJointRecorder(u16 frames, u16 joints)
    : RPGrpModelRecorder<RPGrpModelRecordFrame>(frames), mJointNum(joints) {

    for (int i = 0; i < mFrameNum; i++) {
        mpFrames[i].pWorldMtxArray = new EGG::Matrix34f[mJointNum];

        for (int j = 0; j < mJointNum; j++) {
            nw4r::math::MTX34Identity(&mpFrames[i].pWorldMtxArray[j]);
        }
    }
}

/**
 * @brief Copies a frame
 *
 * @param[out] rDst Destination frame
 * @param rSrc Source frame
 */
void RPGrpModelJointRecorder::Copy(RPGrpModelRecordFrame& rDst,
                                   const RPGrpModelRecordFrame& rSrc) const {
    for (int i = 0; i < mJointNum; i++) {
        nw4r::math::MTX34Copy(&rDst.pWorldMtxArray[i],
                              &rSrc.pWorldMtxArray[i]);
    }

    nw4r::math::MTX34Copy(&rDst.rootMtx, &rSrc.rootMtx);
}

/**
 * @brief Interpolates between two frames
 *
 * @param[out] rDst Destination frame
 * @param rFrame0 First frame
 * @param rFrame1 Second frame
 * @param t Interpolation time
 */
void RPGrpModelJointRecorder::Interpolate(RPGrpModelRecordFrame& rDst,
                                          const RPGrpModelRecordFrame& rFrame0,
                                          const RPGrpModelRecordFrame& rFrame1,
                                          f32 t) const {
    using namespace nw4r::math;

    f32 s = 1.0f - t;

    for (int i = 0; i < mJointNum; i++) {
        MTX34 mtx0, mtx1;

        MTX34* pDst = &rDst.pWorldMtxArray[i];
        const MTX34* p0 = &rFrame0.pWorldMtxArray[i];
        const MTX34* p1 = &rFrame1.pWorldMtxArray[i];

        VEC3 x0(p0->_00, p0->_10, p0->_20);
        VEC3 y0(p0->_01, p0->_11, p0->_21);
        VEC3 z0(p0->_02, p0->_12, p0->_22);

        VEC3 x1(p1->_00, p1->_10, p1->_20);
        VEC3 y1(p1->_01, p1->_11, p1->_21);
        VEC3 z1(p1->_02, p1->_12, p1->_22);

        VEC3 cross0, cross1;
        VEC3Cross(&cross0, &y0, &z0);
        VEC3Cross(&cross1, &y1, &z1);

        // The determinant decides whether the X axis is mirrored
        VEC3 scale0(
            FSqrt(p0->_00 * p0->_00 + p0->_10 * p0->_10 + p0->_20 * p0->_20) *
                (VEC3Dot(&x0, &cross0) > 0.0f ? 1.0f : -1.0f),
            FSqrt(p0->_01 * p0->_01 + p0->_11 * p0->_11 + p0->_21 * p0->_21),
            FSqrt(p0->_02 * p0->_02 + p0->_12 * p0->_12 + p0->_22 * p0->_22));

        VEC3 scale1(
            FSqrt(p1->_00 * p1->_00 + p1->_10 * p1->_10 + p1->_20 * p1->_20) *
                (VEC3Dot(&x1, &cross1) > 0.0f ? 1.0f : -1.0f),
            FSqrt(p1->_01 * p1->_01 + p1->_11 * p1->_11 + p1->_21 * p1->_21),
            FSqrt(p1->_02 * p1->_02 + p1->_12 * p1->_12 + p1->_22 * p1->_22));

        VEC3 scale(s * scale0.x + t * scale1.x, s * scale0.y + t * scale1.y,
                   s * scale0.z + t * scale1.z);

        VEC3 inv0(1.0f / scale0.x, 1.0f / scale0.y, 1.0f / scale0.z);
        VEC3 inv1(1.0f / scale1.x, 1.0f / scale1.y, 1.0f / scale1.z);

        mtx0 = *p0;
        mtx0._00 *= inv0.x;
        mtx0._10 *= inv0.x;
        mtx0._20 *= inv0.x;
        mtx0._01 *= inv0.y;
        mtx0._11 *= inv0.y;
        mtx0._21 *= inv0.y;
        mtx0._02 *= inv0.z;
        mtx0._12 *= inv0.z;
        mtx0._22 *= inv0.z;

        mtx1 = *p1;
        mtx1._00 *= inv1.x;
        mtx1._10 *= inv1.x;
        mtx1._20 *= inv1.x;
        mtx1._01 *= inv1.y;
        mtx1._11 *= inv1.y;
        mtx1._21 *= inv1.y;
        mtx1._02 *= inv1.z;
        mtx1._12 *= inv1.z;
        mtx1._22 *= inv1.z;

        QUAT quat, quat0, quat1;
        MTX34ToQUAT(&quat0, &mtx0);
        MTX34ToQUAT(&quat1, &mtx1);
        C_QUATSlerp(&quat, &quat0, &quat1, t);
        QUATToMTX34(pDst, &quat);

        pDst->_00 *= scale.x;
        pDst->_10 *= scale.x;
        pDst->_20 *= scale.x;
        pDst->_01 *= scale.y;
        pDst->_11 *= scale.y;
        pDst->_21 *= scale.y;
        pDst->_02 *= scale.z;
        pDst->_12 *= scale.z;
        pDst->_22 *= scale.z;

        pDst->_03 = s * p0->_03 + t * p1->_03;
        pDst->_13 = s * p0->_13 + t * p1->_13;
        pDst->_23 = s * p0->_23 + t * p1->_23;
    }

    QUAT quat, quat0, quat1;
    MTX34ToQUAT(&quat0, &rFrame0.rootMtx);
    MTX34ToQUAT(&quat1, &rFrame1.rootMtx);
    C_QUATSlerp(&quat, &quat0, &quat1, t);
    QUATToMTX34(&rDst.rootMtx, &quat);

    f32 x = s * rFrame0.rootMtx._03 + t * rFrame1.rootMtx._03;
    f32 y = s * rFrame0.rootMtx._13 + t * rFrame1.rootMtx._13;
    f32 z = s * rFrame0.rootMtx._23 + t * rFrame1.rootMtx._23;
    rDst.rootMtx._03 = x;
    rDst.rootMtx._13 = y;
    rDst.rootMtx._23 = z;
}

/**
 * @brief Resets a frame
 *
 * @param rFrame Frame to reset
 */
void RPGrpModelJointRecorder::Clear(RPGrpModelRecordFrame& rFrame) const {
    for (int i = 0; i < mJointNum; i++) {
        nw4r::math::MTX34Identity(&rFrame.pWorldMtxArray[i]);
    }

    nw4r::math::MTX34Identity(&rFrame.rootMtx);
}
