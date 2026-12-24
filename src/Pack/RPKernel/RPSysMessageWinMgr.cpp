#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysMessageWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytAButton.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSystem.h>

#include <cwchar>

RP_SINGLETON_IMPL_EX(RPSysMessageWinMgr);

/**
 * @brief Sets the look and the place of the window
 *
 * An open window disappears at once, so that open can be called.
 *
 * @param type Window type
 * @param position Window position
 */
void RPSysMessageWinMgr::setWindow(EWindowType type, EPosition position) {
    mFlags.makeAllZero();
    mWindowType = type;
    mPosition = position;
}

/**
 * @brief Sets the message. In an open window, the old text fades out and the
 * new one fades in.
 *
 * After such a change, the window no longer closes by itself.
 *
 * @param pMessage Message file
 * @param group Message group ID
 * @param idx Message index
 * @return Whether the message was accepted (not while the window moves or
 * changes)
 */
bool RPSysMessageWinMgr::setMessage(RPSysMessage* pMessage, u32 group,
                                    u32 idx) {
    if (!mFlags.onBit(cFlag_Active)) {
        mDisplayFrame = 0;
        mTextFadeTimer = 0;

        mpMessage = pMessage;
        mMessageGroup = group;
        mMessageIndex = idx;

        mpNextMessage = NULL;
        mNextMessageGroup = 0;
        mNextMessageIndex = 0;
        return true;
    }

    if (mFlags.onBit(cFlag_Wait)) {
        mFlags.resetBit(cFlag_Wait);
        mFlags.setBit(cFlag_ChangeWait);

        mDisplayFrame = 0;
        mTextFadeTimer = 0;

        mpNextMessage = pMessage;
        mNextMessageGroup = group;
        mNextMessageIndex = idx;
        return true;
    }

    return false;
}

/**
 * @brief Starts to open the window
 *
 * @param useAButton Whether to show the A button prompt
 * @param displayFrame How long the window stays open, in frames (0 until close
 * is called). Has no effect with the A button prompt.
 * @return Whether the window was closed before
 */
bool RPSysMessageWinMgr::open(bool useAButton, u16 displayFrame) {
    if (mFlags == 0) {
        mFlags = mFlags | 1 << cFlag_Active | 1 << cFlag_In;
        mIsUseAButton = useAButton;

        mpLayout[mWindowType]->unbindAllAnmObj();
        mpLayout[mWindowType]->bindAnmObj(mpAnmObj[mWindowType][EWindowAnm_In]);
        mpAnmObj[mWindowType][EWindowAnm_In]->play();

        mDisplayFrame = displayFrame;
        mDisplayTimer = 0;

        nw4r::math::VEC3 position =
            mpPositionPane[mWindowType][mPosition]->GetTranslate();
        mpWindowPane[mWindowType]->SetTranslate(position);

        if (mIsUseAButton) {
            mpAButton->Open(mpLayout[mWindowType]->findPane("N_ABuPosition_00"),
                            0.0f, 0.0f);
        }

        mRequestTimer = 0;
        return true;
    }

    return false;
}

/**
 * @brief Starts to close the window
 *
 * While the window moves or changes, it closes soon after it is at rest. With
 * the A button prompt, it refuses instead.
 *
 * @return Whether the request was accepted
 */
bool RPSysMessageWinMgr::close() {
    if (mFlags.onBit(cFlag_Active)) {
        if (mFlags.onBit(cFlag_Wait)) {
            mFlags.makeAllZero();
            mFlags.set(1 << cFlag_Active | 1 << cFlag_CloseWait);
            return true;
        }

        if (!mIsUseAButton) {
            // Let update call this again, once the window is at rest
            mDisplayFrame = 1;
            return true;
        }
    }

    return false;
}

/**
 * @brief Creates the layouts of the window, unless they exist
 */
void RPSysMessageWinMgr::createMessageWindow() {
    if (mpResAccessor != NULL) {
        return;
    }

    EGG::Heap* pHeap = RP_GET_INSTANCE(RPSysSystem)->getResourceHeap();
    mpResAccessor = RPSysLytResAccessor::create(pHeap);

    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    mpResAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        pArchive, "messageWindow.arc"));

    mpLayout[EWindowType_B] = RPSysLayout::create(pHeap, mpResAccessor,
                                                  "messageWindowB_00.brlyt");
    mpLayout[EWindowType_W] = RPSysLayout::create(pHeap, mpResAccessor,
                                                  "messageWindowW_00.brlyt");

    mpAnmObj[EWindowType_B][EWindowAnm_In] =
        mpLayout[EWindowType_B]->createAnmObj(pHeap, mpResAccessor,
                                              "messageWindowB_00_in_00.brlan");
    mpAnmObj[EWindowType_B][EWindowAnm_Out] =
        mpLayout[EWindowType_B]->createAnmObj(pHeap, mpResAccessor,
                                              "messageWindowB_00_out_00.brlan");
    mpAnmObj[EWindowType_W][EWindowAnm_In] =
        mpLayout[EWindowType_W]->createAnmObj(pHeap, mpResAccessor,
                                              "messageWindowW_00_in_00.brlan");
    mpAnmObj[EWindowType_W][EWindowAnm_Out] =
        mpLayout[EWindowType_W]->createAnmObj(pHeap, mpResAccessor,
                                              "messageWindowW_00_out_00.brlan");

    mpLayout[EWindowType_B]->bindAnmObj(mpAnmObj[EWindowType_B][EWindowAnm_In]);
    mpLayout[EWindowType_W]->bindAnmObj(mpAnmObj[EWindowType_W][EWindowAnm_In]);

    for (int i = 0; i < EWindowType_Max; i++) {
        mpWindowPane[i] = mpLayout[i]->findPane("N_texWind_00");

        mpPositionPane[i][EPosition_Top] =
            mpLayout[i]->findPane("N_twPosition_00");
        mpPositionPane[i][EPosition_Middle] =
            mpLayout[i]->findPane("N_twPosition_01");
        mpPositionPane[i][EPosition_Bottom] =
            mpLayout[i]->findPane("N_twPosition_02");

        mpTextBox[i] = mpLayout[i]->findTextBox("T_message_00");
        mTextAlpha[i] = mpTextBox[i]->getTextAlpha();
    }

    mpAButton->Init(pArchive, pHeap);
}

/**
 * @brief Hides the window at once and forgets its message
 */
void RPSysMessageWinMgr::reset() {
    mFlags.makeAllZero();
    mWindowType = EWindowType_B;
    mPosition = EPosition_Middle;

    mDisplayFrame = 0;
    mDisplayTimer = 0;
    UNK_0x5C = 120;
    mRequestTimer = 0;
    mTextFadeTimer = 0;

    mText[0] = L'\0';
    mNextText[0] = L'\0';

    mpMessage = NULL;
    mMessageGroup = 0;
    mMessageIndex = 0;

    mpNextMessage = NULL;
    mNextMessageGroup = 0;
    mNextMessageIndex = 0;

    mIsUseAButton = true;

    if (mpResAccessor != NULL) {
        for (int i = 0; i < EWindowType_Max; i++) {
            mpLayout[i]->unbindAllAnmObj();
            mpLayout[i]->bindAnmObj(mpAnmObj[i][EWindowAnm_In]);
            mpAnmObj[i][EWindowAnm_In]->play();
            mpAnmObj[i][EWindowAnm_In]->stop();
        }

        mpAButton->Reset();
    }
}

/**
 * @brief Runs the state of the window and calculates its layout
 */
void RPSysMessageWinMgr::update() {
    if (!mFlags.onBit(cFlag_Active)) {
        return;
    }

    if (mpResAccessor == NULL) {
        return;
    }

    if (mFlags.onBit(cFlag_In)) {
        // Opening: wait for the animation and the A button prompt
        if (mpAnmObj[mWindowType][EWindowAnm_In]->isFinished()) {
            if (mIsUseAButton) {
                if (mpAButton->IsWait()) {
                    mFlags.resetBit(cFlag_In);
                    mFlags.setBit(cFlag_Wait);
                }
            } else {
                mFlags.resetBit(cFlag_In);
                mFlags.setBit(cFlag_Wait);
            }
        }
    } else if (mFlags.onBit(cFlag_Out)) {
        // Closing: wait for the animation and the A button prompt
        if (mpAnmObj[mWindowType][EWindowAnm_Out]->isFinished()) {
            if (mIsUseAButton) {
                if (mpAButton->IsClosed()) {
                    mFlags.makeAllZero();
                }
            } else {
                mFlags.makeAllZero();
            }
        }
    } else if (mFlags.onBit(cFlag_TextFadeIn)) {
        // The new message appears
        mpTextBox[mWindowType]->setTextAlpha(
            mTextFadeTimer / static_cast<f32>(cTextFadeFrame) *
            mTextAlpha[mWindowType]);

        mTextFadeTimer += RP_GET_INSTANCE(RPSysSystem)->getFrameRate();

        if (mTextFadeTimer > cTextFadeFrame) {
            mTextFadeTimer = cTextFadeFrame;

            if (mIsUseAButton) {
                if (mpAButton->IsWait()) {
                    mTextFadeTimer = 0;
                    mFlags.resetBit(cFlag_TextFadeIn);
                    mFlags.setBit(cFlag_Wait);
                }
            } else {
                mTextFadeTimer = 0;
                mFlags.resetBit(cFlag_TextFadeIn);
                mFlags.setBit(cFlag_Wait);
            }
        }
    } else if (mFlags.onBit(cFlag_TextFadeOut)) {
        // The old message disappears, then the new one takes over
        mpTextBox[mWindowType]->setTextAlpha(
            (cTextFadeFrame - mTextFadeTimer) /
            static_cast<f32>(cTextFadeFrame) * mTextAlpha[mWindowType]);

        mTextFadeTimer += RP_GET_INSTANCE(RPSysSystem)->getFrameRate();

        if (mTextFadeTimer > cTextFadeFrame) {
            mTextFadeTimer = cTextFadeFrame;

            if (mIsUseAButton) {
                if (mpAButton->IsClosed()) {
                    changeMessage();

                    mpAButton->Open(
                        mpLayout[mWindowType]->findPane("N_ABuPosition_00"),
                        0.0f, 0.0f);
                }
            } else {
                changeMessage();
            }
        }
    } else if (mFlags.onBit(cFlag_ChangeWait)) {
        // Delay before the message changes
        mRequestTimer += RP_GET_INSTANCE(RPSysSystem)->getFrameRate();

        if (mRequestTimer > cRequestWaitFrame) {
            mRequestTimer = 0;
            mFlags.resetBit(cFlag_ChangeWait);
            mFlags.setBit(cFlag_TextFadeOut);

            if (mIsUseAButton) {
                mpAButton->Close();
            }
        }
    } else if (mFlags.onBit(cFlag_CloseWait)) {
        // Delay before the window closes
        mRequestTimer += RP_GET_INSTANCE(RPSysSystem)->getFrameRate();

        if (mRequestTimer > cRequestWaitFrame) {
            mRequestTimer = 0;
            mFlags.resetBit(cFlag_CloseWait);
            mFlags.setBit(cFlag_Out);

            mpLayout[mWindowType]->unbindAllAnmObj();
            mpLayout[mWindowType]->bindAnmObj(
                mpAnmObj[mWindowType][EWindowAnm_Out]);
            mpAnmObj[mWindowType][EWindowAnm_Out]->play();

            if (mIsUseAButton) {
                mpAButton->Close();
            }
        }
    } else if (!mIsUseAButton && mDisplayFrame != 0) {
        // At rest: close when the display time is over
        mDisplayTimer += RP_GET_INSTANCE(RPSysSystem)->getFrameRate();

        if (mDisplayTimer > mDisplayFrame) {
            if (close()) {
                mDisplayTimer = 0;
            }
        }
    }

    // Set the text. A message replaces mText.
    if (mText[0] != L'\0') {
        mpTextBox[mWindowType]->setText(mText);
    }

    if (mpMessage != NULL) {
        mpTextBox[mWindowType]->setMessage(mpMessage, mMessageGroup,
                                           mMessageIndex);
    }

    mpLayout[mWindowType]->calc();
    mpAButton->Calc();
}

/**
 * @brief Draws the window
 */
void RPSysMessageWinMgr::draw() {
    if (mFlags.onBit(cFlag_Active) && mpResAccessor != NULL) {
        mpLayout[mWindowType]->draw();
        mpAButton->Draw();
    }
}

/**
 * @brief Constructor
 *
 * @param pHeap Parent heap
 */
RPSysMessageWinMgr::RPSysMessageWinMgr(EGG::Heap* pHeap) : mpParentHeap(pHeap) {
    // @bug reset reads mpResAccessor, which is not set yet. If the memory is
    // not zero there, it uses layouts that do not exist.
    reset();

    mpResAccessor = NULL;

    for (int i = 0; i < EWindowType_Max; i++) {
        mpLayout[i] = NULL;

        for (int j = 0; j < EWindowAnm_Max; j++) {
            mpAnmObj[i][j] = NULL;
        }

        mpWindowPane[i] = NULL;

        for (int j = 0; j < EPosition_Max; j++) {
            mpPositionPane[i][j] = NULL;
        }

        mpTextBox[i] = NULL;
        mTextAlpha[i] = 0;
    }

    mpAButton = new (pHeap) RPSportsLytAButton;
}

/**
 * @brief Destructor
 */
RPSysMessageWinMgr::~RPSysMessageWinMgr() {}
