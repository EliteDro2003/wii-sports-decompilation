#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSystem.h>

// TODO: use RPTnsAudience.h
extern "C" void fn_8022A988(RPTnsAudience* pAudience);
// TODO: use RPTnsNet.h
class RPTnsNet;
extern "C" void fn_8023C0F8(RPTnsNet* pNet, int side, f32 speed);

RPTnsReplay::RPTnsReplay()
    : RPUtlMotionRecorder(300, 12), mEndFrame(0.0f), mRemainFrame(0.0f) {}

void RPTnsReplay::Calc() {
    Update();

    switch (mState) {
    case STATE_RECORD:
        break;
    case STATE_PLAY:
        if (mFrame > mEndFrame) {
            mRemainFrame = mEndFrame + (mFrameNum - mFrame);
        } else {
            mRemainFrame = mEndFrame - mFrame;
        }
        break;
    case STATE_STOP:
        break;
    }
}

// TODO: Not matched, 16 lines differ. The original copies the position of the
// two new effects with one load and one store at a time, all through f0. Here
// the loads are grouped.
/**
 * @brief Repeats an effect or a sound at the recorded position
 */
void RPTnsReplay::ApplyKey(u16 id, const Mtx mtx, u32 data) {
    switch (id) {
    case EKey_EffectStart: {
        RPSysEffect* pEffect = reinterpret_cast<RPSysEffect*>(data);
        pEffect->create();
        pEffect->setMtx(*reinterpret_cast<const nw4r::math::MTX34*>(mtx));
        pEffect->update();
        break;
    }
    case EKey_EffectFade: {
        reinterpret_cast<RPSysEffect*>(data)->fade();
        break;
    }
    case EKey_JumpSmoke: {
        RPSysEffect effect("Tns_jumpsmoke_slow", 0, 0);
        effect.create();

        nw4r::math::VEC3 pos;
        pos.x = mtx[0][3];
        pos.y = mtx[1][3];
        pos.z = mtx[2][3];
        effect.setPos(pos);
        effect.update();
        break;
    }
    case EKey_Audience: {
        fn_8022A988(RPTnsMain::GetInstance()->GetObjManager()->mpAudience);
        break;
    }
    case EKey_Net: {
        RPTnsNet* pNet = reinterpret_cast<RPTnsNet*>(data);
        if (mtx[2][3] >= 0.0f) {
            fn_8023C0F8(pNet, 0, 0.5f);
        } else {
            fn_8023C0F8(pNet, 1, 0.5f);
        }
        break;
    }
    case EKey_RocketServe: {
        RPSysEffect effect("Tns_rocketserve_slow", 0, 0);
        effect.create();

        nw4r::math::VEC3 pos;
        pos.x = mtx[0][3];
        pos.y = mtx[1][3];
        pos.z = mtx[2][3];
        effect.setPos(pos);
        effect.update();
        break;
    }
    }
}

void RPTnsReplay::Start(int hitNum) {
    SeekLast();
    mEndFrame = mFrame;

    while (--hitNum >= 0) {
        SeekKey(EKey_Hit);
    }

    Seek(-30.0f);
    SetSpeed(0.5f);
    Play();
}
