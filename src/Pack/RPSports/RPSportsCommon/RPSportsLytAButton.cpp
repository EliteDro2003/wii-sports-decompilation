#include <Pack/RPKernel.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <RPSports/RPSportsCommon/RPSportsLytAButton.h>

#include <nw4r/lyt.h>
#include <nw4r/math.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

// MATCH: The linker strips this function from the game. It places 0.0f after
// the constant of Calc in .sdata2. The name and the body are guesses.
void RPSportsLytAButtonStripped(RPSportsLytAButton* pButton,
                                nw4r::lyt::Pane* pParent) {
    pButton->Open(pParent, 0.0f, 0.0f);
}

// NOTE: The names of the next two helpers are guesses. Other units use them.

/**
 * @brief Builds a 3D position from a 2D one and a depth
 * @details RPSportsPhysicalGraph.cpp declares pXY by value. The compiler passes
 * the address of a copy, so the call is the same.
 */
extern "C" void RPSportsLytAButtonMakeVec3(const nw4r::math::VEC2* pXY,
                                           nw4r::math::VEC3* pOut, f32 z) {
    pOut->x = pXY->x;
    pOut->y = pXY->y;
    pOut->z = z;
}

/**
 * @brief Gets the flag that sends a sound to the speaker of a remote
 *
 * @param player Player number of the remote (any other value for all remotes)
 */
extern "C" u32 RPSportsLytAButtonGetSpeakerFlag(int player) {
    if (player == 0) {
        return 1 << 0;
    }

    if (player == 1) {
        return 1 << 1;
    }

    if (player == 2) {
        return 1 << 2;
    }

    if (player == 3) {
        return 1 << 3;
    }

    return 0xF;
}

/**
 * @brief Loads the layout from AButton.arc
 *
 * @param pArchive Archive holding AButton.arc
 * @param pHeap Heap for the layout
 */
void RPSportsLytAButton::Init(EGG::Archive* pArchive, EGG::Heap* pHeap) {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(pHeap);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        pArchive, "AButton.arc", NULL));

    mpLayout = RPSysLayout::create(pHeap, pAccessor, "AButton.brlyt");
    mpInAnm =
        mpLayout->createAnmObj(pHeap, pAccessor, "AButton_in_00.brlan");
    mpOutAnm =
        mpLayout->createAnmObj(pHeap, pAccessor, "AButton_out_00.brlan");
    mpBlinkAnm =
        mpLayout->createAnmObj(pHeap, pAccessor, "AButton_blink_00.brlan");

    mpRootPane = mpLayout->findPane("RootPane");
    mpButtonPane = mpLayout->findPane("N_AButton_00");
}

/**
 * @brief Detaches the prompt from the owner's layout and hides it
 */
void RPSportsLytAButton::Reset() {
    if (mpRootPane->GetParent() != NULL) {
        mpRootPane->GetParent()->RemoveChild(mpRootPane);
    }

    mpLayout->reset();
    mpLayout->unbindAllAnmObj();

    mIsDraw = false;
    mState = EState_Closed;
    mpParentPane = NULL;
}

/**
 * @brief Updates the state and the layout
 * @details Blinking starts when the in animation ends. The prompt leaves the
 * owner's layout when the out animation ends.
 */
void RPSportsLytAButton::Calc() {
    switch (mState) {
    case EState_Closed: {
        mIsDraw = false;
        break;
    }

    case EState_In: {
        if (mpInAnm->isFinished()) {
            mpLayout->unbindAllAnmObj();
            RPSysLayout::bindAnmObjToPane(mpBlinkAnm, mpButtonPane, true);
            mpBlinkAnm->play();
            mState = EState_Wait;
        }

        mpLayout->calc();
        mIsDraw = true;
        break;
    }

    case EState_Wait: {
        mpLayout->calc();
        mIsDraw = true;
        break;
    }

    case EState_Out: {
        mpLayout->calc();
        mIsDraw = false;

        if (mpOutAnm->isFinished()) {
            mState = EState_Closed;

            if (mpParentPane != NULL) {
                mpParentPane->RemoveChild(mpRootPane);
            }
        }
        break;
    }
    }

    mpRootPane->SetVisible(mRootVisible);
}

/**
 * @brief Draws the prompt if it is shown
 */
void RPSportsLytAButton::Draw() {
    if (mIsDraw) {
        mpLayout->draw();
    }
}

/**
 * @brief Attaches the prompt to a pane and starts the in animation
 *
 * @param pParent New parent pane (NULL keeps the current one)
 * @param x Position relative to the parent
 * @param y Position relative to the parent
 */
void RPSportsLytAButton::Open(nw4r::lyt::Pane* pParent, f32 x, f32 y) {
    if (pParent != NULL) {
        if (mpRootPane->GetParent() != NULL) {
            mpRootPane->GetParent()->RemoveChild(mpRootPane);
        }

        mpParentPane = pParent;
        pParent->AppendChild(mpRootPane);
    }

    mpRootPane->SetTranslate(nw4r::math::VEC2(x, y));
    mpRootPane->SetLocationAdjust(true);

    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpInAnm, mpButtonPane, true);

    RPSysLytAnmObj* pAnm = mpInAnm;
    pAnm->setFrame(pAnm->getStartFrame());
    pAnm->setFlags(0);
    pAnm->setEnabled(1);

    mState = EState_In;
    mRootVisible = true;
}

/**
 * @brief Starts the out animation
 */
void RPSportsLytAButton::Close() {
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpOutAnm);

    RPSysLytAnmObj* pAnm = mpOutAnm;
    pAnm->setFrame(pAnm->getStartFrame());
    pAnm->setFlags(0);
    pAnm->setEnabled(1);

    mState = EState_Out;
}

/**
 * @brief Tests whether the prompt is fully shown
 */
bool RPSportsLytAButton::IsWait() const {
    return mState == EState_Wait;
}

/**
 * @brief Tests whether the prompt is hidden
 */
bool RPSportsLytAButton::IsClosed() const {
    return mState == EState_Closed;
}
