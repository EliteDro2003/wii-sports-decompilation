#include <Pack/RPSports/RPBowScene/RPBowLytMoveExplain.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

//! Messages: "Move" and "Turn", "Switch", and "Back"
static const int MSG_MODE = 0x65B8;
static const int MSG_SWITCH = 0x65B9;
static const int MSG_BACK = 0x65BA;

//! The text changes in this frame of a new mode, counted from 1
static const int TEXT_DELAY = 4;

//! Position by TV mode, then by hand: x, y pairs
f32 gBowMoveExplainPos[2][4] = {
    {-278.0f, -64.0f, -278.0f, -64.0f},
    {-376.0f, -64.0f, -376.0f, -64.0f},
};

//! Offset in Y for each player after the first, by TV mode. Always 0
f32 gBowMoveExplainPlayerStepY[2];

RPBowLytMoveExplain::~RPBowLytMoveExplain() {}

/**
 * @brief Builds the layout, its texts and its animations
 */
void RPBowLytMoveExplain::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMsg) {
    mpMessage = pMsg;
    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgMoveExp_00.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    mpBlinkAnm = mpLayout->createAnmObj(
        NULL, pAcc, "bwgMoveExp_00_blink_00.brlan");
    mpPlusButton00 = mpLayout->findPane("N_plusButton_00");

    mpPlusText00 = mpLayout->findTextBox("T_plusText_00");
    mpPlusText01 = mpLayout->findTextBox("T_plusText_01");
    mpAText00 = mpLayout->findTextBox("T_aText_00");
    mpAText01 = mpLayout->findTextBox("T_aText_01");

    mpAText00->setMessage(mpMessage, MSG_SWITCH, 0, 0);
    mpAText01->setMessage(mpMessage, MSG_SWITCH, 0, 0);

    mpChangeAnm[0] = mpLayout->createAnmObj(
        NULL, pAcc, "bwgMoveExp_00_change_00.brlan");
    mpChangeAnm[1] = mpLayout->createAnmObj(
        NULL, pAcc, "bwgMoveExp_00_change_00.brlan");

    mpChangePanes[0] = mpLayout->findPane("N_aButton_00");
    mpChangePanes[1] = mpLayout->findPane("N_plusText_00");

    for (int i = 0; i < 2; i++) {
        mpBackAnm[EBackAnm_On][i] = mpLayout->createAnmObj(
            NULL, pAcc, "bwgMoveExp_00_on_00.brlan");
        mpBackAnm[EBackAnm_Off][i] = mpLayout->createAnmObj(
            NULL, pAcc, "bwgMoveExp_00_off_00.brlan");
    }

    mpBackPanes[0] = mpLayout->findPane("N_plusButton_01");
    mpBackPanes[1] = mpLayout->findPane("N_plusText_01");

    RPSysLytTextBox* pPlusText02 = mpLayout->findTextBox("T_plusText_02");
    pPlusText02->setMessage(pMsg, MSG_BACK, 0, 0);

    RPSysLytTextBox* pPlusText03 = mpLayout->findTextBox("T_plusText_03");
    pPlusText03->setMessage(pMsg, MSG_BACK, 0, 0);

    mState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowLytMoveExplain::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
    mTextTimer = 0;
    mTextMode = EMode_Move;
    mAnmMode = EMode_Move;
}

/**
 * @brief Opens and closes the layout as requested, and updates its hints
 *
 * @param pArg Really a SceneContext
 */
void RPBowLytMoveExplain::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (pContext->isMoveMode != 0) {
        mMode = EMode_Move;
    } else {
        mMode = EMode_Turn;
    }

    // -1 starts at the last frame, so there is no animation
    int startFrame = pContext->skipAnm ? -1 : 0;

    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen != 0) {
            mpLayout->unbindAllAnmObj();
            RPSysLayout::bindAnmObjToPane(mpBlinkAnm, mpPlusButton00, true);

            RPSysLytAnmObj* pBlink = mpBlinkAnm;
            pBlink->play();

            // Start with the end of the off animation
            mBackAnmIdx = EBackAnm_Off;

            for (int i = 0; i < 2; i++) {
                RPSysLayout::bindAnmObjToPane(mpBackAnm[mBackAnmIdx][i],
                                              mpBackPanes[i], true);
                RPSysLytAnmObj* pAnm = mpBackAnm[mBackAnmIdx][i];
                pAnm->playFromEnd();
            }

            mpLayout->startDynAnmIn(startFrame);
            mState = EState_In;

            // Set the text for moving at once
            mMode = EMode_Move;
            mTextTimer = 99999;
            mTextMode = -1;
            mAnmMode = EMode_Move;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (mIsOpen == 0) {
            mpLayout->startDynAnmOut(0);
            mState = EState_Out;
        }
    }

    if (mState == EState_In) {
        if (mpLayout->isFinishedDynAnmIn()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mpLayout->isFinishedDynAnmOut()) {
            mState = EState_Closed;
        }
    }

    // Update the mode
    if (mAnmMode != mMode) {
        for (int i = 0; i < 2; i++) {
            RPSysLayout::unbindAnmObjToPane(mpChangeAnm[i], mpChangePanes[i],
                                            true);
            RPSysLayout::bindAnmObjToPane(mpChangeAnm[i], mpChangePanes[i],
                                          true);

            RPSysLytAnmObj* pTempAnm = mpChangeAnm[i];
            pTempAnm->play();
        }
        mAnmMode = mMode;
    }

    if (mMode != mTextMode) {
        mTextTimer++;
        if (mTextTimer >= TEXT_DELAY) {
            mpPlusText00->setMessage(mpMessage, MSG_MODE, mMode, 0);
            mpPlusText01->setMessage(mpMessage, MSG_MODE, mMode, 0);
            mTextMode = mMode;
            mTextTimer = 0;
        }
    }

    // Update the "Back" hint
    // MATCH: numbers, because the EBackAnm names change the registers
    s32 backAnmIdx = (pContext->isCameraNear == 0) ? 1 : 0;
    if (mBackAnmIdx != backAnmIdx) {
        RPSysLayout::unbindAnmObjToPane(mpBackAnm[EBackAnm_On][0],
                                        mpBackPanes[0], true);
        RPSysLayout::unbindAnmObjToPane(mpBackAnm[EBackAnm_On][1],
                                        mpBackPanes[1], true);
        RPSysLayout::unbindAnmObjToPane(mpBackAnm[EBackAnm_Off][0],
                                        mpBackPanes[0], true);
        RPSysLayout::unbindAnmObjToPane(mpBackAnm[EBackAnm_Off][1],
                                        mpBackPanes[1], true);

        int j = 0;
        for (int i = 0; i < 2; i++, j++) {
            RPSysLytAnmObj* pAnm = mpBackAnm[backAnmIdx][j];
            RPSysLayout::bindAnmObjToPane(pAnm, mpBackPanes[i], true);
            pAnm = mpBackAnm[backAnmIdx][j];
            pAnm->play();
        }

        mBackAnmIdx = backAnmIdx;
    }

    // Set the position
    int hand = pContext->isRightHand;
    bool tvIdx = EGG::Screen::GetTVMode();
    const f32* pFloats = (const f32*)gBowMoveExplainPos[tvIdx];

    f32 x = pFloats[hand * 2];
    const f32* pStep = &gBowMoveExplainPlayerStepY[tvIdx];
    f32 y = *pStep * (s32)(pContext->playerNum - 1) + pFloats[hand * 2 + 1];
    nw4r::math::VEC2 pos(x, y);

    mpRootPane->SetTranslate(nw4r::math::VEC3(pos.x, pos.y, 0.0f));

    mpLayout->calc();
}

void RPBowLytMoveExplain::Draw() {
    mpLayout->draw();
}

bool RPBowLytMoveExplain::IsClosed() {
    return mState == EState_Closed;
}
