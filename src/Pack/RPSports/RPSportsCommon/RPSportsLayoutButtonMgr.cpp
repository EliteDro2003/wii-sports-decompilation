#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

static inline int FindIdx(const RPSportsLayoutButtonMgr::Entry* pEntries,
                          s32 id) {
    int idx = -1;

    for (int i = 0; i < RPSportsLayoutButtonMgr::BUTTON_MAX; i++) {
        if (id == pEntries[i].id && pEntries[i].pButton != NULL) {
            idx = i;
            break;
        }
    }
    return idx;
}

static inline void ClearEntries(RPSportsLayoutButtonMgr::Entry* pEntries) {
    for (int i = 0; i < RPSportsLayoutButtonMgr::BUTTON_MAX; i++) {
        pEntries[i].pButton = NULL;
    }
}

RPSportsLayoutButtonMgr::RPSportsLayoutButtonMgr() {
    ClearEntries(mEntries);
}

void RPSportsLayoutButtonMgr::VF_0x8() {}

void RPSportsLayoutButtonMgr::Add(s32 id, RPUtlLytButton* pButton) {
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

bool RPSportsLayoutButtonMgr::StartAnm(s32 id, int anm, RPSysLayout* pLayout) {
    int idx = FindIdx(mEntries, id);

    return mEntries[idx].pButton->StartAnm(anm, pLayout);
}

s32 RPSportsLayoutButtonMgr::GetButtonAt(const nw4r::math::VEC2& rPos,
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

void RPSportsLayoutButtonMgr::ResetAnm(RPSysLayout* pLayout) {
    for (int i = 0; i < BUTTON_MAX; i++) {
        if (mEntries[i].pButton != NULL) {
            mEntries[i].pButton->ResetAnm(pLayout);
        }
    }
}

nw4r::lyt::Pane* RPSportsLayoutButtonMgr::GetBoundingPane(s32 id) {
    int idx = FindIdx(mEntries, id);

    if (idx == -1) {
        return NULL;
    }

    return mEntries[idx].pButton->GetBoundingPane();
}

s32 RPSportsLayoutButtonMgr::GetAnmFrameNum(s32 id) {
    int idx = FindIdx(mEntries, id);

    if (idx == -1) {
        return 0;
    }

    return mEntries[idx].pButton->GetAnmFrameNum();
}
