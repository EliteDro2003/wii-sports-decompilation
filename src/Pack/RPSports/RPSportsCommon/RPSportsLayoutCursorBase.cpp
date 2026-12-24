#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutCursorBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytButton.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>
#include <egg/math.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Constructor
 */
RPSportsLayoutCursorBase::RPSportsLayoutCursorBase()
    : mpHead(NULL), mpCurrent(NULL) {
    mpFrameCursor = new RPUtlLytFrameCursor();
}

/**
 * @brief Loads the frame cursor
 *
 * @param pArchive Archive holding the cursor layout
 */
void RPSportsLayoutCursorBase::Load(EGG::Archive* pArchive) {
    mpFrameCursor->Load(pArchive);
}

/**
 * @brief Adds a button to the front of the list
 *
 * @param pButton Button
 */
void RPSportsLayoutCursorBase::AddButton(RPSportsLytButton* pButton) {
    if (mpHead != NULL) {
        mpHead->mpPrev = pButton;
        pButton->mpNext = mpHead;
        mpHead = pButton;
    } else {
        mpHead = pButton;
    }

    pButton->mpCursor = this;
}

/**
 * @brief Resets the cursor and its buttons
 */
void RPSportsLayoutCursorBase::Reset() {
    mpFrameCursor->Reset();

    for (RPSportsLytButton* pIt = mpHead; pIt != NULL; pIt = pIt->mpNext) {
        pIt->Reset();
    }

    mIsPointed = false;
    mpCurrent = mpHead;
    mDecidedID = -1;
    mIsEnable = true;
    mIsAcceptInput = true;
}

/**
 * @brief Runs in each frame after the decide animation of a button has finished
 */
void RPSportsLayoutCursorBase::OnDecide(RPSportsLytButton* /* pButton */) {}

/**
 * @brief Updates the selection, the buttons and the frame
 *
 * @param pos Unused (the callers pass the pointer position)
 * @param forceBind Whether buttons bind animations by name prefix
 */
void RPSportsLayoutCursorBase::Calc(EGG::Vector2f /* pos */, int forceBind) {
    mDecidedID = -1;
    bool active = mIsEnable && mIsAcceptInput;

    // Select the button under the pointer
    EGG::Vector2f pos =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
    s32 posValid = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorValid();
    int valid = posValid && active;
    RPSportsLytButton* pIt = mpHead;
    bool pointed = false;
    for (; pIt != NULL; pIt = pIt->mpNext) {
        if (pIt->CheckPointer(pos, valid)) {
            mpCurrent = pIt;
            pointed = true;
        }
    }

    if (pointed) {
        mIsPointed = true;
    } else if (active) {
        // Go to a neighbor with the D-pad. The first press after the pointer
        // was in use shows the frame on the current button instead
        bool moved = false;

        u32 trig = RPSysCoreController::getActiveController()->getCursorTrig();
        if (trig & (EGG::cCORE_FSSTICK_RIGHT | EGG::cCORE_BUTTON_RIGHT)) {
            if (mIsPointed == true) {
                mIsPointed = false;
                moved = true;
            } else if (mpCurrent->mpNeighbors
                           [RPSportsLytButton::EDirection_Right] != NULL) {
                mpCurrent = mpCurrent->mpNeighbors
                                [RPSportsLytButton::EDirection_Right];
                moved = true;
            }
        } else if (trig & (EGG::cCORE_FSSTICK_LEFT | EGG::cCORE_BUTTON_LEFT)) {
            if (mIsPointed == true) {
                mIsPointed = false;
                moved = true;
            } else if (mpCurrent->mpNeighbors
                           [RPSportsLytButton::EDirection_Left] != NULL) {
                mpCurrent =
                    mpCurrent->mpNeighbors[RPSportsLytButton::EDirection_Left];
                moved = true;
            }
        }

        trig = RPSysCoreController::getActiveController()->getCursorTrig();
        if (trig & (EGG::cCORE_FSSTICK_UP | EGG::cCORE_BUTTON_UP)) {
            if (mIsPointed == true) {
                mIsPointed = false;
                moved = true;
            } else if (mpCurrent->mpNeighbors
                           [RPSportsLytButton::EDirection_Up] != NULL) {
                mpCurrent =
                    mpCurrent->mpNeighbors[RPSportsLytButton::EDirection_Up];
                moved = true;
            }
        } else if (trig & (EGG::cCORE_FSSTICK_DOWN | EGG::cCORE_BUTTON_DOWN)) {
            if (mIsPointed == true) {
                mIsPointed = false;
                moved = true;
            } else if (mpCurrent->mpNeighbors
                           [RPSportsLytButton::EDirection_Down] != NULL) {
                mpCurrent =
                    mpCurrent->mpNeighbors[RPSportsLytButton::EDirection_Down];
                moved = true;
            }
        }

        if (moved) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_Cursol");
        }
    }

    // Update the buttons
    for (pIt = mpHead; pIt != NULL; pIt = pIt->mpNext) {
        if (pIt->Calc(mIsPointed == false && pIt == mpCurrent, forceBind)) {
            OnDecide(pIt);
            mDecidedID = pIt->mID;
        }
    }

    // Move the frame to the current button
    if (mIsPointed == false && active) {
        mpFrameCursor->SetEnable(true);
        mpFrameCursor->SetFrame(0);
        mpFrameCursor->SetTarget(mpCurrent->mpBounding);
    } else {
        mpFrameCursor->SetEnable(false);
        mpFrameCursor->SetTarget(mpCurrent->mpBounding);
    }

    mpFrameCursor->Calc();
}

/**
 * @brief Draws the frame cursor
 */
void RPSportsLayoutCursorBase::Draw() {
    mpFrameCursor->Draw();
}
