#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>

#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpDrawPathShadowTexture.h>
#include <Pack/RPGraphics/RPGrpDrawPathXluSnap.h>
#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelRecord.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpShadowTexture.h>
#include <Pack/RPKernel/RPSysKokeshiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBallManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBlendMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraNormal.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSandbag.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStamina.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFaceChanger.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

// NOTE: The names of the tables, enumerations and helpers are guesses.

/**
 * @brief Joints of the models
 */
enum EJoint {
    EJoint_Root,
    EJoint_Chest1,
    EJoint_Chest2,
    EJoint_ArmL1,
    EJoint_ArmL2,
    EJoint_WristL,
    EJoint_ArmR1,
    EJoint_ArmR2,
    EJoint_WristR,
    EJoint_Head,
    EJoint_Hip,
    EJoint_LegL1,
    EJoint_LegL2,
    EJoint_AnkleL,
    EJoint_LegR1,
    EJoint_LegR2,
    EJoint_AnkleR,

    // Left glove
    EJoint_GloveFistL,
    EJoint_GloveWristL,
    // Right glove
    EJoint_GloveFistR,
    EJoint_GloveWristR,
    // Left mitt
    EJoint_MittFistL,
    EJoint_MittFingerL,
    // Right mitt
    EJoint_MittFistR,
    EJoint_MittFingerR,

    EJoint_Max
};

/**
 * @brief How the axes of a joint relate to those of the simulated part
 */
enum EAxis {
    EAxis_Root,
    EAxis_Chest,
    EAxis_ArmL,
    EAxis_ArmR,
    EAxis_Leg,
    EAxis_Ankle,
    EAxis_GloveL,
    EAxis_GloveR,
};

/**
 * @brief What the callback of the models does
 */
enum EState {
    EState_Motion, //!< Reads the motion
    EState_Draw,   //!< Applies the parts of the boxer
};

//! Color of the shadow in a match
static const GXColor SHADOW_COLOR = {125, 135, 135, 255};
//! Color of the shadow in the gym
static const GXColor GYM_SHADOW_COLOR = {145, 125, 115, 255};

//! Axes of each joint
static const int AXES[] = {
    EAxis_Root,  EAxis_Chest, EAxis_Chest, EAxis_ArmL, EAxis_ArmL, EAxis_ArmL,
    EAxis_ArmR,  EAxis_ArmR,  EAxis_ArmR,  EAxis_Chest, EAxis_Leg, EAxis_Leg,
    EAxis_Leg,   EAxis_Ankle, EAxis_Leg,   EAxis_Leg,  EAxis_Ankle, EAxis_Root};

//! Animation of the thrower for each motion of RPBoxBallManager
static const int BALL_ANMS[] = {6, 13, 12, 9, 10, 11, 14, 15};
//! Animation of the trainer for each state of RPBoxSandbag
static const int SANDBAG_ANMS[] = {6, 5, 7, 8};
//! Animation of each kind of punch, for the main hand and the arm that hits
static const s16 PUNCH_ANMS[][2][2] = {
    {{-1, 23}, {16, -1}},  {{24, 25}, {17, 18}}, {{24, 25}, {17, 18}},
    {{26, 27}, {19, 20}},  {{28, 29}, {21, 22}}, {{16, 16}, {16, 16}}};

static const char* sGloveNames[] = {"box_glove_L", "box_glove_R"};
static const char* sGloveAnmNames[] = {"box_glove_blue", "box_glove_red",
                                       "box_glove_white", "box_glove_gym"};
static const char* sMittNames[] = {"box_mitt_L", "box_mitt_R"};

static const char* sJointNames[EJoint_Max] = {
    "skl_root", "chest1",   "chest2",  "arm_l1",  "arm_l2",
    "wrist_l",  "arm_r1",   "arm_r2",  "wrist_r", "head",
    "hip",      "leg_l1",   "leg_l2",  "ankle_l", "leg_r1",
    "leg_r2",   "ankle_r",  "L_fist",  "L_wrist", "R_fist",
    "R_wrist",  "L_fist",   "L_finger", "R_fist", "R_finger"};

//! Index of each joint in its model
static u16 sJointIds[EJoint_Max];
//! What the callback does at the moment
static EState sState;

/**
 * @brief Gets the columns of a matrix, those that are wanted
 */
static inline void GetMtxAxes(const nw4r::math::MTX34* pMtx,
                              nw4r::math::VEC3* pX, nw4r::math::VEC3* pY,
                              nw4r::math::VEC3* pZ) {
    if (pX != NULL) {
        pX->x = pMtx->_00;
        pX->y = pMtx->_10;
        pX->z = pMtx->_20;
    }
    if (pY != NULL) {
        pY->x = pMtx->_01;
        pY->y = pMtx->_11;
        pY->z = pMtx->_21;
    }
    if (pZ != NULL) {
        pZ->x = pMtx->_02;
        pZ->y = pMtx->_12;
        pZ->z = pMtx->_22;
    }
}

/**
 * @brief Sets the columns of a matrix, those that are given
 */
static inline void SetMtxAxes(nw4r::math::MTX34* pMtx,
                              const nw4r::math::VEC3* pX,
                              const nw4r::math::VEC3* pY,
                              const nw4r::math::VEC3* pZ) {
    if (pX != NULL) {
        pMtx->_00 = pX->x;
        pMtx->_10 = pX->y;
        pMtx->_20 = pX->z;
    }
    if (pY != NULL) {
        pMtx->_01 = pY->x;
        pMtx->_11 = pY->y;
        pMtx->_21 = pY->z;
    }
    if (pZ != NULL) {
        pMtx->_02 = pZ->x;
        pMtx->_12 = pZ->y;
        pMtx->_22 = pZ->z;
    }
}

static inline void GetMtxAxis(const nw4r::math::MTX34* pMtx, int axis,
                              nw4r::math::VEC3* pAxis) {
    pAxis->x = pMtx->m[0][axis];
    pAxis->y = pMtx->m[1][axis];
    pAxis->z = pMtx->m[2][axis];
}

static inline void SetMtxAxis(nw4r::math::MTX34* pMtx, int axis,
                              const nw4r::math::VEC3* pAxis) {
    pMtx->m[0][axis] = pAxis->x;
    pMtx->m[1][axis] = pAxis->y;
    pMtx->m[2][axis] = pAxis->z;
}

/**
 * @brief Moves a matrix along an axis
 */
static inline void AddMtxTrans(nw4r::math::MTX34* pMtx,
                               const nw4r::math::VEC3* pAxis, f32 scale) {
    pMtx->_03 += pAxis->x * scale;
    pMtx->_13 += pAxis->y * scale;
    pMtx->_23 += pAxis->z * scale;
}

/**
 * @brief Turns a vector around
 */
static inline void Negate(nw4r::math::VEC3* pVec) {
    pVec->x *= -1.0f;
    pVec->y *= -1.0f;
    pVec->z *= -1.0f;
}

static inline void SetModelMtx(RPGrpModel* pModel,
                               const nw4r::math::MTX34* pMtx) {
    if (pModel->GetScnObj() != NULL) {
        pModel->GetScnObj()->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, pMtx);
    }
}

/**
 * @brief Converts between the axes of a joint and those of a part
 *
 * @param axis Kind of joint
 * @param[out] pOut Result
 * @param pIn Matrix to convert
 * @param toPart Whether pIn is the matrix of the joint
 */
static void ConvertAxis(int axis, nw4r::math::MTX34* pOut,
                        const nw4r::math::MTX34* pIn, BOOL toPart) {
    nw4r::math::VEC3 x;
    nw4r::math::VEC3 y;
    nw4r::math::VEC3 z;
    GetMtxAxes(pIn, &x, &y, &z);

    switch (axis) {
    case EAxis_Root:
        if (toPart) {
            Negate(&x);
            SetMtxAxes(pOut, &z, &y, &x);
        } else {
            Negate(&z);
            SetMtxAxes(pOut, &z, &y, &x);
        }
        break;

    case EAxis_Chest:
        if (toPart) {
            SetMtxAxes(pOut, &z, &x, &y);
        } else {
            SetMtxAxes(pOut, &y, &z, &x);
        }
        break;

    case EAxis_ArmL:
    case EAxis_ArmR:
        if (toPart) {
            Negate(&z);
            SetMtxAxes(pOut, &z, &y, &x);
        } else {
            Negate(&x);
            SetMtxAxes(pOut, &z, &y, &x);
        }
        break;

    case EAxis_Leg:
        if (toPart) {
            Negate(&z);
            Negate(&x);
            SetMtxAxes(pOut, &z, &x, &y);
        } else {
            Negate(&x);
            Negate(&y);
            SetMtxAxes(pOut, &y, &z, &x);
        }
        break;

    case EAxis_Ankle:
        if (toPart) {
            Negate(&z);
            SetMtxAxes(pOut, &z, &y, &x);
        } else {
            Negate(&x);
            SetMtxAxes(pOut, &z, &y, &x);
        }
        break;

    case EAxis_GloveL:
        if (toPart) {
            Negate(&x);
            SetMtxAxes(pOut, &x, &z, &y);
        } else {
            Negate(&z);
            SetMtxAxes(pOut, &x, &z, &y);
        }
        break;

    case EAxis_GloveR:
        if (toPart) {
            Negate(&z);
            SetMtxAxes(pOut, &z, &y, &x);
        } else {
            Negate(&x);
            SetMtxAxes(pOut, &x, &z, &y);
        }
        break;
    }

    f32 tz, ty, tx;
    tx = pIn->_03;
    ty = pIn->_13;
    tz = pIn->_23;
    pOut->_03 = tx;
    pOut->_13 = ty;
    pOut->_23 = tz;
}

/**
 * @brief Gets the matrix of a joint of the body with the axes of the parts
 */
inline void RPBoxGlove::GetJointMtx(int joint, nw4r::math::MTX34* pMtx) const {
    if (joint == EJoint_Root) {
        if (mFlags & EFlag_SaveMtx) {
            PSMTXCopy(mRootMtx, *pMtx);
        } else {
            ConvertAxis(EAxis_Root, pMtx, &mRootMtx, TRUE);
        }
    } else {
        ConvertAxis(AXES[joint], pMtx,
                    mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[joint]), TRUE);
    }
}

void RPBoxGlove::StorePose() {
    nw4r::math::MTX34 mtx;

    GetJointMtx(EJoint_Root, &mtx);
    PSMTXCopy(mtx, mpBoxer->mpPosture->mComplementer.mTo);

    GetJointMtx(EJoint_Head, &mtx);
    PSMTXCopy(mtx, mpBoxer->unkE0->mComplementer.mTo);

    GetJointMtx(EJoint_Chest1, &mtx);
    PSMTXCopy(mtx, mpBoxer->unkE4->mComplementer.mTo);

    GetJointMtx(EJoint_Chest2, &mtx);
    PSMTXCopy(mtx, mpBoxer->unkE4->mUpperMtx.mTo);

    GetJointMtx(EJoint_Hip, &mtx);
    PSMTXCopy(mtx, mpBoxer->unkE4->mWaistMtx.mTo);

    for (int i = 0; i < 2; i++) {
        RPBoxArm* pArm = mpBoxer->GetSideArm(i);

        GetJointMtx(i * 3 + EJoint_WristL, &mtx);
        PSMTXCopy(mtx, pArm->mComplementer.mTo);
        GetJointMtx(i * 3 + EJoint_ArmL1, &mtx);
        PSMTXCopy(mtx, pArm->mUpperMtx.mTo);
        GetJointMtx(i * 3 + EJoint_ArmL2, &mtx);
        PSMTXCopy(mtx, pArm->mLowerMtx.mTo);
    }

    for (int i = 0; i < 2; i++) {
        RPBoxLeg* pLeg = mpBoxer->GetSideLeg(i);

        GetJointMtx(i * 3 + EJoint_LegL1, &mtx);
        PSMTXCopy(mtx, pLeg->mThighMtx.mTo);
        GetJointMtx(i * 3 + EJoint_LegL2, &mtx);
        PSMTXCopy(mtx, pLeg->mShinMtx.mTo);
        GetJointMtx(i * 3 + EJoint_AnkleL, &mtx);
        PSMTXCopy(mtx, pLeg->mComplementer.mTo);
    }
}

/**
 * @brief Sets the matrix of a joint from the matrix of a part
 */
inline void RPBoxGlove::SetJointMtx(int joint,
                                    const nw4r::math::MTX34* pMtx) {
    nw4r::math::MTX34 mtx;
    ConvertAxis(AXES[joint], &mtx, pMtx, FALSE);
    PSMTXCopy(mtx, *mpModels[EModel_Body]->ReferWorldMtx(sJointIds[joint]));
}

void RPBoxGlove::ApplyPose() {
    RPBoxBoxer* pBoxer = mpBoxer;

    SetJointMtx(EJoint_Root, &pBoxer->mpPosture->unk34);
    SetJointMtx(EJoint_Chest1, &pBoxer->unkE4->mMtx);
    SetJointMtx(EJoint_Chest2,
                &pBoxer->unkE4->mUpperMtx.mMtx);
    SetJointMtx(EJoint_Hip,
                &pBoxer->unkE4->mWaistMtx.mMtx);

    for (int i = 0; i < 2; i++) {
        RPBoxArm* pArm = pBoxer->GetSideArm(i);
        SetJointMtx(i * 3 + EJoint_WristL, &pArm->mMtx);
        SetJointMtx(i * 3 + EJoint_ArmL1,
                    &pArm->mUpperMtx.mMtx);
        SetJointMtx(i * 3 + EJoint_ArmL2,
                    &pArm->mLowerMtx.mMtx);
    }

    for (int i = 0; i < 2; i++) {
        RPBoxLeg* pLeg = pBoxer->GetSideLeg(i);
        SetJointMtx(i * 3 + EJoint_LegL1,
                    &pLeg->mThighMtx.mMtx);
        SetJointMtx(i * 3 + EJoint_LegL2,
                    &pLeg->mShinMtx.mMtx);
        SetJointMtx(i * 3 + EJoint_AnkleL, &pLeg->mMtx);
    }
}

// NOTE: The original has a function here that the linker stripped. Only the
// place of the constant for unsigned conversions in .sdata2 is known. The name
// and the code are guesses.
f32 RPBoxGloveStripped(u16 length) {
    return length;
}

void RPBoxGlove::EditWorldMtx(RPGrpModel* pModel) {
    if (sState == EState_Motion) {
        return;
    }

    if (pModel == mpModels[EModel_Body]) {
        ApplyPose();
    } else if (pModel == mpModels[EModel_GloveL] ||
               pModel == mpModels[EModel_GloveR]) {
        BOOL isLeft = pModel == mpModels[EModel_GloveL];

        switch (mType) {
        case EType_Glove: {
            nw4r::math::MTX34* pFist = pModel->ReferWorldMtx(
                sJointIds[isLeft ? EJoint_GloveFistL : EJoint_GloveFistR]);
            nw4r::math::VEC3 y;
            GetMtxAxis(pFist, 1, &y);

            nw4r::math::MTX34* pWrist = pModel->ReferWorldMtx(
                sJointIds[isLeft ? EJoint_GloveWristL : EJoint_GloveWristR]);
            nw4r::math::VEC3 x = mpBoxer->mpArms[!isLeft]->mElbowDir;
            Negate(&x);
            SetMtxAxis(pWrist, 0, &x);
            SetMtxAxis(pWrist, 1, &y);
            RPUtlDohMath::MTX34Normalize(pWrist, pWrist,
                                         RPUtlDohMath::AxisOrder_XY);
            break;
        }

        case EType_Mitt: {
            nw4r::math::MTX34 rot;
            PSMTXRotRad(rot, 'z',
                        NW4R_MATH_PI *
                            (0.2128f *
                             mpBoxer->mpArms[!isLeft]->GetBlendArmRatio()));
            nw4r::math::MTX34* pFinger = pModel->ReferWorldMtx(
                sJointIds[isLeft ? EJoint_MittFingerL : EJoint_MittFingerR]);
            PSMTXConcat(*pFinger, rot, *pFinger);
            break;
        }
        }
    }
}

void RPBoxGlove::EditJointWorldMtx(RPGrpModel* pModel, u16 joint,
                                   nw4r::math::MTX34* pMtx) {
    if (pModel != mpModels[EModel_Body]) {
        return;
    }

    switch (sState) {
    case EState_Motion:
        if (joint == sJointIds[EJoint_Root]) {
            if (mFlags & EFlag_SaveMtx) {
                PSMTXCopy(mpBoxer->mpPosture->unk34, *pMtx);
            }
            pModel->SetCallbackJointIndex(sJointIds[EJoint_Chest1]);
        }
        break;

    case EState_Draw:
        if (joint == sJointIds[EJoint_Root]) {
            if (mFlags & EFlag_PostureMtx) {
                ConvertAxis(EAxis_Root, pMtx, &mpBoxer->mpPosture->unk34,
                            FALSE);
            }
            pModel->SetCallbackJointIndex(sJointIds[EJoint_Head]);
        } else if (joint == sJointIds[EJoint_Head]) {
            ConvertAxis(AXES[EJoint_Chest1], pMtx, &mpBoxer->unkE0->mMtx,
                        FALSE);
        }
        break;
    }
}

void RPBoxGlove::EditJointLocalMtx(RPGrpModel* pModel, u16 joint,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* /* pScale */) {
    if (pModel != mpModels[EModel_Body]) {
        return;
    }

    switch (sState) {
    case EState_Motion:
        if (joint == sJointIds[EJoint_Root]) {
            if (mFlags & EFlag_PostureMtx) {
                PSMTXConcat(mpBoxer->mpPosture->unk94, *pMtx, *pMtx);
            }
            PSMTXCopy(*pMtx, mRootMtx);
            mRootMtx._13 -= mpBoxer->mpPosture->GetRigidHeight();
        } else if (joint == sJointIds[EJoint_Chest1]) {
            if (mFlags & EFlag_SaveMtx) {
                nw4r::math::MTX34 mtx = mpBoxer->unkE4->mHipMtx;
                mtx._02 = RPUtlDohMath::AXIS_ZP.x;
                mtx._12 = RPUtlDohMath::AXIS_ZP.y;
                mtx._22 = RPUtlDohMath::AXIS_ZP.z;
                RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                             RPUtlDohMath::AxisOrder_YZ);
                ConvertAxis(AXES[EJoint_Chest1], &mtx, &mtx, FALSE);
                PSMTXConcat(mtx, *pMtx, *pMtx);
                *pMtx = mtx;
            }
        }
        break;
    }
}

void RPBoxGlove::GetChestMtx(nw4r::math::MTX34* pMtx) const {
    PSMTXCopy(*mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Chest2]),
              *pMtx);

    nw4r::math::VEC3 x;
    nw4r::math::VEC3 z;
    GetMtxAxes(mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Root]), &x,
               NULL, &z);
    nw4r::math::VEC3Scale(&z, &z, -1.0f);
    SetMtxAxes(pMtx, NULL, &z, &x);
    RPUtlDohMath::MTX34Normalize(pMtx, pMtx, RPUtlDohMath::AxisOrder_XY);
}

void RPBoxGlove::GetHandMtx(int side, nw4r::math::MTX34* pMtx) const {
    if (mType == EType_Glove) {
        int axis = side == 0 ? EAxis_GloveL : EAxis_GloveR;
        ConvertAxis(axis, pMtx,
                    mpModels[side + EModel_GloveL]->GetScnObj()->GetMtxPtr(
                        nw4r::g3d::ScnObj::MTX_LOCAL),
                    TRUE);

        const nw4r::math::MTX34* pFist =
            mpModels[side + EModel_GloveL]->GetWorldMtxPtr(
                sJointIds[side == 0 ? EJoint_GloveFistL : EJoint_GloveFistR]);
        nw4r::math::VEC3 pos;
        GetMtxAxis(pFist, 3, &pos);
        SetMtxAxis(pMtx, 3, &pos);
    } else if (mType == EType_Mitt) {
        PSMTXCopy(*mpModels[side + EModel_GloveL]->GetWorldMtxPtr(
                      sJointIds[side == 0 ? EJoint_MittFistL
                                          : EJoint_MittFistR]),
                  *pMtx);
    }
}

void RPBoxGlove::GetMtx(nw4r::math::MTX34* pMtx) const {
    PSMTXCopy(*mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Head] + 1),
              *pMtx);
}

void RPBoxGlove::GetHeadMtx(nw4r::math::MTX34* pMtx) const {
    ConvertAxis(EAxis_Chest, pMtx,
                mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Head] + 1),
                TRUE);

    f32 height = 2.5f;
    nw4r::math::VEC3 y;
    GetMtxAxis(pMtx, 1, &y);
    pMtx->_03 += y.x * height;
    pMtx->_13 += y.y * height;
    pMtx->_23 += y.z * height;
}

// NOTE: The original loads mpBoxer two instructions earlier. Tried: locals for
// the boxer, the matrix and the size, in other orders, an accessor, const,
// inline helpers for the scale and for the whole matrix.
void RPBoxGlove::DrawShadow() {
    RPBoxPosture* pPosture = mpBoxer->mpPosture;

    nw4r::math::MTX34 mtx;
    PSMTXScale(mtx, 50.0f, 1.0f, 50.0f);
    PSMTXTransApply(mtx, mtx, pPosture->unk34._03,
                    0.05f + mpBoxer->GetFloorHeight(), pPosture->unk34._23);
    mpShadowTexture->DrawQuad(mtx, mShadowColor);
}

// NOTE: Only registers differ, the first three locals are below the loop
// counter in the original. An inline member for the loop body, with the locals as
// parameters, gives these registers but reads alpha too early. Tried: other
// declaration orders and types, alpha by reference, inlines for parts of it, the
// whole loop as an inline member, const, and helpers that set alpha (75 forms).
void RPBoxGlove::UserDraw() {
    BOOL isOwnView = mpBoxer->IsOwnView();
    BOOL isXluSnap = mpBoxer->IsXluSnap();
    BOOL isBodyVisible = mpBoxer->IsBodyVisible();

    u8 alpha;
    mpBoxer->mpCamera->GetBoxerAlpha(&alpha);
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathXluSnap()
        ->SetAlpha(alpha);

    for (int i = 0; i <= EModel_GloveR; i++) {
        BOOL isSnap;
        BOOL isXlu = FALSE;
        BOOL isVisible = TRUE;

        if (isOwnView) {
            if (!isBodyVisible && static_cast<u32>(i) <= EModel_Body &&
                RPBoxScene::GetInstance()->mIsXluSnap) {
                isVisible = FALSE;
            }

            isSnap = TRUE;
            if (i > EModel_Body) {
                BOOL isHand = i > EModel_Body &&
                              mpBoxer->IsHandVisible(i - EModel_GloveL);
                if (!isHand) {
                    isSnap = FALSE;
                }
            }

            if (isXluSnap && alpha < 255 && isSnap) {
                isXlu = TRUE;
            }
        }

        mpModels[i]->SetDrawGroup(isXlu);
        mpModels[i]->SetVisible(isVisible);
    }
}

void RPBoxGlove::StoreReplay(u16 index) {
    mpModels[EModel_Body]->GetRecord()->SetRecord(index);

    switch (mType) {
    case EType_Glove:
    case EType_Mitt:
        mpModels[EModel_GloveL]->GetRecord()->SetRecord(index);
        mpModels[EModel_GloveR]->GetRecord()->SetRecord(index);
        break;
    case EType_Hand:
        break;
    }

    mpExpressions[index] =
        RPSysKokeshiManager::GetExpression(mpModels[EModel_Head]);
}

void RPBoxGlove::ApplyReplay(f32 index) {
    mpModels[EModel_Body]->GetRecord()->SetPlay(index);

    switch (mType) {
    case EType_Glove:
    case EType_Mitt:
        mpModels[EModel_GloveL]->GetRecord()->SetPlay(index);
        mpModels[EModel_GloveR]->GetRecord()->SetPlay(index);
        break;
    case EType_Hand:
        break;
    }

    RPSysKokeshiManager::ChangeExpression(
        mpModels[EModel_Head],
        static_cast<RFLExpression>(mpExpressions[static_cast<int>(index)]));
}

void RPBoxGlove::Calc() {
    if (!RPBoxScene::GetInstance()->GetMain()->IsReplay()) {
        if (mFaceTimer > 0.0f) {
            mFaceTimer -= RP_DEBUG_STUB_7::GetFrameStep();
            if (mFaceTimer <= 0.0f) {
                mpFaceChanger->SetExpression(RFLExp_Normal);
                mFaceTimer = 0.0f;
            }
        }

        RFLExpression expression = RFLExp_Normal;
        u16 frames = 0;
        if (mpBoxer->IsAction(8) || mpBoxer->IsAction(29)) {
            expression = RFLExp_Blink;
            frames = 1;
        } else if (mpBoxer->IsAction(13) || mpBoxer->IsAction(37)) {
            expression = RFLExp_Blink;
            f32 r = 8.0f * RPUtlRandom::getF32();
            frames = 20.0f + r;
        }

        if (frames != 0) {
            mpFaceChanger->SetExpression(expression);
            mFaceTimer = frames;
        }
        mpFaceChanger->Calc();
    }

    sState = EState_Draw;
    mpShadowTexture->ResetList();
    for (int i = 0; i <= EModel_Body; i++) {
        mpShadowTexture->AddModel(mpModels[i], 1.0f);
    }

    mpModels[EModel_Body]->SetCallback(this);
    SetModelMtx(mpModels[EModel_Body], &mpBoxer->mMtx);
    mpModels[EModel_Body]->SetCallbackJointIndex(sJointIds[EJoint_Root]);
    mpModels[EModel_Body]->Calc();
    RP_DEBUG_STUB_7::AddModel(mpModels[EModel_Body]);

    SetModelMtx(mpModels[EModel_Head], mpModels[EModel_Body]->GetWorldMtxPtr(
                                           sJointIds[EJoint_Head] + 1));
    mpModels[EModel_Head]->Calc();
    RP_DEBUG_STUB_7::AddModel(mpModels[EModel_Head]);

    switch (mType) {
    case EType_Glove:
    case EType_Mitt:
        for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
            nw4r::math::MTX34 mtx = *mpModels[EModel_Body]->GetWorldMtxPtr(
                sJointIds[i == EModel_GloveL ? EJoint_WristL : EJoint_WristR]);
            SetModelMtx(mpModels[i], &mtx);
            mpModels[i]->SetBaseScale(1.0f);
            mpModels[i]->Calc();
            mpShadowTexture->AddModel(mpModels[i], 1.0f);
            RP_DEBUG_STUB_7::AddModel(mpModels[i]);
        }
        break;

    case EType_Hand:
        for (int i = EModel_HandL; i <= EModel_HandR; i++) {
            nw4r::math::MTX34 mtx = *mpModels[EModel_Body]->GetWorldMtxPtr(
                sJointIds[i == EModel_HandL ? EJoint_WristL : EJoint_WristR]);
            SetModelMtx(mpModels[i], &mtx);
            mpModels[i]->Calc();
            mpShadowTexture->AddModel(mpModels[i], 1.0f);
            RP_DEBUG_STUB_7::AddModel(mpModels[i]);
        }
        break;
    }

    if (RPBoxScene::GetInstance()->IsEvenFrame(mpBoxer->unk18)) {
        mpShadowTexture->SHORT_0x70 |= 0x10;
    } else {
        mpShadowTexture->SHORT_0x70 &= ~0x10;
    }
}

// NOTE: Only registers differ, in the lookup of PUNCH_ANMS. Tried: locals for
// the index parts in other orders, a pointer to the row, inline accessors, and
// the whole lookup in an inline function.
void RPBoxGlove::CalcMotion() {
    mColor = 0;
    switch (mType) {
    case EType_Glove:
        mColor = mpBoxer->unk18 != 0;
        if (mpBoxer->mModeFlags & RPBoxBoxer::EFlag_5) {
            mColor = mpBoxer->mpCtrl->GetPlayer();
        } else if (RPBoxScene::GetInstance()
                       ->GetObjManager()
                       ->GetMiiManager()
                       ->IsChampion(unk28) ||
                   mpBoxer->mModeFlags & (1 << 10)) {
            mColor = 4;
        }
        break;
    case EType_Mitt:
        break;
    }

    sState = EState_Motion;

    RPGrpModel* pModel = mpModels[EModel_Body];
    if (pModel != NULL) {
        RPBoxBlendMgr* pBlendMgr = mpBoxer->mpBlendMgr;

        if (mpBoxer->mpBlendMgr->IsStart()) {
            u16 flags = 0;
            u16 length = 12;
            int anm = -1;

            switch (pBlendMgr->GetMotion()) {
            case RPBoxBlendMgr::EMotion_1:
            case RPBoxBlendMgr::EMotion_2:
                flags |= EFlag_PostureMtx;
                anm = 2;
                break;
            case RPBoxBlendMgr::EMotion_3:
                anm = 1;
                break;
            case RPBoxBlendMgr::EMotion_11:
                anm = 3;
                break;
            case RPBoxBlendMgr::EMotion_5:
                anm = 0;
                break;
            case RPBoxBlendMgr::EMotion_6:
                length = 20;
                anm = BALL_ANMS[mpBoxer->mpBallManager->mMotion];
                break;
            case RPBoxBlendMgr::EMotion_7:
                length = 20;
                anm = SANDBAG_ANMS[mpBoxer->mpSandbag->mGuideMgr.GetState()];
                break;
            case RPBoxBlendMgr::EMotion_8:
                flags |= EFlag_SaveMtx;
                length = 8;
                int hit = mpBoxer->unk3D4;
                anm = PUNCH_ANMS[mpBoxer->mpArms[hit]->mPunch.mKind]
                                [((mpBoxer->mModeFlags >> 6) & 1) ^ 1][hit];
                break;
            case RPBoxBlendMgr::EMotion_9:
                anm = 3;
                if (mpBoxer->mNo == 2) {
                    anm = 6;
                }
                length = 20;
                break;
            case RPBoxBlendMgr::EMotion_10:
                anm = 4;
                break;
            case RPBoxBlendMgr::EMotion_12:
            case RPBoxBlendMgr::EMotion_13:
                anm = -1;
                break;
            }

            if (anm != -1) {
                mFlags = flags;
                mPrevAnm = mAnm;
                mAnm = anm;

                pModel->GetModelAnm()->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, 1,
                                                      0);
                pModel->GetModelAnm()->SetBlendAnm(RPGrpModelAnm::Anm_Chr, 0,
                                                   mAnm);

                if (mAnm == mPrevAnm || mPrevAnm == -1) {
                    mPrevAnm = -1;
                    mBlendFrame = -1.0f;
                } else {
                    pModel->GetModelAnm()->SetBlendAnm(RPGrpModelAnm::Anm_Chr,
                                                       1, mPrevAnm);
                    mPrevFrame = pModel->GetModelAnm()->GetFrame(
                        RPGrpModelAnm::Anm_Chr, mPrevAnm);
                    mBlendFrame = 0.0f;
                    mBlendLength = length;
                }

                mpBoxer->mpBlendMgr->SetLength(
                    pModel->GetModelAnm()->GetNumFrame(RPGrpModelAnm::Anm_Chr,
                                                       mAnm));
            }
        } else if (pBlendMgr->GetState() == RPBoxBlendMgr::EState_End) {
            mAnm = mPrevAnm = -1;
        }

        f32 ratio = 1.0f;
        if (-1.0f != mBlendFrame) {
            mBlendFrame += 1.0f;
            if (mBlendFrame >= mBlendLength) {
                mBlendFrame = -1.0f;
                mBlendLength = 0;
            } else {
                ratio = mBlendFrame / mBlendLength;
            }
        }

        if (mAnm != -1) {
            pModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr, mAnm,
                                            mpBoxer->mpBlendMgr->GetFrame());
        }
        if (mPrevAnm != -1) {
            pModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Chr, mPrevAnm,
                                            mPrevFrame + mBlendFrame);
        }
        pModel->GetModelAnm()->SetBlendWeight(RPGrpModelAnm::Anm_Chr, 0, ratio,
                                              0);
        pModel->GetModelAnm()->SetBlendWeight(RPGrpModelAnm::Anm_Chr, 1,
                                              1.0f - ratio, 0);

        pModel->SetCallbackJointIndex(sJointIds[EJoint_Root]);
        pModel->SetCallback(this);
        SetModelMtx(pModel, &mpBoxer->mMtx);
        pModel->Calc();
        StorePose();
    }

    switch (mType) {
    case EType_Glove: {
        f32 stamina = mpBoxer->mpStamina->GetSmoothSq();
        f32 t = -stamina * (stamina - 2.0f);
        f32 frame = RPBoxLerp(t, 0.0f, 1.0f);
        u32 isGym = (mpBoxer->mModeFlags >> 5) & 1;
        u8 anm = isGym ? 3 : (mpBoxer->unk18 != 0);

        switch (mColor) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (isGym) {
                frame = mpBoxer->mpCtrl->GetPlayer();
            }
            break;
        case 4:
            anm = 2;
            break;
        }

        for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
            if (mpModels[i] != NULL) {
                for (int j = 0; j < 4; j++) {
                    mpModels[i]->GetModelAnm()->Cancel(
                        RPGrpModelAnm::Anm_Clr, static_cast<u8>(j));
                }
                mpModels[i]->GetModelAnm()->Start(RPGrpModelAnm::Anm_Clr, anm);
                mpModels[i]->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr,
                                                     anm, frame);
            }
        }
        break;
    }
    case EType_Mitt:
        break;
    }
}

void RPBoxGlove::Reset() {
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->GetDrawPathShadowTexture()
        ->SetTexture(mpShadowTexture);

    mAnm = mPrevAnm = -1;
    mBlendFrame = -1.0f;
    mBlendLength = 0;
    mPrevFrame = 0.0f;
    mFlags = 0;

    BOOL isBoxer = mpBoxer->mNo != 2;
    if (isBoxer) {
        if (mpBoxer->mIsPlayer) {
            unk28 = mpBoxer->mpCtrl->GetPlayer();
        } else {
            unk28 = 4;
        }
    } else {
        unk28 = RPBoxMiiManager::ENTRY_TRAINER;
    }

    RPBoxScene::GetInstance()->GetObjManager()->GetMiiManager()->GetModels(
        unk28, mpModels);
    if (RPBoxScene::GetInstance()
            ->GetObjManager()
            ->GetMiiManager()
            ->IsLeftHanded(unk28)) {
        RPBoxBoxer::View view = mpBoxer->GetView();
        view.flags |= RPBoxBoxer::EFlag_LeftHand;
        mpBoxer->SetView(view);
    }

    mpFaceChanger->SetModel(mpModels[EModel_Head]);

    for (int i = 0; i < EJoint_Max; i++) {
        switch (i) {
        case EJoint_Root:
        case EJoint_Chest1:
        case EJoint_Chest2:
        case EJoint_ArmL1:
        case EJoint_ArmL2:
        case EJoint_WristL:
        case EJoint_ArmR1:
        case EJoint_ArmR2:
        case EJoint_WristR:
        case EJoint_Head:
        case EJoint_Hip:
        case EJoint_LegL1:
        case EJoint_LegL2:
        case EJoint_AnkleL:
        case EJoint_LegR1:
        case EJoint_LegR2:
        case EJoint_AnkleR:
            sJointIds[i] =
                mpModels[EModel_Body]->GetJointIndex(sJointNames[i]);
            break;
        case EJoint_GloveFistL:
        case EJoint_GloveWristL:
            if (isBoxer) {
                sJointIds[i] =
                    mpModels[EModel_GloveL]->GetJointIndex(sJointNames[i]);
            }
            break;
        case EJoint_GloveFistR:
        case EJoint_GloveWristR:
            if (isBoxer) {
                sJointIds[i] =
                    mpModels[EModel_GloveR]->GetJointIndex(sJointNames[i]);
            }
            break;
        case EJoint_MittFistL:
        case EJoint_MittFingerL:
            if (!isBoxer) {
                sJointIds[i] =
                    mpModels[EModel_GloveL]->GetJointIndex(sJointNames[i]);
            }
            break;
        case EJoint_MittFistR:
        case EJoint_MittFingerR:
            if (!isBoxer) {
                sJointIds[i] =
                    mpModels[EModel_GloveR]->GetJointIndex(sJointNames[i]);
            }
            break;
        }
    }

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i]->SetDrawScene(0);
    }

    if (isBoxer) {
        mType = EType_Glove;
    } else if (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
               RPBoxMain::EMode_Mitt) {
        mType = EType_Mitt;
    } else {
        mType = EType_Hand;
    }

    for (int i = 0; i < EModel_Max; i++) {
        if (mpModels[i] != NULL) {
            mpModels[i]->SetUnk3(13);
            mpModels[i]->SetUnk4(12);
        }
    }

    for (int i = 0; i < 30; i++) {
        mpModels[EModel_Body]->GetModelAnm()->Cancel(RPGrpModelAnm::Anm_Chr, i);
    }

    mpModels[EModel_Body]->GetRecord()->Clear();
    for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
        mpModels[i]->GetRecord()->Clear();
    }

    PSMTXIdentity(mRootMtx);
    mFaceTimer = 0.0f;
    mpFaceChanger->SetExpression(RFLExp_Normal);

    for (int i = 0; i < RPBoxReplay::FRAME_MAX; i++) {
        mpExpressions[i] = 0;
    }

    if (!(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_5)) {
        GXColor color = SHADOW_COLOR;
        mShadowColor = color;
    } else {
        GXColor color = GYM_SHADOW_COLOR;
        mShadowColor = color;
    }
}

void RPBoxGlove::LoadResource() {
    RPGrpModelResManager* pResManager = RPGrpModelResManager::GetCurrent();

    if (mpBoxer->mNo != 2) {
        RPGrpHandle handle = pResManager->CreateData(
            RPGrpModelResManager::Type_ResFile,
            RPBoxScene::GetCommonFile("G3D/box_glove.brres"), 0);

        for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
            RPGrpModel* pModel = RPGrpModel::Construct(
                handle, sGloveNames[i - EModel_GloveL], 3, 0, 0x108);
            mpModels[i] = pModel;
            pModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Clr, 4);
            for (int j = 0; j < 4; j++) {
                pModel->GetModelAnm()->RegistFromResFile(
                    RPGrpModelAnm::Anm_Clr, static_cast<u8>(j), handle,
                    sGloveAnmNames[j]);
            }
        }
    } else {
        RPGrpHandle handle = pResManager->CreateData(
            RPGrpModelResManager::Type_ResFile,
            RPBoxScene::GetCommonFile("G3D/box_mitt.brres"), 0);

        for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
            mpModels[i] = RPGrpModel::Construct(
                handle, sMittNames[i - EModel_GloveL], 3, 0, 0);
        }
    }

    for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
        mpModels[i]->SetCallback(this);
        mpModels[i]->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
        mpModels[i]->CreateRecord(RPBoxReplay::FRAME_MAX);
    }
}

void RPBoxGlove::Stub_802E58DC() {}

RPBoxGlove::~RPBoxGlove() {}

RPBoxGlove::RPBoxGlove(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), mpFaceChanger(NULL), unk28(0), mpExpressions(NULL),
      mShadowColor((GXColor){128, 128, 128, 255}) {

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i] = NULL;
    }

    mpShadowTexture = new RPGrpShadowTexture(200, 1, 6);
    mpShadowTexture->InitList();
    mpShadowTexture->SetDir(nw4r::math::VEC3(0.0f, -1.0f, 0.0f));
    mpShadowTexture->SHORT_0x70 |= 0x2;
    mpShadowTexture->setAdjust(1.5f);

    EGG::ShadowTexture::Blur blur0 = mpShadowTexture->mBlur0;
    EGG::ShadowTexture::Blur blur1 = mpShadowTexture->mBlur1;
    blur0.radius = 0.5f;
    mpShadowTexture->SetBlur0(blur0);
    blur1.radius = 2.0f;
    mpShadowTexture->SetBlur1(blur1);

    mpFaceChanger = new RPSportsFaceChanger();
    mpExpressions = new u8[RPBoxReplay::FRAME_MAX];
}

void RPBoxGlove::ReferViewMtx(RPGrpModel* /* pModel */) {}
