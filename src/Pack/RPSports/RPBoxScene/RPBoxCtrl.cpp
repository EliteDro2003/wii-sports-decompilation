#include <Pack/RPSports/RPBoxScene/RPBoxAccAnalyzer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrlCpu.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

#include <egg/core.h>

#include <nw4r/math.h>

#include <math.h>

//! Button that each hand can punch with
static const u32 sButtons[RPBoxCtrl::HAND_MAX] = {
    WPAD_BUTTON_FS_Z | WPAD_BUTTON_FS_C,
    WPAD_BUTTON_B,
};

//! Tilt where the body starts to lean
static const nw4r::math::_VEC3 sLeanMin = {0.0f, 0.0f, 0.0f};
//! Tilt where the body leans the most
static const nw4r::math::_VEC3 sLeanMax = {1.0f, 1.0f, 1.0f};

/**
 * @brief Takes a value of the controller unless it is broken
 */
static inline void SetAcc(f32* pOut, f32 value) {
    if (value != NAN) {
        f32 abs = nw4r::math::FAbs(value);
        if (0.0f <= abs && abs < 100.0f) {
            *pOut = value;
        }
    }
}

static inline void SetAxes(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3* pX,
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

static inline void GetAxes(const nw4r::math::MTX34& rMtx,
                           nw4r::math::VEC3* pX, nw4r::math::VEC3* pY,
                           nw4r::math::VEC3* pZ) {
    if (pX != NULL) {
        pX->x = rMtx._00;
        pX->y = rMtx._10;
        pX->z = rMtx._20;
    }
    if (pY != NULL) {
        pY->x = rMtx._01;
        pY->y = rMtx._11;
        pY->z = rMtx._21;
    }
    if (pZ != NULL) {
        pZ->x = rMtx._02;
        pZ->y = rMtx._12;
        pZ->z = rMtx._22;
    }
}

void RPBoxCtrl::Finish() {
    mpCtrlCpu->FinishMitt();
}

void RPBoxCtrl::Start() {
    mpCtrlCpu->StartMitt();
}

int RPBoxCtrl::GetPlayer() {
    if (mMode == EMode_Player) {
        if (!(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_Training)) {
            return mpBoxer->mSlot;
        }
        return RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    }

    return -1;
}

s8 RPBoxCtrl::GetChannel() {
    if (mMode == EMode_Player) {
        return RPSportsPlayerMgr::GetInstance()->GetChannel(GetPlayer());
    }

    return -1;
}

void RPBoxCtrl::CalcLean() {
    mLean = RPUtlDohMath::VEC3_ZERO;

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &mAccs[0], &mAccs[1]);
    nw4r::math::VEC3Len(&diff);

    if (nw4r::math::FAbs(mAccLens[0] - mAccLens[1]) <= 0.7f) {
        f32 rate = mpBoxer->mPunchProgress;
        if (rate == 0.0f) {
            mWaitFrame = 2;
        }

        nw4r::math::VEC3 avg;
        nw4r::math::VEC3Add(&avg, &mAccs[0], &mAccs[1]);
        nw4r::math::VEC3Scale(&avg, &avg, 0.5f);

        f32 x = nw4r::math::FAbs(avg.x);
        if (x >= sLeanMin.x) {
            mLean.x = (avg.x > 0.0f ? 1.0f : -1.0f) *
                      RPBoxGetRatio(x, sLeanMin.x, sLeanMax.x);
        }

        f32 y = nw4r::math::FAbs(avg.y);
        if (y >= sLeanMin.y) {
            mLean.y = (avg.y > 0.0f ? 1.0f : -1.0f) *
                      RPBoxGetRatio(y, sLeanMin.y, sLeanMax.y);
        }

        f32 z = nw4r::math::FAbs(avg.z);
        if (z >= sLeanMin.z) {
            mLean.z = (avg.z > 0.0f ? 1.0f : -1.0f) *
                      RPBoxGetRatio(z, sLeanMin.z, sLeanMax.z);
        }
    }
}

void RPBoxCtrl::CalcPlayer() {
    int channel = GetChannel();
    if (channel == -1) {
        return;
    }

    BOOL isInvalid = FALSE;
    EGG::CoreController* pCtrl =
        EGG::CoreControllerMgr::instance()->getNthController(channel);

    nw4r::math::VEC3 accs[HAND_MAX];
    f32 lens[HAND_MAX];

    for (int i = 0; i < HAND_MAX; i++) {
        int num = pCtrl->getReadLength();

        if (num > 0) {
            EGG::CoreStatus* pStatus = pCtrl->getCoreStatus(0);
            nw4r::math::VEC3 acc(0.0f, -1.0f, 0.0f);

            switch (i) {
            case 0: {
                if (pStatus->dev_type == WPAD_DEV_FREESTYLE) {
                    while (--num >= 0) {
                        EGG::CoreStatus* pSample = pCtrl->getCoreStatus(num);
                        SetAcc(&acc.x, pSample->ex_status.fs.acc.x);
                        SetAcc(&acc.y, pSample->ex_status.fs.acc.y);
                        SetAcc(&acc.z, pSample->ex_status.fs.acc.z);
                        mpAccAnalyzers[i]->addSample(acc.x, acc.y, acc.z);
                    }
                } else {
                    isInvalid = TRUE;
                }
                break;
            }

            case 1: {
                while (--num >= 0) {
                    EGG::CoreStatus* pSample = pCtrl->getCoreStatus(num);
                    SetAcc(&acc.x, pSample->acc.x);
                    SetAcc(&acc.y, pSample->acc.y);
                    SetAcc(&acc.z, pSample->acc.z);
                    mpAccAnalyzers[i]->addSample(acc.x, acc.y, acc.z);
                }
                break;
            }
            }

            if (pStatus->hold & sButtons[i]) {
                mInputs[i].flags |= EFlag_Hold;
            }
            if (pStatus->trig & sButtons[i]) {
                mInputs[i].flags |= EFlag_Trig;
            }
            if (pStatus->release & sButtons[i]) {
                mInputs[i].flags |= EFlag_Release;
            }
        } else {
            isInvalid = TRUE;
        }

        if (isInvalid) {
            mpAccAnalyzers[i]->addSample(0.0f, 0.0f, -1.0f);
        }

        mpAccAnalyzers[i]->calc();
        accs[i] = mpAccAnalyzers[i]->GetAverageAcc();
        lens[i] = nw4r::math::FSqrt(accs[i].x * accs[i].x +
                                    accs[i].y * accs[i].y +
                                    accs[i].z * accs[i].z);
        f32 diff = nw4r::math::FAbs(lens[i] - 1.0f);

        if (lens[i] > 0.0f && diff <= 2.0f) {
            nw4r::math::MTX34 rot;
            nw4r::math::MTX34 mtx;
            f32 scale = 1.0f / lens[i];
            nw4r::math::VEC3 up;
            nw4r::math::VEC3 front;
            up.x = scale * accs[i].x;
            up.y = scale * accs[i].z;
            up.z = scale * accs[i].y;

            PSMTXRotRad(rot, 'x', NW4R_MATH_PI * (i == 0 ? -0.14f : -0.1f));
            nw4r::math::VEC3TransformCoord(&up, &rot, &up);

            front = RPUtlDohMath::AXIS_ZN;
            f32 dot = nw4r::math::VEC3Dot(&up, &front);
            if (dot > 0.5f) {
                front = RPUtlDohMath::AXIS_YN;
            } else if (dot < -0.5f) {
                front = RPUtlDohMath::AXIS_YP;
            }

            nw4r::math::MTX34Identity(&mtx);
            SetAxes(&mtx, NULL, &up, &front);
            RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                         RPUtlDohMath::AxisOrder_YZ);
            GetAxes(mtx, NULL, &up, &front);

            mInputs[i].tilt = up;
        } else {
            mInputs[i].tilt = mLastInputs[i].tilt;
            mInputs[i].flags |= RPBoxArmInput::EFlag_OldTilt;
        }

        mAccs[i] = accs[i];
        mAccLens[i] =
            RPBoxLerp(0.9f, mAccLens[i], nw4r::math::VEC3Len(&mAccs[i]));
    }

    CalcLean();

    if (mWaitFrame != 0) {
        mWaitFrame--;
    }

    if (mWaitFrame == 0) {
        for (int i = 0; i < HAND_MAX; i++) {
            if (mpAccAnalyzers[i]->mPunch != RPBoxAccAnalyzer::EPunch_None) {
                mInputs[i].power = mpAccAnalyzers[i]->mPower;
                mInputs[i].punchKind = mpAccAnalyzers[i]->mPunch;
                mInputs[i].flags |= RPBoxArmInput::EFlag_Punch;

                if (mpAccAnalyzers[i]->mPunch == RPBoxAccAnalyzer::EPunch_1) {
                    mInputs[i].flags |= EFlag_Punch1;
                } else if (mpAccAnalyzers[i]->mPunch ==
                           RPBoxAccAnalyzer::EPunch_2) {
                    mInputs[i].flags |= RPBoxArmInput::EFlag_CloseA;
                } else if (mpAccAnalyzers[i]->mPunch ==
                           RPBoxAccAnalyzer::EPunch_3) {
                    mInputs[i].flags |= RPBoxArmInput::EFlag_CloseB;
                }
            }
        }
    }

    for (int i = 0; i < HAND_MAX; i++) {
        if (mInputs[i].power < 0.0f) {
            mInputs[i].power = 0.0f;
        } else if (mInputs[i].power > 1.0f) {
            mInputs[i].power = 1.0f;
        }
    }

    if (mpBoxer->mModeFlags & RPBoxBoxer::EFlag_LeftHand) {
        RPBoxArmInput temp = mInputs[1];
        mInputs[1] = mInputs[0];
        mInputs[0] = temp;
    }
}

/**
 * @brief Strength of a hit, picks the rumble pattern
 * @details The names are guesses. CalcRumble only matches with an enum here.
 */
enum EHitStrength {
    EHitStrength_0,
    EHitStrength_1,
    EHitStrength_2,
    EHitStrength_3,
    EHitStrength_4,
};

void RPBoxCtrl::CalcRumble() {
    switch (GetMode()) {
    case EMode_Player: {
        int channel = GetChannel();
        if (channel == -1) {
            break;
        }

        EGG::CoreController* pCtrl =
            EGG::CoreControllerMgr::instance()->getNthController(channel);

        for (int i = 0; i < HAND_MAX; i++) {
            RPBoxArm* pArm = mpBoxer->GetSideArm(i);
            if (pArm->mFlags2 & RPBoxArm::EFlag2_Contact) {
                int result = pArm->mPunch.mResult;
                if (result == RPBoxPunch::EResult_Glove ||
                    result == RPBoxPunch::EResult_8) {
                    pCtrl->startPatternRumble("******", 0);
                } else if (result == RPBoxPunch::EResult_7) {
                    pCtrl->startPatternRumble("******--**-**", 0);
                } else {
                    const char* patterns[] = {
                        "**",
                        "*****--***--**",
                        "*******--***--****",
                        "*********--****--*****",
                        "*********-******-***-**-*****",
                    };
                    EHitStrength strength =
                        static_cast<EHitStrength>(pArm->GetHitStrength());
                    pCtrl->startPatternRumble(patterns[strength], 0);
                }
            }
        }

        if (mpBoxer->IsAction(35)) {
            pCtrl->startPatternRumble("*******", 0);
        }
        break;
    }

    case EMode_Cpu:
    case EMode_Mitt:
    case EMode_None: {
        break;
    }
    }
}

void RPBoxCtrl::Calc() {
    if (mpBoxer->mNo == RPBoxObjManager::BOXER_TRAINER) {
        if (mpBoxer->mStateMgr.GetState() == RPBoxBoxer::EMode_Mitt) {
            mMode = EMode_Mitt;
        } else {
            mMode = EMode_None;
        }
    }

    for (int i = 0; i < HAND_MAX; i++) {
        mLastInputs[i] = mInputs[i];
        mInputs[i].tilt.x = 0.0f;
        mInputs[i].tilt.y = 1.0f;
        mInputs[i].tilt.z = 0.0f;
        mInputs[i].flags = 0;
        mInputs[i].power = 0.0f;
        mInputs[i].punchKind = 0;
    }

    switch (mMode) {
    case EMode_Player: {
        CalcPlayer();
        break;
    }
    case EMode_Cpu: {
        mpCtrlCpu->Calc();
        break;
    }
    case EMode_Mitt: {
        mpCtrlCpu->CalcMitt();
        break;
    }
    case EMode_None: {
        break;
    }
    }

    RPBoxBoxer* pBoxer = mpBoxer;
    for (int i = 0; i < HAND_MAX; i++) {
        pBoxer->mInputs[i] = mInputs[i];
    }
}

void RPBoxCtrl::Restart() {
    int boxId = RPBoxScene::GetInstance()->mpObjManager->GetMiiManager()
                    ->GetBoxId(mpBoxer->mpGlove->unk28);

    if (boxId != -1) {
        mpCtrlCpu->mBoxId = boxId;
        mpCtrlCpu->mLevel =
            RPBoxScene::GetInstance()->mpObjManager->GetMiiManager()->unk80;
    } else {
        mpCtrlCpu->mBoxId = 12;
        mpCtrlCpu->mLevel =
            RPBoxScene::GetInstance()->mpObjManager->GetMiiManager()->unk80;
    }

    mWaitFrame = 0;
    mLean = RPUtlDohMath::VEC3_ZERO;
    mpCtrlCpu->Restart();
}

void RPBoxCtrl::Reset() {
    for (int i = 0; i < HAND_MAX; i++) {
        mpAccAnalyzers[i]->reset();
        mpAccAnalyzers[i]->onReset();
        unkB4[i] = 0;

        mInputs[i].tilt.x = 0.0f;
        mInputs[i].tilt.y = -1.0f;
        mInputs[i].tilt.z = 0.0f;
        mInputs[i].flags = 0;
        mInputs[i].power = 0.0f;
        mInputs[i].punchKind = 0;
        mLastInputs[i] = mInputs[i];

        mAccs[i].x = 0.0f;
        mAccs[i].y = -1.0f;
        mAccs[i].z = 0.0f;
        mAccLens[i] = 1.0f;
    }

    mMode = EMode_Player;
    if (!mpBoxer->mIsPlayer) {
        if (mpBoxer->mNo == RPBoxObjManager::BOXER_TRAINER) {
            mMode = EMode_None;
        } else {
            mMode = EMode_Cpu;
        }
    }

    mpCtrlCpu->Reset();
    Restart();
}

RPBoxCtrl::~RPBoxCtrl() {}

RPBoxCtrl::RPBoxCtrl(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), mMode(EMode_Player) {
    for (int i = 0; i < HAND_MAX; i++) {
        mpAccAnalyzers[i] = new RPBoxAccAnalyzer(
            RPBoxAccAnalyzer::EFlag_Attitude | RPBoxAccAnalyzer::EFlag_Peak |
                RPBoxAccAnalyzer::EFlag_Smooth,
            400, i);
    }

    mpCtrlCpu = new RPBoxCtrlCpu(this);
}
