#include <Pack/RPSports/RPBoxScene/RPBoxAvoid.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

//! Frames in EState_Wait before the next dodge, see RPBoxAvoid::Calc
static const f32 WAIT_FRAME = 30.0f;
//! Radius of the collider that the head has to leave
static const f32 WATCH_RADIUS = 2.0f;
//! Radius of the collider that dodged punches touch
static const f32 DODGED_RADIUS = 4.0f;

/**
 * @brief Collider where the head was
 * @details RPBoxBoxer tests it, it does nothing on a hit.
 */
class RPBoxAvoidCollider : public RPUtlCollider {
public:
    RPBoxAvoidCollider(RPBoxAvoid* pAvoid) : mpAvoid(pAvoid) {
        RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
        pInfo->kind = RPBoxColliderInfo::EKind_Boxer;
        pInfo->no = 255;
        pInfo->partKind = 7; // ESidePart_Avoid of RPBoxBoxer
        pInfo->partNo = 0;
        pInfo->pOwner = mpAvoid;
        mpUserData = pInfo;
    }
    // Implicit destructor, at 0x8

    virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                       f32 step); // at 0x1C

private:
    RPBoxAvoid* mpAvoid; // at 0x60
};

void RPBoxAvoidCollider::OnHit(RPUtlCollider* /* pOther */,
                               const RPUtlColliderHit* /* pHit */,
                               f32 /* step */) {}

/**
 * @brief Follows a punch of the other boxer and moves the collider
 * @details Runs in every simulation step, but adds a whole frame each time. So
 * WAIT_FRAME is over after about 4 frames of the game.
 *
 * @param pHeadPos Position of the head, in world space
 * @param pMtx Matrix of the boxer
 * @param pInvMtx Inverse of that matrix
 * @param avoid Whether the other boxer punches
 */
void RPBoxAvoid::Calc(const nw4r::math::VEC3* pHeadPos,
                      const nw4r::math::MTX34* pMtx,
                      const nw4r::math::MTX34* pInvMtx, BOOL avoid) {
    if (!mEnable || !RPBoxScene::GetInstance()->GetDirector()->IsFlag(
                        RPBoxDirector::EFlag_Dodge)) {
        mStateMgr.Reset(EState_Off);
        return;
    }

    // Without a punch, EState_Wait also replaces the change to EState_Mark.
    // EState_Watch goes on until the head has moved
    if (avoid) {
        if (mStateMgr.GetState() == EState_Mark) {
            mStateMgr.ChangeState(EState_Watch);
        }
    } else {
        if (mStateMgr.GetState() != EState_Watch) {
            mStateMgr.ChangeState(EState_Wait);
        }
    }

    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    case EState_Off: {
        break;
    }

    case EState_Wait: {
        if (frame >= WAIT_FRAME) {
            mStateMgr.ChangeState(EState_Mark);
        }
        break;
    }

    case EState_Mark: {
        PSMTXMultVec(*pInvMtx, *pHeadPos, mPos);
        break;
    }

    case EState_Watch: {
        mpCollider->SetRadius(WATCH_RADIUS);
        break;
    }

    case EState_Dodged: {
        mpCollider->SetRadius(DODGED_RADIUS);
        break;
    }
    }

    nw4r::math::VEC3 pos;
    PSMTXMultVec(*pMtx, mPos, pos);
    mpCollider->SetPos(pos);
}

void RPBoxAvoid::Reset() {
    mStateMgr.Reset(EState_Off);
    mEnable = false;
}

RPBoxAvoid::RPBoxAvoid() : mpCollider(NULL) {
    mpCollider = new RPBoxAvoidCollider(this);
    mpCollider->CreateUserData();
}
