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
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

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

/**
 * @brief Animations of the body, in the order of RPBoxMiiManager
 */
enum EAnm {
    EAnm_Wait,
    EAnm_Down1,
    EAnm_Down2,
    EAnm_PoseWait,
    EAnm_PoseWalk,

    // Trainer
    EAnm_TrainerNob,
    EAnm_TrainerWait,
    EAnm_TrainerWeave,
    EAnm_TrainerShadow,
    EAnm_Throw1C,
    EAnm_Throw1R1,
    EAnm_Throw1R2,
    EAnm_Throw1L1,
    EAnm_Throw1L2,
    EAnm_Throw2L,
    EAnm_Throw2R,

    // Punches of a boxer whose main hand is the right one. L and R at the end
    // is the arm that hits.
    EAnm_RightJab,
    EAnm_RightStraightL,
    EAnm_RightStraightR,
    EAnm_RightUpperL,
    EAnm_RightUpperR,
    EAnm_RightHookL,
    EAnm_RightHookR,

    // Same, for the left main hand
    EAnm_LeftJab,
    EAnm_LeftStraightL,
    EAnm_LeftStraightR,
    EAnm_LeftUpperL,
    EAnm_LeftUpperR,
    EAnm_LeftHookL,
    EAnm_LeftHookR,

    EAnm_Max
};

/**
 * @brief Color animations of the gloves
 */
enum EGloveAnm {
    EGloveAnm_Blue,
    EGloveAnm_Red,
    EGloveAnm_White, //!< Champion
    EGloveAnm_Gym,   //!< One frame per player

    EGloveAnm_Max
};

//! Axes of each joint
static const int AXES[] = {
    EAxis_Root,  EAxis_Chest, EAxis_Chest, EAxis_ArmL, EAxis_ArmL, EAxis_ArmL,
    EAxis_ArmR,  EAxis_ArmR,  EAxis_ArmR,  EAxis_Chest, EAxis_Leg, EAxis_Leg,
    EAxis_Leg,   EAxis_Ankle, EAxis_Leg,   EAxis_Leg,  EAxis_Ankle, EAxis_Root};

//! Animation of the thrower for each motion of RPBoxBallManager
static const int BALL_ANMS[] = {
    EAnm_TrainerWait, EAnm_Throw1L2, EAnm_Throw1L1, EAnm_Throw1C,
    EAnm_Throw1R1,    EAnm_Throw1R2, EAnm_Throw2L,  EAnm_Throw2R};
//! Animation of the trainer for each state of RPBoxSandbag
static const int SANDBAG_ANMS[] = {EAnm_TrainerWait, EAnm_TrainerNob,
                                   EAnm_TrainerWeave, EAnm_TrainerShadow};
//! Animation of each kind of punch, for the main hand and the arm that hits.
//! The main hand has no jab (-1).
static const s16 PUNCH_ANMS[][2][2] = {
    {{-1, EAnm_LeftJab}, {EAnm_RightJab, -1}},
    {{EAnm_LeftStraightL, EAnm_LeftStraightR},
     {EAnm_RightStraightL, EAnm_RightStraightR}},
    {{EAnm_LeftStraightL, EAnm_LeftStraightR},
     {EAnm_RightStraightL, EAnm_RightStraightR}},
    {{EAnm_LeftUpperL, EAnm_LeftUpperR}, {EAnm_RightUpperL, EAnm_RightUpperR}},
    {{EAnm_LeftHookL, EAnm_LeftHookR}, {EAnm_RightHookL, EAnm_RightHookR}},
    {{EAnm_RightJab, EAnm_RightJab}, {EAnm_RightJab, EAnm_RightJab}}};

static const char* sGloveNames[] = {"box_glove_L", "box_glove_R"};
static const char* sGloveAnmNames[EGloveAnm_Max] = {
    "box_glove_blue", "box_glove_red", "box_glove_white", "box_glove_gym"};
static const char* sMittNames[] = {"box_mitt_L", "box_mitt_R"};

static const char* sJointNames[EJoint_Max] = {
    "skl_root", "chest1",   "chest2",  "arm_l1",  "arm_l2",
    "wrist_l",  "arm_r1",   "arm_r2",  "wrist_r", "head",
    "hip",      "leg_l1",   "leg_l2",  "ankle_l", "leg_r1",
    "leg_r2",   "ankle_r",  "L_fist",  "L_wrist", "R_fist",
    "R_wrist",  "L_fist",   "L_finger", "R_fist", "R_finger"};

//! Index of each joint in its model, shared by all boxers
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
 * Swaps the columns, and turns some of them around. The position is copied.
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

    // Reorder the axes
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

    // Copy the position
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
        if (mFlags & EFlag_OnPosture) {
            PSMTXCopy(mRootMtx, *pMtx);
        } else {
            ConvertAxis(EAxis_Root, pMtx, &mRootMtx, TRUE);
        }
    } else {
        ConvertAxis(AXES[joint], pMtx,
                    mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[joint]),
                    TRUE);
    }
}

/**
 * @brief Copies the pose of the animation to the parts of the boxer
 *
 * RPBoxBlendMgr decides how much of it the parts use.
 */
void RPBoxGlove::StorePose() {
    nw4r::math::MTX34 mtx;

    GetJointMtx(EJoint_Root, &mtx);
    PSMTXCopy(mtx, mpBoxer->mpPosture->mComplementer.mTo);

    GetJointMtx(EJoint_Head, &mtx);
    PSMTXCopy(mtx, mpBoxer->mpHead->mComplementer.mTo);

    GetJointMtx(EJoint_Chest1, &mtx);
    PSMTXCopy(mtx, mpBoxer->mpBody->mComplementer.mTo);

    GetJointMtx(EJoint_Chest2, &mtx);
    PSMTXCopy(mtx, mpBoxer->mpBody->mUpperMtx.mTo);

    GetJointMtx(EJoint_Hip, &mtx);
    PSMTXCopy(mtx, mpBoxer->mpBody->mWaistMtx.mTo);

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

/**
 * @brief Copies the final pose of the parts to the body model
 *
 * EditJointWorldMtx has already set the head joint.
 */
void RPBoxGlove::ApplyPose() {
    RPBoxBoxer* pBoxer = mpBoxer;

    SetJointMtx(EJoint_Root, &pBoxer->mpPosture->mBaseMtx);
    SetJointMtx(EJoint_Chest1, &pBoxer->mpBody->mMtx);
    SetJointMtx(EJoint_Chest2,
                &pBoxer->mpBody->mUpperMtx.mMtx);
    SetJointMtx(EJoint_Hip,
                &pBoxer->mpBody->mWaistMtx.mMtx);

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

// MATCH: The original has a function here that the linker stripped. Its name
// and its code are guesses. It keeps the place of a constant in .sdata2.
f32 RPBoxGloveStripped(u16 length) {
    return length;
}

/**
 * @brief Poses a model for drawing, after its joints are calculated
 *
 * The body gets the pose of the parts, the wrist of a glove points away from
 * the elbow, and the fingers of a mitt turn while the mitt rests. In a replay
 * the recorded matrices replace the result.
 */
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

/**
 * @brief Moves the root joint and the head joint of the body
 *
 * Runs for one joint at a time. The joints below it follow the new matrix. The
 * root chooses the next joint: the chest for EditJointLocalMtx in a motion, and
 * the head for drawing.
 */
void RPBoxGlove::EditJointWorldMtx(RPGrpModel* pModel, u16 joint,
                                   nw4r::math::MTX34* pMtx) {
    if (pModel != mpModels[EModel_Body]) {
        return;
    }

    switch (sState) {
    case EState_Motion:
        if (joint == sJointIds[EJoint_Root]) {
            if (mFlags & EFlag_OnPosture) {
                PSMTXCopy(mpBoxer->mpPosture->mBaseMtx, *pMtx);
            }
            pModel->SetCallbackJointIndex(sJointIds[EJoint_Chest1]);
        }
        break;

    case EState_Draw:
        if (joint == sJointIds[EJoint_Root]) {
            if (mFlags & EFlag_PostureRoot) {
                ConvertAxis(EAxis_Root, pMtx, &mpBoxer->mpPosture->mBaseMtx,
                            FALSE);
            }
            pModel->SetCallbackJointIndex(sJointIds[EJoint_Head]);
        } else if (joint == sJointIds[EJoint_Head]) {
            ConvertAxis(AXES[EJoint_Chest1], pMtx, &mpBoxer->mpHead->mMtx,
                        FALSE);
        }
        break;
    }
}

/**
 * @brief Keeps the root matrix of the animation, and puts the chest on the hips
 * of the boxer for EFlag_OnPosture
 */
void RPBoxGlove::EditJointLocalMtx(RPGrpModel* pModel, u16 joint,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* /* pScale */) {
    if (pModel != mpModels[EModel_Body]) {
        return;
    }

    switch (sState) {
    case EState_Motion:
        if (joint == sJointIds[EJoint_Root]) {
            if (mFlags & EFlag_PostureRoot) {
                PSMTXConcat(mpBoxer->mpPosture->unk94, *pMtx, *pMtx);
            }
            PSMTXCopy(*pMtx, mRootMtx);
            mRootMtx._13 -= mpBoxer->mpPosture->GetRigidHeight();
        } else if (joint == sJointIds[EJoint_Chest1]) {
            if (mFlags & EFlag_OnPosture) {
                nw4r::math::MTX34 mtx = mpBoxer->mpBody->mHipMtx;
                mtx._02 = RPUtlDohMath::AXIS_ZP.x;
                mtx._12 = RPUtlDohMath::AXIS_ZP.y;
                mtx._22 = RPUtlDohMath::AXIS_ZP.z;
                RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                             RPUtlDohMath::AxisOrder_YZ);
                ConvertAxis(AXES[EJoint_Chest1], &mtx, &mtx, FALSE);
                // Has no effect, the next line replaces the result
                PSMTXConcat(mtx, *pMtx, *pMtx);
                *pMtx = mtx;
            }
        }
        break;
    }
}

/**
 * @brief Gets the matrix of the chest, but turned like the root joint
 *
 * X points up along the chest, Y to the right side of the boxer and Z to its
 * front.
 */
void RPBoxGlove::GetChestMtx(nw4r::math::MTX34* pMtx) const {
    PSMTXCopy(*mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Chest2]),
              *pMtx);

    nw4r::math::VEC3 x;
    nw4r::math::VEC3 z;
    GetMtxAxes(mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Root]),
               &x, NULL, &z);
    nw4r::math::VEC3Scale(&z, &z, -1.0f);
    SetMtxAxes(pMtx, NULL, &z, &x);
    RPUtlDohMath::MTX34Normalize(pMtx, pMtx, RPUtlDohMath::AxisOrder_XY);
}

/**
 * @brief Gets the matrix of a glove or a mitt
 *
 * The right glove has the axes of the arm (RPBoxArm::mMtx), the left one has
 * others. A mitt has those of its fist joint.
 *
 * @param side Side, 0 for left
 * @param[out] pMtx Matrix, not set for bare hands
 */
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

/**
 * @brief Gets the matrix of the joint that carries the head model
 *
 * Its Y axis points to the front.
 */
void RPBoxGlove::GetHeadModelMtx(nw4r::math::MTX34* pMtx) const {
    PSMTXCopy(
        *mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Head] + 1),
        *pMtx);
}

/**
 * @brief Gets the matrix of the head with the axes of the parts, moved up from
 * the joint that carries the head model
 */
void RPBoxGlove::GetHeadMtx(nw4r::math::MTX34* pMtx) const {
    ConvertAxis(
        EAxis_Chest, pMtx,
        mpModels[EModel_Body]->GetWorldMtxPtr(sJointIds[EJoint_Head] + 1),
        TRUE);

    f32 height = 2.5f;
    nw4r::math::VEC3 y;
    GetMtxAxis(pMtx, 1, &y);
    pMtx->_03 += y.x * height;
    pMtx->_13 += y.y * height;
    pMtx->_23 += y.z * height;
}

/**
 * @brief Draws the shadow texture on the floor below the boxer
 */
void RPBoxGlove::DrawShadow() const {
    RPBoxPosture* pPosture = mpBoxer->mpPosture;

    nw4r::math::MTX34 mtx;
    PSMTXScale(mtx, 50.0f, 1.0f, 50.0f);
    PSMTXTransApply(mtx, mtx, pPosture->mBaseMtx._03,
                    0.05f + mpBoxer->GetFloorHeight(), pPosture->mBaseMtx._23);
    mpShadowTexture->DrawQuad(mtx, mShadowColor);
}

/**
 * @brief Shows, hides or fades the models for the view that draws
 *
 * Only the view of the boxer itself fades them. The gloves fade only when
 * IsHandVisible is true.
 */
void RPBoxGlove::UserDraw() {
    BOOL isOwnView = mpBoxer->IsOwnView();
    BOOL isXluSnap = mpBoxer->IsXluSnap();
    BOOL isBodyVisible = mpBoxer->IsBodyVisible();

    u8 alpha;
    mpBoxer->mpCamera->GetBoxerAlpha(&alpha);
    // MATCH: mpDrawPathXluSnap is read without its getter
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(0)
        ->mpDrawPathXluSnap->SetAlpha(alpha);

    for (int i = 0; i <= EModel_GloveR; i++) {
        BOOL isSnap;
        BOOL isXlu = FALSE;
        BOOL isVisible = TRUE;

        if (isOwnView) {
            if (!isBodyVisible && static_cast<u32>(i) <= EModel_Body &&
                RPBoxScene::GetInstance()->IsXluSnap()) {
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

/**
 * @brief Records the models and the face for the replay
 *
 * The models are recorded the next time that they are calculated.
 *
 * @param index Frame of the replay
 */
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

/**
 * @brief Prepares the models for a frame of the replay
 *
 * The models change the next time that they are calculated.
 *
 * @param index Frame of the replay, with a fraction
 */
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

/**
 * @brief Poses the models with the parts of the boxer, and gives them to the
 * scene
 *
 * Runs once per frame after the simulation, and also in a replay.
 */
void RPBoxGlove::Calc() {
    // Close the eyes when the boxer is hit or down
    if (!RPBoxScene::GetInstance()->GetMain()->IsReplay()) {
        if (mFaceTimer > 0.0f) {
            mFaceTimer -= RPUtlDohObjMgrBase::GetFrameStep();
            if (mFaceTimer <= 0.0f) {
                mpFaceChanger->SetExpression(RFLExp_Normal);
                mFaceTimer = 0.0f;
            }
        }

        RFLExpression expression = RFLExp_Normal;
        u16 frames = 0;
        if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_Down) ||
            mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_Tired)) {
            expression = RFLExp_Blink;
            frames = 1;
        } else if (mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_Hit) ||
                   mpBoxer->IsAction(RPBoxBoxer::EBoxerIs_MittFoul)) {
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

    // Body, see the callbacks
    mpModels[EModel_Body]->SetCallback(this);
    SetModelMtx(mpModels[EModel_Body], &mpBoxer->mMtx);
    mpModels[EModel_Body]->SetCallbackJointIndex(sJointIds[EJoint_Root]);
    mpModels[EModel_Body]->Calc();
    RPUtlDohObjMgrBase::AddModel(mpModels[EModel_Body]);

    // Head, on a joint of the body
    SetModelMtx(mpModels[EModel_Head], mpModels[EModel_Body]->GetWorldMtxPtr(
                                           sJointIds[EJoint_Head] + 1));
    mpModels[EModel_Head]->Calc();
    RPUtlDohObjMgrBase::AddModel(mpModels[EModel_Head]);

    // Hands, on the wrists of the body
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
            RPUtlDohObjMgrBase::AddModel(mpModels[i]);
        }
        break;

    case EType_Hand:
        for (int i = EModel_HandL; i <= EModel_HandR; i++) {
            nw4r::math::MTX34 mtx = *mpModels[EModel_Body]->GetWorldMtxPtr(
                sJointIds[i == EModel_HandL ? EJoint_WristL : EJoint_WristR]);
            SetModelMtx(mpModels[i], &mtx);
            mpModels[i]->Calc();
            mpShadowTexture->AddModel(mpModels[i], 1.0f);
            RPUtlDohObjMgrBase::AddModel(mpModels[i]);
        }
        break;
    }

    // Update the shadow only in every second frame
    if (RPBoxScene::GetInstance()->IsEvenFrame(mpBoxer->mSlot)) {
        mpShadowTexture->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Enable;
    } else {
        mpShadowTexture->SHORT_0x70 &= ~EGG::ShadowTexture::cFlag_Enable;
    }
}

/**
 * @brief Plays the animation for the motion of RPBoxBlendMgr, copies its pose
 * to the parts of the boxer, and colors the gloves
 *
 * Runs once per frame before the simulation.
 */
void RPBoxGlove::CalcMotion() {
    // Choose the color, see mColor
    mColor = 0;
    switch (mType) {
    case EType_Glove:
        mColor = mpBoxer->mSlot != 0;
        if (mpBoxer->mModeFlags & RPBoxBoxer::EFlag_Training) {
            mColor = mpBoxer->mpCtrl->GetPlayer();
        } else if (RPBoxScene::GetInstance()
                       ->GetObjManager()
                       ->GetMiiManager()
                       ->IsChampion(mMiiNo) ||
                   mpBoxer->mModeFlags & RPBoxBoxer::EFlag_Champion) {
            mColor = COLOR_CHAMPION;
        }
        break;
    case EType_Mitt:
        break;
    }

    sState = EState_Motion;

    RPGrpModel* pModel = mpModels[EModel_Body];
    if (pModel != NULL) {
        RPBoxBlendMgr* pBlendMgr = mpBoxer->mpBlendMgr;

        // Choose the animation when a motion starts
        if (mpBoxer->mpBlendMgr->IsStart()) {
            u16 flags = 0;
            u16 length = 12; // of the blend from the last animation
            int anm = -1;

            switch (pBlendMgr->GetMotion()) {
            case RPBoxBlendMgr::EMotion_1:
            case RPBoxBlendMgr::EMotion_2:
                flags |= EFlag_PostureRoot;
                anm = EAnm_Down2;
                break;
            case RPBoxBlendMgr::EMotion_3:
                anm = EAnm_Down1;
                break;
            case RPBoxBlendMgr::EMotion_Pose:
                anm = EAnm_PoseWait;
                break;
            case RPBoxBlendMgr::EMotion_Idle:
                anm = EAnm_Wait;
                break;
            case RPBoxBlendMgr::EMotion_Ball:
                length = 20;
                anm = BALL_ANMS[mpBoxer->mpBallManager->mMotion];
                break;
            case RPBoxBlendMgr::EMotion_Sandbag:
                length = 20;
                anm = SANDBAG_ANMS[mpBoxer->mpSandbag->mTrainerMgr.GetState()];
                break;
            case RPBoxBlendMgr::EMotion_Punch:
                flags |= EFlag_OnPosture;
                length = 8;
                int hit = mpBoxer->mPunchSide;
                // MATCH: kind and main have to be enumerations, in this order
                RPBoxPunch::EKind kind =
                    mpBoxer->mpArms[hit]->mPunch.GetKind();
                RPBoxBoxer::Arm::ESide main = mpBoxer->GetMainSide();
                anm = PUNCH_ANMS[kind][main][hit];
                break;
            case RPBoxBlendMgr::EMotion_TrainerWait:
                anm = EAnm_PoseWait;
                if (mpBoxer->mNo == RPBoxObjManager::BOXER_TRAINER) {
                    anm = EAnm_TrainerWait;
                }
                length = 20;
                break;
            case RPBoxBlendMgr::EMotion_Walk:
                anm = EAnm_PoseWalk;
                break;
            case RPBoxBlendMgr::EMotion_FadeOut:
            case RPBoxBlendMgr::EMotion_FadeOutSlow:
                anm = -1;
                break;
            }

            // Start it, and blend from the last one in slot 1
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

        // Advance the blend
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

        // Set the frames and the weights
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

        // Pose the body and copy the pose, see the callbacks
        pModel->SetCallbackJointIndex(sJointIds[EJoint_Root]);
        pModel->SetCallback(this);
        SetModelMtx(pModel, &mpBoxer->mMtx);
        pModel->Calc();
        StorePose();
    }

    // Color the gloves: by the stamina, or by the player in a training
    switch (mType) {
    case EType_Glove: {
        f32 stamina = mpBoxer->mpStamina->GetSmoothSq();
        f32 t = -stamina * (stamina - 2.0f);
        f32 frame = RPBoxLerp(t, 0.0f, 1.0f);
        u32 isGym = (mpBoxer->mModeFlags >> 5) & 1;
        u8 anm = isGym ? EGloveAnm_Gym : (mpBoxer->mSlot != 0);

        switch (mColor) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (isGym) {
                frame = mpBoxer->mpCtrl->GetPlayer();
            }
            break;
        case COLOR_CHAMPION:
            anm = EGloveAnm_White;
            break;
        }

        for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
            if (mpModels[i] != NULL) {
                for (int j = 0; j < EGloveAnm_Max; j++) {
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

/**
 * @brief Takes the models of the Mii, finds their joints, and starts over
 */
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

    // Get the Mii
    BOOL isBoxer = mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER;
    if (isBoxer) {
        if (mpBoxer->mIsPlayer) {
            mMiiNo = mpBoxer->mpCtrl->GetPlayer();
        } else {
            mMiiNo = RPBoxMiiManager::ENTRY_OPPONENT;
        }
    } else {
        mMiiNo = RPBoxMiiManager::ENTRY_TRAINER;
    }

    RPBoxScene::GetInstance()->GetObjManager()->GetMiiManager()->GetModels(
        mMiiNo, mpModels);
    if (RPBoxScene::GetInstance()
            ->GetObjManager()
            ->GetMiiManager()
            ->IsLeftHanded(mMiiNo)) {
        RPBoxBoxer::View view = mpBoxer->GetView();
        view.flags |= RPBoxBoxer::EFlag_LeftHand;
        mpBoxer->SetView(view);
    }

    mpFaceChanger->SetModel(mpModels[EModel_Head]);

    // Find the joints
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

    // Set up the models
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
            mpModels[i]->SetPriorityOpa(13);
            mpModels[i]->SetPriorityXlu(12);
        }
    }

    // Stop the animations and clear the replay
    for (int i = 0; i < EAnm_Max; i++) {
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

    if (!(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_Training)) {
        GXColor color = SHADOW_COLOR;
        mShadowColor = color;
    } else {
        GXColor color = GYM_SHADOW_COLOR;
        mShadowColor = color;
    }
}

/**
 * @brief Loads the gloves, or the mitts for the trainer
 */
void RPBoxGlove::LoadResource() {
    RPGrpModelResManager* pResManager = RPGrpModelResManager::GetCurrent();

    if (mpBoxer->mNo != RPBoxObjManager::BOXER_TRAINER) {
        RPGrpHandle handle = pResManager->CreateData(
            RPGrpModelResManager::Type_ResFile,
            RPBoxScene::GetCommonFile("G3D/box_glove.brres"), 0);

        for (int i = EModel_GloveL; i <= EModel_GloveR; i++) {
            RPGrpModel* pModel = RPGrpModel::Construct(
                handle, sGloveNames[i - EModel_GloveL], 3, 0,
                nw4r::g3d::ScnMdl::BUFFER_RESCHAN |
                    nw4r::g3d::ScnMdl::BUFFER_RESTEVCOLOR);
            mpModels[i] = pModel;
            pModel->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Clr,
                                                EGloveAnm_Max);
            for (int j = 0; j < EGloveAnm_Max; j++) {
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
    : mpBoxer(pBoxer), mpFaceChanger(NULL), mMiiNo(0), mpExpressions(NULL),
      mShadowColor((GXColor){128, 128, 128, 255}) {

    for (int i = 0; i < EModel_Max; i++) {
        mpModels[i] = NULL;
    }

    mpShadowTexture = new RPGrpShadowTexture(200, 1, 6);
    mpShadowTexture->InitList();
    mpShadowTexture->SetDir(nw4r::math::VEC3(0.0f, -1.0f, 0.0f));
    mpShadowTexture->SHORT_0x70 |= EGG::ShadowTexture::cFlag_Blur;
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
