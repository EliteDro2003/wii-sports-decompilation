#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>

const u16 RPBoxReplay::FRAME_MAX = 360;

/**
 * @brief Number of entries to play for each kind of replay
 */
struct KindLengths {
    u16 lengths[RPBoxReplay::EKind_Max];
};

//! Speed of the slow motion, in entries per frame
static const f32 SLOW_SPEED = 0.2f;
//! Frame of EKind_Down where the slow motion starts
static const int DOWN_SLOW_FRAME = 220;

static const KindLengths sKindLengths = {{300, 160}};

/**
 * @brief Starts the playback of the latest entries
 */
void RPBoxReplay::Play(EKind kind) {
    mKind = kind;
    mStateMgr.Reset(EState_Play);
}

/**
 * @brief Stores the poses of this frame, or loads the ones of the playback
 */
void RPBoxReplay::Apply() {
    switch (mStateMgr.GetState()) {
    case EState_Record: {
        if (mFlags & EFlag_NewFrame) {
            for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
                RPBoxBoxer* pBoxer =
                    RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(i);
                if (pBoxer->IsActive()) {
                    pBoxer->StoreReplay(mIndex);
                }
            }

            RPBoxScene::GetInstance()->GetObjManager()->GetField()->StoreReplay(
                mIndex);
        }
        break;
    }

    case EState_Play: {
        // Count back from the latest entry, around the ring buffer
        f32 index = mIndex + mPlayFrame - mLength;
        while (index < 0.0f) {
            index += 360.0f;
        }
        while (index >= 360.0f) {
            index -= 360.0f;
        }
        mPlayIndex = index;

        for (int i = 0; i < RPBoxObjManager::BOXER_MAX; i++) {
            RPBoxBoxer* pBoxer =
                RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(i);
            if (pBoxer->IsActive()) {
                pBoxer->ApplyReplay(mPlayIndex);
            }
        }

        RPBoxScene::GetInstance()->GetObjManager()->GetField()->ApplyReplay(
            mPlayIndex);
        break;
    }

    case EState_End: {
        break;
    }
    }

    mFlags &= ~(EFlag_Record | EFlag_KeepEnd);
}

/**
 * @brief Moves on to the next entry, to store or to play
 * @details The recording follows the speed of the game: in slow motion it takes
 * several frames to fill one entry. After a playback it starts over.
 */
void RPBoxReplay::Calc() {
    mFlags &= ~EFlag_NewFrame;
    mStateMgr.Calc();

    int frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Record: {
        if (frame == 0) {
            mIndex = 0;
            mRecordFrame = 0.0f;
        } else if (IsFlag(EFlag_Record)) {
            int prev = mRecordFrame;
            mRecordFrame += RPUtlDohObjMgrBase::GetFrameStep();
            int now = mRecordFrame;

            if (now > prev) {
                mIndex = now;
                f32 rest = mRecordFrame - mIndex;
                mIndex = mIndex % FRAME_MAX;
                mRecordFrame = mIndex + rest;
                SetFlag(EFlag_NewFrame);
            }
        }
        break;
    }

    case EState_Play: {
        if (frame == 0) {
            KindLengths table = sKindLengths;
            mPlayFrame = 0.0f;
            mSpeed = mKind == EKind_Finish ? SLOW_SPEED : 1.0f;
            mLength = table.lengths[mKind];
        } else {
            if (mKind == EKind_Down && frame == DOWN_SLOW_FRAME) {
                mSpeed = SLOW_SPEED;
            }

            mPlayFrame += mSpeed;
            if (mPlayFrame >= mLength - 1) {
                mPlayFrame = mLength - 1;
                if (!(mFlags & EFlag_KeepEnd)) {
                    mStateMgr.ChangeState(EState_End);
                }
            }
        }
        break;
    }

    case EState_End: {
        mStateMgr.ChangeState(EState_Record);
        break;
    }
    }
}

/**
 * @brief Forgets the recorded frames and starts to record
 */
void RPBoxReplay::Reset() {
    mStateMgr.Reset(EState_Record);
    mIndex = 0;
    mRecordFrame = 0.0f;
    mPlayFrame = 0.0f;
    mLength = 0;
    mSpeed = 1.0f;
    mPlayIndex = 0.0f;
    mKind = EKind_Down;
    mFlags = 0;
}

RPBoxReplay::RPBoxReplay() {}
