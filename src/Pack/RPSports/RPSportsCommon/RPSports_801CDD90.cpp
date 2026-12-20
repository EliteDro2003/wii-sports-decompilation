#include <Pack/RPSports/RPSportsCommon/RPSportsLytButtonList.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

static inline int FindIdx(const RPSportsLytButtonList::Entry* pEntries,
                          s32 id) {
    int idx = -1;

    for (int i = 0; i < RPSportsLytButtonList::BUTTON_MAX; i++) {
        if (id == pEntries[i].id && pEntries[i].pButton != NULL) {
            idx = i;
            break;
        }
    }
    return idx;
}

static inline void ClearEntries(RPSportsLytButtonList::Entry* pEntries) {
    for (int i = 0; i < RPSportsLytButtonList::BUTTON_MAX; i++) {
        pEntries[i].pButton = NULL;
    }
}

RPSportsLytButtonList::RPSportsLytButtonList() {
    ClearEntries(mEntries);
}

void RPSportsLytButtonList::VF_0x8() {}

void RPSportsLytButtonList::Add(s32 id, RPUtlLytButton* pButton) {
    int idx = -1;

    for (int i = 0; i < BUTTON_MAX; i++) {
        if (mEntries[i].pButton == NULL) {
            idx = i;
            break;
        }
    }

    mEntries[idx].pButton = pButton;
    mEntries[idx].id = id;
}

bool RPSportsLytButtonList::StartAnm(s32 id, int anm, RPSysLayout* pLayout) {
    int idx = FindIdx(mEntries, id);

    return mEntries[idx].pButton->StartAnm(anm, pLayout);
}

s32 RPSportsLytButtonList::GetButtonAt(const nw4r::math::VEC2& rPos,
                                       RPSysLayout* pLayout) {
    for (int i = 0; i < BUTTON_MAX; i++) {
        if (mEntries[i].pButton != NULL) {
            EGG::Vector2f pos(rPos);
            if (mEntries[i].pButton->IsInside(pos, pLayout) == true) {
                return mEntries[i].id;
            }
        }
    }

    return -1;
}

void RPSportsLytButtonList::ResetAnm(RPSysLayout* pLayout) {
    for (int i = 0; i < BUTTON_MAX; i++) {
        if (mEntries[i].pButton != NULL) {
            mEntries[i].pButton->ResetAnm(pLayout);
        }
    }
}

nw4r::lyt::Pane* RPSportsLytButtonList::GetBoundingPane(s32 id) {
    int idx = FindIdx(mEntries, id);

    if (idx == -1) {
        return NULL;
    }

    return mEntries[idx].pButton->GetBoundingPane();
}

s32 RPSportsLytButtonList::GetAnmFrameNum(s32 id) {
    int idx = FindIdx(mEntries, id);

    if (idx == -1) {
        return 0;
    }

    return mEntries[idx].pButton->GetAnmFrameNum();
}

void RPSportsLytFader::Reset() {
    mState = EState_None;
    mCounter = 0;
    mEnableIn = false;
    mEnableOut = false;
    mEnableBlink = false;
}

int RPSportsLytFader::Calc() {
    if (mState == EState_Blink && mEnableBlink == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            int half = mBlinkFrame / 2;
            int dist = EGG::Math<f32>::abs(mCounter - half);
            alpha = (s32)(alpha * ((f32)dist / (f32)half));
            mCounter--;
        }

        return alpha;
    }

    if (mState == EState_In && mEnableIn == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            alpha = (s32)(alpha * ((f32)mCounter / (f32)mInFrame));
            mCounter--;
        } else {
            mState = EState_None;
            mCounter = 0;
        }

        return alpha;
    }

    if (mState == EState_Out && mEnableOut == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            mCounter--;
            alpha = (s32)(255.0f - alpha * ((f32)mCounter / (f32)mOutFrame));
        } else {
            mState = EState_None;
            mCounter = 0;
        }

        return alpha;
    }

    return 255;
}

void RPSportsLytFader::SetOutFrame(s32 frame) {
    mOutFrame = frame;
    mEnableOut = true;
}

void RPSportsLytFader::SetState(int state) {
    if (state == EState_None) {
        mState = EState_None;
        mCounter = 0;
    } else if (state == EState_In) {
        mState = EState_In;
        mCounter = mInFrame;
    } else if (state == EState_Out) {
        mState = EState_Out;
        mCounter = mOutFrame;
    } else if (state == EState_Blink) {
        mState = EState_Blink;
        mCounter = mBlinkFrame;
    }
}
