#include <Pack/RPKernel.h>
#include <RPSports/RPSportsCommon/RPSportsLytAButton.h>

#include <nw4r/lyt.h>
#include <nw4r/math.h>

// TODO: The rest of the class (0x801CFE90-0x801D0120) and the code after it
// still come from the split assembly. That later code uses its own .sdata2
// (from 0x804C1CF8) and .rodata (from 0x80383ED0), so it is likely a separate
// translation unit.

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
