#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

/**
 * @brief Finds the entry of a button
 *
 * @param pEntries Table
 * @param id Button ID
 * @return Index in the table, or -1 if the button is not there
 */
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

/**
 * @brief Does nothing. No call is known
 */
void RPSportsLayoutButtonMgr::VF_0x8() {}

/**
 * @brief Puts a button into the first free entry
 * @bug Nothing checks for a full table. One button too many would replace the
 * vtable pointer of this object, and its ID the word before the object. No known
 * caller adds that many.
 *
 * @param id ID for the button
 * @param pButton Button
 */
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

/**
 * @brief Starts an animation of a button
 * @bug Nothing checks for an unknown ID. It would use the vtable pointer of this
 * object as the button. No known caller passes such an ID.
 *
 * @param id Button ID
 * @param anm Animation of the button
 * @param pLayout Layout of the button
 * @return Whether the animation started. It does not if it is the current one
 */
bool RPSportsLayoutButtonMgr::StartAnm(s32 id, int anm, RPSysLayout* pLayout) {
    int idx = FindIdx(mEntries, id);

    return mEntries[idx].pButton->StartAnm(anm, pLayout);
}

/**
 * @brief Finds the button at a position
 *
 * @param rPos Position on the screen
 * @param pLayout Layout of the buttons
 * @return Button ID, or -1 if there is no button
 */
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

/**
 * @brief Sets every button back to its default animation
 *
 * @param pLayout Layout of the buttons
 */
void RPSportsLayoutButtonMgr::ResetAnm(RPSysLayout* pLayout) {
    for (int i = 0; i < BUTTON_MAX; i++) {
        if (mEntries[i].pButton != NULL) {
            mEntries[i].pButton->ResetAnm(pLayout);
        }
    }
}

/**
 * @brief Gets the pane with the clickable area of a button
 *
 * @param id Button ID
 * @return Pane, or NULL if the button is not in the table
 */
nw4r::lyt::Pane* RPSportsLayoutButtonMgr::GetBoundingPane(s32 id) {
    int idx = FindIdx(mEntries, id);

    if (idx == -1) {
        return NULL;
    }

    return mEntries[idx].pButton->GetBoundingPane();
}

/**
 * @brief Gets the length of a button's current animation
 *
 * @param id Button ID
 * @return Number of frames, or 0 if the button is not in the table
 */
s32 RPSportsLayoutButtonMgr::GetAnmFrameNum(s32 id) {
    int idx = FindIdx(mEntries, id);

    if (idx == -1) {
        return 0;
    }

    return mEntries[idx].pButton->GetAnmFrameNum();
}
