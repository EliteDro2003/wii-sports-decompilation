#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>

const u16 RPBoxReplay::FRAME_MAX = 360;

/**
 * @brief Number of frames to play for each kind of replay
 */
struct KindLengths {
    u16 lengths[RPBoxReplay::EKind_Max];
};

static const KindLengths sKindLengths = {{300, 160}};

void RPBoxReplay::Play(EKind kind) {
    mKind = kind;
    mStateMgr.Reset(EState_Play);
}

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

    mFlags &= ~(EFlag_Record | EFlag_Loop);
}

// NOTE: One load is missing here: the original reads mFlags again before it sets
// EFlag_NewFrame, while ours reuses the value from the EFlag_Record test. Other
// orders of the index, frame and flag statements were worse.
void RPBoxReplay::Calc() {
    mFlags &= ~EFlag_NewFrame;
    mStateMgr.Calc();

    int frame = mStateMgr.GetFrame();

    switch (mStateMgr.GetState()) {
    case EState_Record: {
        if (frame == 0) {
            mIndex = 0;
            mRecordFrame = 0.0f;
        } else if (mFlags & EFlag_Record) {
            int prev = mRecordFrame;
            mRecordFrame += RP_DEBUG_STUB_7::GetFrameStep();
            int now = mRecordFrame;

            if (now > prev) {
                mIndex = now;
                f32 rest = mRecordFrame - mIndex;
                mIndex %= FRAME_MAX;
                mRecordFrame = mIndex + rest;
                mFlags |= EFlag_NewFrame;
            }
        }
        break;
    }

    case EState_Play: {
        if (frame == 0) {
            KindLengths table = sKindLengths;
            mPlayFrame = 0.0f;
            mSpeed = mKind == EKind_Finish ? 0.2f : 1.0f;
            mLength = table.lengths[mKind];
        } else {
            if (mKind == EKind_Down && frame == 220) {
                mSpeed = 0.2f;
            }

            mPlayFrame += mSpeed;
            if (mPlayFrame >= mLength - 1) {
                mPlayFrame = mLength - 1;
                if (!(mFlags & EFlag_Loop)) {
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
