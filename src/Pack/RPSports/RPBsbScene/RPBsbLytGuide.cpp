#include <Pack/RPSports/RPBsbScene/RPBsbLytGuide.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>

// NOTE: The names of the static variables are guesses.

static const char* sAnmNames[] = {
    "bblGuide_00_inTitle_00.brlan", "bblGuide_00_outTitle_00.brlan",
    "bblGuide_00_inGuide_00.brlan", "bblGuide_00_outGuide_00.brlan",
    "bblGuide_00_tpaPic_00.brlan",  "bblGuide_00_tpaPic_00.brlan",
    "bblGuide_00_inGuide_00.brlan", "bblGuide_00_outGuide_00.brlan",
};

static const char* sPaneNames[] = {
    "N_GuideBG_00", "P_picBgR_00",  "P_picBgL_00", "N_bg_00",
    "P_GuideBG_00", "P_GuideBG_01", "T_Guide_00",
};

static const char* sTextBoxNames[] = {
    "T_Guide_01", "T_Guide_00", "T_title_00", "T_title_01", "T_explain_00",
};

/**
 * @brief Index in sMessageIDs. A part has a title and a text after it.
 */
enum {
    EMessage_Bat,     //!< "Batting"
    EMessage_BatHold, //!< "How to Hold"
    EMessage_BatHoldText,
    EMessage_BatSwing, //!< "Batting"
    EMessage_BatSwingText,
    EMessage_Pitch,      //!< "Pitching"
    EMessage_PitchThrow, //!< "Pitching"
    EMessage_PitchThrowText,
    EMessage_PitchBreaking, //!< "Breaking Balls"
    EMessage_PitchBreakingText,
};

static const u16 sMessageIDs[] = {0x5910, 0x591A, 0x591B, 0x5924, 0x5925,
                                  0x592E, 0x5938, 0x5939, 0x5942, 0x5943};

//! Length of cStep_Fade in frames
enum { FADE_LENGTH = 20 };

RPBsbLytGuide::~RPBsbLytGuide() {}

/**
 * @brief Creates the tables
 */
void RPBsbLytGuide::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}

/**
 * @brief Loads the messages, the layout and the animations
 */
void RPBsbLytGuide::LoadResource() {
    u16 i;
    EGG::Archive* pArchive =
        RPSysResourceManager::LoadGameLocalArchive(-1, NULL);
    void* pFile = RPSysResourceManager::GetFileFromArchive(
        pArchive, "baseball.arc", NULL);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(pFile, NULL);

    void* pResource =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pResource, NULL);

    mpLayout = RPSysLayout::create(NULL, pAccessor, "bblGuide_00.brlyt");

    for (i = 0; i < cAnmNum; i++) {
        mppAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, sAnmNames[i]);
    }

    for (i = 0; i < cPaneNum; i++) {
        mppPanes[i] = mpLayout->findPane(sPaneNames[i]);
    }

    for (i = 0; i < cTextBoxNum; i++) {
        mppTextBoxes[i] = mpLayout->findTextBox(sTextBoxNames[i]);
        mppTextBoxes[i]->setText(L"");
    }
}

/**
 * @brief Hides the guide at once
 */
void RPBsbLytGuide::Reset() {
    mTimer = -1.0f;
    mIsShown = false;
    mIsEnd = false;
    mStep = cStep_None;
    mHold = 0.0f;

    for (int i = 0; i < cPaneNum; i++) {
        SetPaneVisible(i, false);
    }
}

/**
 * @brief Draws the guide while it is shown
 */
void RPBsbLytGuide::Draw() {
    if (mIsShown) {
        mpLayout->draw();
    }
}

/**
 * @brief Goes through the steps of the page and updates the layout
 * @details mTimer counts down once per frame. A step ends when it reaches 0.
 */
void RPBsbLytGuide::Calc() {
    if (!mIsShown) {
        return;
    }

    if (mTimer > 0.0f) {
        mTimer -= 1.0f;
    }

    if (mStep == cStep_Fade) {
        CalcFade();
    }

    if (0.0f == mTimer) {
        switch (mStep) {
        case cStep_None: {
            mTimer = -1.0f;
            break;
        }

        case cStep_TitleIn: {
            mStep = cStep_Hold0;
            mTimer = mHold;
            break;
        }

        case cStep_Hold0: {
            mStep = cStep_Out0;
            StartOut();
            break;
        }

        case cStep_Out0: {
            // End was called during this step
            if (mIsEnd) {
                for (int i = 0; i < cPaneNum; i++) {
                    SetPaneVisible(i, false);
                }

                mStep = cStep_None;
                mIsShown = false;
            } else {
                mStep = cStep_In1;
                SetPicture();
                StartIn();
            }
            break;
        }

        case cStep_In1: {
            mStep = cStep_Hold1;
            mTimer = mHold;
            break;
        }

        case cStep_Hold1: {
            mStep = cStep_Out1;
            StartTitleOut();
            StartOut();
            break;
        }

        case cStep_Out1: {
            for (int i = 0; i < cPaneNum; i++) {
                SetPaneVisible(i, false);
            }

            mStep = cStep_None;
            mIsShown = false;
            break;
        }

        case cStep_Fade: {
            for (int i = 0; i < cPaneNum; i++) {
                SetPaneVisible(i, false);
            }

            mStep = cStep_None;
            mIsShown = false;
            break;
        }
        }
    }

    mpLayout->calc();
}

void RPBsbLytGuide::Exit() {}

/**
 * @brief Shows a page
 *
 * @param page Page (EPage)
 * @param frames Length of the page in frames, with both parts and their
 * animations. With a negative length the two parts keep the hold time of the
 * page before, or 0 after Reset. The game does not do that.
 */
void RPBsbLytGuide::Start(int page, int frames) {
    mPage = page;
    mIsShown = true;
    mIsEnd = false;
    mStep = cStep_TitleIn;

    for (int i = 0; i < cPaneNum; i++) {
        mppPanes[i]->SetAlpha(255);
    }

    SetPicture();

    StartIn();

    PlayAnm(cAnm_TitleIn, cPane_Title);
    SetPaneVisible(cPane_Title, true);
    SetPaneVisible(cPane_TitleBg0, true);
    SetPaneVisible(cPane_TitleBg1, true);
    SetPaneVisible(cPane_TitleText, true);
    mTimer = mLength;

    int title;
    switch (page) {
    case EPage_BatRight:
    case EPage_BatLeft: {
        title = EMessage_Bat;
        break;
    }

    case EPage_PitchRight:
    case EPage_PitchLeft: {
        title = EMessage_Pitch;
        break;
    }
    }

    u16 id = sMessageIDs[title];
    mppTextBoxes[cText_Title]->setMessage(mpMessage, id, 0);
    mppTextBoxes[cText_TitleShadow]->setMessage(mpMessage, id, 0);

    // Each part takes half of the time
    if (frames >= 0) {
        mHold = 0.5f * frames - mTimer -
                (mppAnms[cAnm_BgOut]->getEndFrame() -
                 mppAnms[cAnm_BgOut]->getStartFrame());

        if (mHold < 0.0f) {
            mHold = 0.0f;
        }
    }
}

/**
 * @brief Sets the picture and the texts of the part that mStep belongs to
 */
void RPBsbLytGuide::SetPicture() {
    u16 anm = cAnm_PictureR;
    u16 pane;
    u32 frame;
    int title;
    int text;

    switch (mPage) {
    case EPage_BatRight:
    case EPage_PitchRight: {
        pane = cPane_PictureR;
        break;
    }

    case EPage_BatLeft:
    case EPage_PitchLeft: {
        anm = cAnm_PictureL;
        pane = cPane_PictureL;
        break;
    }
    }

    switch (mStep) {
    // First part
    case cStep_TitleIn:
    case cStep_Hold0:
    case cStep_Out0: {
        switch (mPage) {
        case EPage_BatRight:
        case EPage_BatLeft: {
            frame = 3;
            title = EMessage_BatHold;
            text = EMessage_BatHoldText;
            break;
        }

        case EPage_PitchRight:
        case EPage_PitchLeft: {
            frame = 2;
            title = EMessage_PitchThrow;
            text = EMessage_PitchThrowText;
            break;
        }
        }
        break;
    }

    // Second part
    case cStep_In1:
    case cStep_Hold1:
    case cStep_Out1: {
        switch (mPage) {
        case EPage_BatRight:
        case EPage_BatLeft: {
            frame = 1;
            title = EMessage_BatSwing;
            text = EMessage_BatSwingText;
            break;
        }

        case EPage_PitchRight:
        case EPage_PitchLeft: {
            frame = 0;
            title = EMessage_PitchBreaking;
            text = EMessage_PitchBreakingText;
            break;
        }
        }
        break;
    }
    }

    SetAnmFrame(anm, pane, frame);

    mppTextBoxes[cText_PictureTitleR]->setMessage(mpMessage, sMessageIDs[title],
                                                  0);
    mppTextBoxes[cText_PictureTitleL]->setMessage(mpMessage, sMessageIDs[title],
                                                  0);
    mppTextBoxes[cText_Explain]->setMessage(mpMessage, sMessageIDs[text], 0);
}

/**
 * @brief Hides the page early
 * @details When the first part is going out, only the second part is left out.
 * When the second part is going out, nothing changes. In every other step the
 * animations stop and everything fades out.
 */
void RPBsbLytGuide::End() {
    if (mStep == cStep_Out0) {
        mIsEnd = true;
        StartTitleOut();
    } else if (mStep == cStep_Out1) {
        mIsEnd = true;
    } else {
        mStep = cStep_Fade;
        mTimer = FADE_LENGTH;

        for (u8 i = 0; i < cAnmNum; i++) {
            mpLayout->unbindAnmObj(mppAnms[i]);
        }
    }
}

// MATCH: The functions below are inlined everywhere, so the linker strips them.
// The order of the constants shows that CalcFade comes last.

/**
 * @brief Starts the animations that bring a part in
 */
void RPBsbLytGuide::StartIn() {
    PlayAnm(cAnm_BgIn, cPane_Bg);
    SetPaneVisible(cPane_Bg, true);
    mTimer = mLength;

    switch (mPage) {
    case EPage_BatRight:
    case EPage_PitchRight: {
        PlayAnm(cAnm_GuideIn, cPane_PictureR);
        SetPaneVisible(cPane_PictureR, true);
        SetPaneVisible(cPane_PictureL, false);
        break;
    }

    case EPage_BatLeft:
    case EPage_PitchLeft: {
        PlayAnm(cAnm_GuideIn, cPane_PictureL);
        SetPaneVisible(cPane_PictureR, false);
        SetPaneVisible(cPane_PictureL, true);
        break;
    }
    }
}

/**
 * @brief Starts the animations that take a part out
 */
void RPBsbLytGuide::StartOut() {
    PlayAnm(cAnm_BgOut, cPane_Bg);
    mTimer = mLength;

    switch (mPage) {
    case EPage_BatRight:
    case EPage_PitchRight: {
        PlayAnm(cAnm_GuideOut, cPane_PictureR);
        break;
    }

    case EPage_BatLeft:
    case EPage_PitchLeft: {
        PlayAnm(cAnm_GuideOut, cPane_PictureL);
        break;
    }
    }
}

void RPBsbLytGuide::StartTitleOut() {
    PlayAnm(cAnm_TitleOut, cPane_Title);
    mTimer = mLength;
}

/**
 * @brief Makes the panes more transparent during cStep_Fade
 */
void RPBsbLytGuide::CalcFade() {
    for (int i = 0; i < cPaneNum; i++) {
        mppPanes[i]->SetAlpha(255.0f * mTimer / FADE_LENGTH);
    }
}
