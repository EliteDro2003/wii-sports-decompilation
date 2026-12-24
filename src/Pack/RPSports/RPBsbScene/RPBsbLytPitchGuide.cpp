#include <Pack/RPSports/RPBsbScene/RPBsbLytPitchGuide.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>

// NOTE: The names of the static variables are guesses.

static const u16 sMessageIDs[] = {0x594C}; // "Swing to pitch."

RPBsbLytPitchGuide::~RPBsbLytPitchGuide() {}

/**
 * @brief Creates the tables
 */
void RPBsbLytPitchGuide::Create() {
    mppAnms = new RPSysLytAnmObj*[cAnmNum];
    mppPanes = new nw4r::lyt::Pane*[cPaneNum];
    mppTextBoxes = new RPSysLytTextBox*[cTextBoxNum];
}

/**
 * @brief Loads the layout and the animation, and sets the text
 */
void RPBsbLytPitchGuide::LoadResource() {
    static const char* sAnmNames[] = {"bblGuide_01_inoutPGuide_00.brlan"};
    static const char* sPaneNames[] = {"N_guide_00"};
    static const char* sTextBoxNames[] = {"T_title_00"};

    u16 i;

    EGG::Archive* pArchive =
        RPSysResourceManager::LoadGameLocalArchive(-1, NULL);
    void* pFile = RPSysResourceManager::GetFileFromArchive(
        pArchive, "baseball.arc", NULL);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(pFile, NULL);

    void* pResource =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    RPSysMessage* pMessage = new RPSysMessage(pResource, NULL);

    mpLayout = RPSysLayout::create(NULL, pAccessor, "bblGuide_01.brlyt");

    for (i = 0; i < cAnmNum; i++) {
        mppAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, sAnmNames[i]);
    }

    for (i = 0; i < cPaneNum; i++) {
        mppPanes[i] = mpLayout->findPane(sPaneNames[i]);
    }

    for (i = 0; i < ARRAY_SIZE(sTextBoxNames); i++) {
        mpLayout->findTextBox(sTextBoxNames[i])
            ->setMessage(pMessage, sMessageIDs[i], 0);
    }
}

/**
 * @brief Hides the picture at once
 */
void RPBsbLytPitchGuide::Reset() {
    mTimer = -1;
    mIsShown = false;
    mStep = cStep_None;
    mHold = 0;
}

/**
 * @brief Draws the picture while it is shown
 */
void RPBsbLytPitchGuide::Draw() {
    if (mIsShown) {
        mpLayout->draw();
    }
}

/**
 * @brief Goes through the steps and updates the layout
 * @details mTimer counts down once per frame. A step ends when it reaches 0.
 */
void RPBsbLytPitchGuide::Calc() {
    if (!mIsShown) {
        return;
    }

    if (mTimer > 0) {
        mTimer--;
    }

    if (mTimer == 0) {
        switch (mStep) {
        case cStep_None: {
            mTimer = -1;
            break;
        }

        case cStep_In: {
            mStep = cStep_Hold;
            mTimer = mHold;
            break;
        }

        case cStep_Hold: {
            int type = mType;
            mStep = cStep_Out;
            End(type);
            break;
        }

        case cStep_Out: {
            mStep = cStep_None;
            mTimer = -1;
            mIsShown = false;
            break;
        }
        }
    }

    mpLayout->calc();
}

/**
 * @brief Shows the picture
 *
 * @param type Only 0 plays an animation. The game always uses 0.
 * @param frames Length in frames, with both animations. With a negative length
 * the picture stays until End. The game always uses -1.
 */
void RPBsbLytPitchGuide::Start(int type, int frames) {
    mType = type;
    mIsShown = true;
    mStep = cStep_In;

    switch (type) {
    case 0: {
        PlayAnm(0, 0);
        break;
    }
    }

    mTimer = mLength;
    SetPaneVisible(0, true);

    if (frames >= 0) {
        mHold = frames - mTimer * 2;

        if (mHold < 0) {
            mHold = 0;
        }
    } else {
        mHold = frames;
    }
}

/**
 * @brief Hides the picture
 *
 * @param type Only 0 plays an animation
 */
void RPBsbLytPitchGuide::End(int type) {
    switch (type) {
    case 0: {
        PlayAnmReverse(0, 0);
        break;
    }
    }

    mTimer = mLength;
    mStep = cStep_Out;
}
