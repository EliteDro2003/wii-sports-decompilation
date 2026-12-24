#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSlowManager.h>

/**
 * @brief Slow motions of the events, for RPBoxSlowManager::StartPreset
 */
enum {
    ESlow_DodgeCamera,
    ESlow_Counter,
    ESlow_HardHit,
    ESlow_Exhausted,
    ESlow_Dodge,
    ESlow_StrongHit,
};

//! Length of EEvent_DodgeCamera
static const f32 DODGE_CAMERA_FRAMES = 120.0f;
//! Frames without an event until EStatus_Idle
static const f32 IDLE_FRAMES = 30.0f;

void (RPBoxDirector::*const RPBoxDirector::EVENT_FUNCS[EEvent_Max])(f32) = {
    &RPBoxDirector::EventNone,
    &RPBoxDirector::EventDodgeCamera,
    &RPBoxDirector::EventDodgeWait,
    &RPBoxDirector::EventCounter,
    &RPBoxDirector::EventHardHit,
    &RPBoxDirector::EventDodge,
    &RPBoxDirector::EventDodgeCounter,
    &RPBoxDirector::EventExhausted,
    &RPBoxDirector::Event8,
    &RPBoxDirector::EventStrongHit,
};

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

/**
 * @brief Slows a strong hit down and waits until a boxer lies on the floor
 * @details The slow motion itself ends after about 30 frames. Never starts,
 * because EFlag_StrongHit is never set.
 *
 * @param frame Frames since the event began, also for the other events
 */
void RPBoxDirector::EventStrongHit(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(
            ESlow_StrongHit);
    } else if (mActions.down & mActions.onFloor) {
        RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 30, 0, 0);
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Does the same as EventExhausted
 * @details Never starts. Its purpose is unknown.
 */
void RPBoxDirector::Event8(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(
            ESlow_Exhausted);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Slows the game down when a boxer has used up its stamina
 * @details Never starts, because EFlag_Stamina is never set.
 */
void RPBoxDirector::EventExhausted(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(
            ESlow_Exhausted);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Slows the game down when a boxer lands a counter after a dodge
 */
void RPBoxDirector::EventDodgeCounter(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(ESlow_Counter);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Slows the game down after a dodge, which leaves time for a counter
 * @details Ends early when the boxer that dodged starts a punch.
 */
void RPBoxDirector::EventDodge(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(ESlow_Dodge);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }

    if (mActions.dodge & mActions.punchStart) {
        RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 4, 0, 0);
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Slows the game down a little when a boxer lands a hard hit
 */
void RPBoxDirector::EventHardHit(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(ESlow_HardHit);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Slows the game down when a boxer lands a counter without a dodge
 */
void RPBoxDirector::EventCounter(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(ESlow_Counter);
    } else if (RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Waits in slow motion for the counter of the boxer that dodged
 * @details Ends when that boxer starts a punch, when the dodge is over or when
 * the slow motion has ended. Never starts, because only EventDodgeCamera leads
 * here.
 */
void RPBoxDirector::EventDodgeWait(f32 frame) {
#pragma unused(frame)

    if ((mActions.dodge & mActions.punchStart) || mActions.dodge == 0 ||
        RPBoxScene::GetInstance()->GetSlowManager()->IsNormal()) {
        RPBoxScene::GetInstance()->GetSlowManager()->Start(1.0f, 30, 0, 0);
        mStateMgr.ChangeState(EEvent_None);
    }
}

/**
 * @brief Nearly stops the game while the camera turns around a dodge
 * @details RPBoxCameraNormal::CalcEvent moves the camera. Never starts, no code
 * asks for this event.
 */
void RPBoxDirector::EventDodgeCamera(f32 frame) {
    if (frame == 0.0f) {
        RPBoxScene::GetInstance()->GetSlowManager()->StartPreset(
            ESlow_DodgeCamera);
    } else if (frame >= DODGE_CAMERA_FRAMES) {
        mStateMgr.ChangeState(EEvent_DodgeWait);
    }

    mStatus |= EStatus_DodgeCamera;
    mEventRatio = frame / DODGE_CAMERA_FRAMES;
}

/**
 * @brief Waits for something that starts an event
 * @details When several things happen in one frame, the first match wins. The
 * rules for EEvent_StrongHit and EEvent_Exhausted never match, see mFlags.
 */
void RPBoxDirector::EventNone(f32 frame) {
    if ((mFlags & EFlag_StrongHit) && mActions.strongHit != 0 &&
        (mStatus & EStatus_Fight)) {
        mStateMgr.ChangeState(EEvent_StrongHit);
    } else if (mActions.dodgeStart != 0) {
        mStateMgr.ChangeState(EEvent_Dodge);
    } else if (mActions.dodgeCounter != 0) {
        mStateMgr.ChangeState(EEvent_DodgeCounter);
    } else if (mActions.counter != 0) {
        mStateMgr.ChangeState(EEvent_Counter);
    } else if (mActions.hardHit != 0) {
        mStateMgr.ChangeState(EEvent_HardHit);
    } else if (mActions.exhausted != 0) {
        mStateMgr.ChangeState(EEvent_Exhausted);
    } else if (mActions.meetPunch == 0 && frame >= IDLE_FRAMES) {
        mStatus |= EStatus_Idle;
    }
}

/**
 * @brief Asks both boxers what they do and fills mActions
 * @bug noPunchFrame should count the frames without a punch, but the last test
 * is the wrong way around: the counter is at most 1, in a frame where a punch
 * starts, and 0 in all others. RPBoxAudience waits for 600, so the audience
 * never boos.
 */
void RPBoxDirector::CalcActions() {
    unk0 = 0;

    // One bit per boxer for each question
    for (int i = 0; i < 2; i++) {
        RPBoxObjManager* pObjManager =
            RPBoxScene::GetInstance()->GetObjManager();
        RPBoxBoxer* pBoxer = pObjManager->GetBoxer(i);
        RPBoxBoxer* pOther = pObjManager->GetBoxer(i == 0 ? 1 : 0);

        if (!pBoxer->IsActive()) {
            continue;
        }

        SetBit(mActions.free, i, pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Free));
        if (SetBit(mActions.punchStart, i,
                   pBoxer->IsAction(RPBoxBoxer::EBoxerIs_PunchStart))) {
            mActions.noPunchFrame = 0;
        }
        SetBit(mActions.counter, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Counter));
        SetBit(mActions.dodgeCounter, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_DodgeCounter));
        SetBit(mActions.meetPunch, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_MeetPunch));
        if (SetBit(mActions.hit, i,
                   pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Hit))) {
            mActions.hitStrength = pOther->GetPunchArm()->GetHitStrength();
        }
        SetBit(mActions.down, i, pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Down));
        SetBit(mActions.downStart, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_DownStart));
        if (pBoxer->IsAction(RPBoxBoxer::EBoxerIs_DownStart)) {
            mActions.downNum++;
        }
        SetBit(mActions.onFloor, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_OnFloor));
        SetBit(mActions.dodge, i, pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Dodge));
        SetBit(mActions.dodgeStart, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_DodgeStart));
        SetBit(mActions.exhausted, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Exhausted));
        SetBit(mActions.armTired, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_ArmTired));
        SetBit(mActions.knockDown, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_KnockDown));
        SetBit(mActions.strongHit, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_StrongHit));
        SetBit(mActions.hardHit, i,
               pBoxer->IsAction(RPBoxBoxer::EBoxerIs_HardHit));
        SetBit(mActions.block, i, pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Block));
    }

    // Who ran out of stamina last
    if (mActions.exhausted != 0) {
        mActions.lastExhausted = mActions.exhausted;
    }

    // Frames without a punch, only in a round and without an event (see @bug)
    if (mStateMgr.GetState() == EEvent_None) {
        if (mStatus & EStatus_Fight) {
            if (mActions.punchStart == 0) {
                mActions.noPunchFrame = 0;
            } else {
                mActions.noPunchFrame++;
            }
        } else {
            mActions.noPunchFrame = 0;
        }
    } else {
        mActions.noPunchFrame = 0;
    }
}

/**
 * @brief Updates the actions, the event and the status bits
 * @details Runs after the boxers have moved. RPBoxMain sets EStatus_Fight,
 * EStatus_Explain and EStatus_Training earlier in the same frame, and they are
 * cleared here.
 */
void RPBoxDirector::Calc() {
    mStatus &= ~(EStatus_Idle | EStatus_DodgeCamera);
    CalcActions();

    mEventRatio = 1.0f;
    mStateMgr.Calc();
    (this->*EVENT_FUNCS[mStateMgr.GetState()])(mStateMgr.GetFrame());

    if (IsStatus(mStatus, EStatus_Explain)) {
        mStatus |= EStatus_LastExplain;
    } else {
        mStatus &= ~EStatus_LastExplain;
    }

    if (IsStatus(mStatus, EStatus_Fight)) {
        mStatus |= EStatus_LastFight;
    } else {
        mStatus &= ~EStatus_LastFight;
    }

    mStatus &= ~(EStatus_Fight | EStatus_FightStart | EStatus_Explain |
                 EStatus_ExplainStart | EStatus_Training);

    if (mStateMgr.GetState() == EEvent_StrongHit ||
        mStateMgr.GetState() == EEvent_Dodge) {
        mStatus |= EStatus_SlowSound;
    } else {
        mStatus &= ~EStatus_SlowSound;
    }
}

/**
 * @brief Ends the event and forgets all actions, for a new scene
 */
void RPBoxDirector::Reset() {
    mStateMgr.Reset(EEvent_None);
    mStatus = 0;

    Actions actions = {0};
    mActions = actions;
}

RPBoxDirector::RPBoxDirector() {
    // Nothing changes them later
    mFlags = EFlag_Dodge;
}
