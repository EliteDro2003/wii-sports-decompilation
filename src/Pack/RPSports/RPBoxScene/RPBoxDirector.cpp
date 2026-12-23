#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSlowManager.h>

void (RPBoxDirector::*const RPBoxDirector::EVENT_FUNCS[EEvent_Max])(f32) = {
    &RPBoxDirector::Event0, &RPBoxDirector::Event1, &RPBoxDirector::Event2,
    &RPBoxDirector::Event3, &RPBoxDirector::Event4, &RPBoxDirector::Event5,
    &RPBoxDirector::Event6, &RPBoxDirector::Event7, &RPBoxDirector::Event8,
    &RPBoxDirector::Event9};

/**
 * @brief Sets or clears the bit of a boxer
 *
 * @return Whether the bit is set
 */
inline bool SetBit(u8& rBits, u8 no, BOOL on) {
    if (on) {
        rBits |= 1 << no;
        return true;
    }

    rBits &= ~(1 << no);
    return false;
}

/**
 * @brief Tests bits of the status
 */
inline bool IsStatus(const u32& rStatus, u32 bits) {
    return rStatus & bits;
}

void RPBoxDirector::Event9(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(5);
    } else if (mActions.action8 & mActions.action9) {
        RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 30, 0, 0);
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event8(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(3);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event7(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(3);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event6(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(1);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event5(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(4);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }

    if (mActions.action2 & mActions.action16) {
        RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 4, 0, 0);
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event4(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(2);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event3(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(1);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event2(f32 frame) {
#pragma unused(frame)

    if ((mActions.action2 & mActions.action16) || mActions.action2 == 0 ||
        RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 30, 0, 0);
        mStateMgr.ChangeState(EEvent_None);
    }
}

void RPBoxDirector::Event1(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(0);
    } else if (frame >= 120.0f) {
        mStateMgr.ChangeState(EEvent_2);
    }

    mStatus |= EStatus_Event1;
    unk24 = frame / 120.0f;
}

void RPBoxDirector::Event0(f32 frame) {
    if ((mFlags & EFlag_4) && mActions.action23 != 0 &&
        (mStatus & EStatus_0)) {
        mStateMgr.ChangeState(EEvent_9);
    } else if (mActions.action4 != 0) {
        mStateMgr.ChangeState(EEvent_5);
    } else if (mActions.action21 != 0) {
        mStateMgr.ChangeState(EEvent_6);
    } else if (mActions.action20 != 0) {
        mStateMgr.ChangeState(EEvent_3);
    } else if (mActions.action25 != 0) {
        mStateMgr.ChangeState(EEvent_4);
    } else if (mActions.action26 != 0) {
        mStateMgr.ChangeState(EEvent_7);
    } else if (mActions.action24 == 0 && frame >= 30.0f) {
        mStatus |= EStatus_Idle;
    }
}

void RPBoxDirector::CalcActions() {
    unk0 = 0;

    for (int i = 0; i < 2; i++) {
        RPBoxObjManager* pObjManager = RPBoxScene::GetInstance()->GetObjManager();
        RPBoxBoxer* pBoxer = pObjManager->GetBoxer(i);
        RPBoxBoxer* pOther = pObjManager->GetBoxer(i == 0 ? 1 : 0);

        if (!pBoxer->IsActive()) {
            continue;
        }

        SetBit(mActions.action0, i, pBoxer->IsAction(0));
        if (SetBit(mActions.action16, i, pBoxer->IsAction(16))) {
            mActions.unk18 = 0;
        }
        SetBit(mActions.action20, i, pBoxer->IsAction(20));
        SetBit(mActions.action21, i, pBoxer->IsAction(21));
        SetBit(mActions.action24, i, pBoxer->IsAction(24));
        if (SetBit(mActions.action13, i, pBoxer->IsAction(13))) {
            mActions.unk13 = pOther->GetHitArm()->unk3E4;
        }
        SetBit(mActions.action8, i, pBoxer->IsAction(8));
        SetBit(mActions.action7, i, pBoxer->IsAction(7));
        if (pBoxer->IsAction(7)) {
            mActions.action7Num++;
        }
        SetBit(mActions.action9, i, pBoxer->IsAction(9));
        SetBit(mActions.action2, i, pBoxer->IsAction(2));
        SetBit(mActions.action4, i, pBoxer->IsAction(4));
        SetBit(mActions.action26, i, pBoxer->IsAction(26));
        SetBit(mActions.action30, i, pBoxer->IsAction(30));
        SetBit(mActions.action22, i, pBoxer->IsAction(22));
        SetBit(mActions.action23, i, pBoxer->IsAction(23));
        SetBit(mActions.action25, i, pBoxer->IsAction(25));
        SetBit(mActions.action27, i, pBoxer->IsAction(27));
    }

    if (mActions.action26 != 0) {
        mActions.unk10 = mActions.action26;
    }

    if (mStateMgr.GetState() == EEvent_None) {
        if (mStatus & EStatus_0) {
            if (mActions.action16 == 0) {
                mActions.unk18 = 0;
            } else {
                mActions.unk18++;
            }
        } else {
            mActions.unk18 = 0;
        }
    } else {
        mActions.unk18 = 0;
    }
}

void RPBoxDirector::Calc() {
    mStatus &= ~(EStatus_Idle | EStatus_Event1);
    CalcActions();

    unk24 = 1.0f;
    mStateMgr.Calc();
    (this->*EVENT_FUNCS[mStateMgr.GetState()])(mStateMgr.GetFrame());

    if (IsStatus(mStatus, EStatus_5)) {
        mStatus |= EStatus_Last5;
    } else {
        mStatus &= ~EStatus_Last5;
    }

    if (IsStatus(mStatus, EStatus_0)) {
        mStatus |= EStatus_Last0;
    } else {
        mStatus &= ~EStatus_Last0;
    }

    mStatus &= ~(EStatus_0 | EStatus_2 | EStatus_5 | EStatus_7 | EStatus_9);

    if (mStateMgr.GetState() == EEvent_9 || mStateMgr.GetState() == EEvent_5) {
        mStatus |= EStatus_8;
    } else {
        mStatus &= ~EStatus_8;
    }
}

void RPBoxDirector::Reset() {
    mStateMgr.SetState(static_cast<EEvent>(mStateMgr.STATE_NONE));
    mStateMgr.Reset(EEvent_None);
    mStatus = 0;

    Actions actions = {0};
    mActions = actions;
}

RPBoxDirector::RPBoxDirector() {
    mFlags = EFlag_3;
}
