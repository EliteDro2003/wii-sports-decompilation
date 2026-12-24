#include <Pack/RPSports/RPTnsScene/RPTnsReplay.h>

#include <Pack/RPSports/RPTnsScene/RPTnsAudience.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsNet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSystem.h>

// 300 frames of up to 12 keys. One frame of the ring always stays free
RPTnsReplay::RPTnsReplay()
    : RPUtlMotionRecorder(300, 12), mEndFrame(0.0f), mRemainFrame(0.0f) {}

/**
 * @brief Records or plays a frame
 */
void RPTnsReplay::Calc() {
    Update();

    switch (mState) {
    case STATE_RECORD:
        break;
    case STATE_PLAY:
        // The frames are in a ring, so the end can be before the current one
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

/**
 * @brief Repeats something that happened, when the replay gets to its frame
 *
 * @param id What happened, see EKey
 * @param mtx Position and direction, for the keys that have them
 * @param data Data of the key, see EKey
 */
void RPTnsReplay::ApplyKey(u16 id, Mtx mtx, u32 data) {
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
        RPTnsMain::GetInstance()->GetObjManager()->GetAudience()->Cheer();
        break;
    }
    case EKey_Net: {
        RPTnsNet* pNet = reinterpret_cast<RPTnsNet*>(data);
        // Z tells which end the hitter was at
        if (mtx[2][3] >= 0.0f) {
            pNet->StartAnm(0, 0.5f);
        } else {
            pNet->StartAnm(1, 0.5f);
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

/**
 * @brief Plays the end of the recording at half the speed
 *
 * @param hitNum Number of shots to go back. The replay starts 30 frames before
 * the earliest one of them
 */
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
