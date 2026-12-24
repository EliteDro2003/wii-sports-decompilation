#include <Pack/RPSports/RPBoxScene/RPBoxAvoid.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

/**
 * @brief Collider where the head was
 */
class RPBoxAvoidCollider : public RPUtlCollider {
public:
    RPBoxAvoidCollider(RPBoxAvoid* pAvoid) : mpAvoid(pAvoid) {
        RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
        pInfo->kind = 0;
        pInfo->no = 255;
        pInfo->side = 7;
        pInfo->part = 0;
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
                               const RPUtlColliderHit* /* pHit */, f32 /* step */) {}

void RPBoxAvoid::Calc(const nw4r::math::VEC3* pHeadPos,
                      const nw4r::math::MTX34* pMtx,
                      const nw4r::math::MTX34* pInvMtx, BOOL avoid) {
    if (!mEnable || !RPBoxScene::GetInstance()->GetDirector()->IsFlag(
                        RPBoxDirector::EFlag_Dodge)) {
        mStateMgr.Reset(EState_Follow);
        return;
    }

    if (avoid) {
        if (mStateMgr.GetState() == EState_Stay) {
            mStateMgr.ChangeState(EState_Avoid);
        }
    } else {
        if (mStateMgr.GetState() != EState_Avoid) {
            mStateMgr.ChangeState(EState_Wait);
        }
    }

    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    case EState_Follow: {
        break;
    }

    case EState_Wait: {
        if (frame >= 30.0f) {
            mStateMgr.ChangeState(EState_Stay);
        }
        break;
    }

    case EState_Stay: {
        PSMTXMultVec(*pInvMtx, *pHeadPos, mPos);
        break;
    }

    case EState_Avoid: {
        mpCollider->SetRadius(2.0f);
        break;
    }

    case EState_3: {
        mpCollider->SetRadius(4.0f);
        break;
    }
    }

    nw4r::math::VEC3 pos;
    PSMTXMultVec(*pMtx, mPos, pos);
    mpCollider->SetPos(pos);
}

void RPBoxAvoid::Reset() {
    mStateMgr.Reset(EState_Follow);
    mEnable = false;
}

RPBoxAvoid::RPBoxAvoid() : mpCollider(NULL) {
    mpCollider = new RPBoxAvoidCollider(this);
    mpCollider->VF_0xC();
}
