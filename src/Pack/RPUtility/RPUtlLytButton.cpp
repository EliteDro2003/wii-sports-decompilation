#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <nw4r/lyt.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlLytButton::RPUtlLytButton() {
    for (int i = 0; i < ANM_MAX; i++) {
        mpAnmObjs[i] = NULL;
    }

    mpBoundingPane = NULL;
    mpPane = NULL;
    mCurrentAnm = -1;
    mKeepFrame = false;
    mBringToFront = true;
    mForceBind = true;
    mDefaultAnm = 2;
    mResetFrame = 0;
}

/**
 * @brief Does nothing. No call is known
 */
void RPUtlLytButton::VF_0x8() {}

/**
 * @brief Does nothing. No call is known
 */
void RPUtlLytButton::VF_0xC() {}

/**
 * @brief Does nothing. No call is known
 */
void RPUtlLytButton::VF_0x10() {}

/**
 * @brief Does nothing. No call is known
 */
void RPUtlLytButton::VF_0x14() {}

/**
 * @brief Shows a still frame of the default animation
 *
 * @param pLayout Layout of the button
 */
void RPUtlLytButton::ResetAnm(RPSysLayout* pLayout) {
    int anm = mDefaultAnm;

    if (mpAnmObjs[anm] == NULL) {
        return;
    }

    mCurrentAnm = anm;
    pLayout->unbindAnmObj(mpAnmObjs[anm]);

    mpAnmObjs[mDefaultAnm]->setFrame(mResetFrame);
    mpAnmObjs[mDefaultAnm]->setEnabled(false);

    if (mForceBind) {
        RPSysLayout::forceBindAnmObjToPane(mpAnmObjs[mDefaultAnm], mpPane,
                                           true);
    } else {
        RPSysLayout::bindAnmObjToPane(mpAnmObjs[mDefaultAnm], mpPane, true);
    }
}

/**
 * @brief Tests whether a screen position is inside the bounding pane
 *
 * @param rPos Position
 * @param pLayout Layout of the button
 */
bool RPUtlLytButton::IsInside(const EGG::Vector2f& rPos,
                              RPSysLayout* pLayout) {
    if (pLayout == NULL) {
        return false;
    }

    if (mpBoundingPane == NULL) {
        return false;
    }

    return pLayout->isInsideBounding(
        RPSysLayout::castToBounding(mpBoundingPane), rPos);
}

/**
 * @brief Starts an animation, unless it is already the current one
 * @bug mKeepFrame should make the new animation go on from the frame of the
 * old one. But the first loop sets every frame to 0 before the frame is read,
 * so the kept frame is always 0. A button with this flag goes back to its
 * normal look at once when it is no longer selected, and does not play
 * animation 2 or 6. The player hardly notices: the menu buttons would shrink
 * within 2 frames.
 *
 * @param idx Animation index
 * @param pLayout Layout of the button
 * @return Whether the animation started
 */
bool RPUtlLytButton::StartAnm(int idx, RPSysLayout* pLayout) {
    if (mCurrentAnm != idx) {
        // Rewind and stop all the animations
        for (int i = 0; i < ANM_MAX; i++) {
            if (mpAnmObjs[i] != NULL) {
                mpAnmObjs[i]->setFrame(0.0f);
                mpAnmObjs[i]->setEnabled(false);
            }
        }

        int prev = mCurrentAnm;
        mCurrentAnm = idx;

        // Play the button's selection backwards, from the end
        if (idx == 2 || idx == 6) {
            pLayout->unbindAnmObj(mpAnmObjs[idx]);
            mpAnmObjs[idx]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);

            RPSysLytAnmObj* pAnmObj = mpAnmObjs[idx];
            pAnmObj->play(static_cast<s16>(pAnmObj->getFrameMax() - 1.0f));
            mpAnmObjs[idx]->setRate(-1.0f);

            if (mKeepFrame == true) {
                RPSysLytAnmObj* pAnmObj = mpAnmObjs[idx];
                int frame = static_cast<int>(pAnmObj->getFrame());

                // Go on from the selection animation
                if (prev == 1) {
                    frame = static_cast<int>(mpAnmObjs[1]->getFrame());
                } else if (prev == 5) {
                    frame = static_cast<int>(mpAnmObjs[5]->getFrame());
                }

                pAnmObj->setFrame(frame);
            } else if (mStartFrames.IsSet(idx)) {
                mpAnmObjs[idx]->setFrame(mStartFrames.Get(idx));
            }

            if (mForceBind) {
                RPSysLayout::forceBindAnmObjToPane(mpAnmObjs[idx], mpPane,
                                                   true);
            } else {
                RPSysLayout::bindAnmObjToPane(mpAnmObjs[idx], mpPane, true);
            }

            return true;
        }

        // Play any other animation forwards, once or in a loop
        pLayout->unbindAnmObj(mpAnmObjs[idx]);

        if (mLoopFrames.IsSet(idx)) {
            mpAnmObjs[idx]->setLoopFrame(mLoopFrames.Get(idx));
            mpAnmObjs[idx]->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);
        } else {
            mpAnmObjs[idx]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
        }

        RPSysLytAnmObj* pAnmObj = mpAnmObjs[idx];
        pAnmObj->setFrame(pAnmObj->getStartFrame());
        pAnmObj->setFlags(0);
        pAnmObj->setEnabled(true);

        // Choose the first frame
        if (mKeepFrame == true) {
            int frame = 0;

            if (prev == 2 && idx == 1) {
                frame = static_cast<int>(mpAnmObjs[2]->getFrame());
            } else if (prev == 6 && idx == 5) {
                frame = static_cast<int>(mpAnmObjs[6]->getFrame());
            }

            mpAnmObjs[idx]->setFrame(frame);
        } else if (mStartFrames.IsSet(idx)) {
            mpAnmObjs[idx]->setFrame(mStartFrames.Get(idx));
        } else {
            mpAnmObjs[idx]->setFrame(0.0f);
        }

        if (mForceBind) {
            RPSysLayout::forceBindAnmObjToPane(mpAnmObjs[idx], mpPane, true);
        } else {
            RPSysLayout::bindAnmObjToPane(mpAnmObjs[idx], mpPane, true);
        }

        if (mBringToFront == true) {
            RPSysLayout::becomeYoungestChild(mpPane);
        }

        return true;
    }

    return false;
}

void RPUtlLytButton::SetAnmObj(int idx, RPSysLytAnmObj* pAnmObj) {
    mpAnmObjs[idx] = pAnmObj;
}

void RPUtlLytButton::SetPane(nw4r::lyt::Pane* pPane) {
    mpPane = pPane;
}

void RPUtlLytButton::SetBoundingPane(nw4r::lyt::Pane* pPane) {
    mpBoundingPane = pPane;
}

nw4r::lyt::Pane* RPUtlLytButton::GetPane() const {
    return mpPane;
}

nw4r::lyt::Pane* RPUtlLytButton::GetBoundingPane() const {
    return mpBoundingPane;
}

/**
 * @brief Gets the length of the current animation (0 before the first one)
 */
s32 RPUtlLytButton::GetAnmFrameNum() const {
    if (mCurrentAnm != -1) {
        return mpAnmObjs[mCurrentAnm]->getEndFrame() -
               mpAnmObjs[mCurrentAnm]->getStartFrame();
    }

    return 0;
}

/**
 * @brief Makes an animation loop
 *
 * @param idx Animation index
 * @param frame Loop frame (see RPSysFrameCtrl::setLoopFrame)
 */
void RPUtlLytButton::SetLoopFrame(int idx, s32 frame) {
    mLoopFrames.Set(idx, frame);
}

/**
 * @brief Sets the frame that an animation starts from
 *
 * @param idx Animation index
 * @param frame Frame
 */
void RPUtlLytButton::SetStartFrame(int idx, s32 frame) {
    mStartFrames.Set(idx, frame);
}

void RPUtlLytButton::SetVisible(bool visible) {
    mpPane->SetVisible(visible);
}

/**
 * @brief Does nothing. The course selection of Golf calls it for its back button
 */
void RPUtlLytButton::VF_0x18() {}
