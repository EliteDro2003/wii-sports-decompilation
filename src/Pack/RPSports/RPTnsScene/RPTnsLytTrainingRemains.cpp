#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingRemains.h>

#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

//! Message group with the label "Balls left"
static const u32 MESSAGE_GROUP_BALL = 0x5410;
//! Message group with the label "Targets left"
static const u32 MESSAGE_GROUP_TARGET = 0x5406;

RPTnsLytTrainingRemains::~RPTnsLytTrainingRemains() {}

RPTnsLytTrainingRemains::RPTnsLytTrainingRemains() : mFlags(0) {}

/**
 * @brief Creates the layout, finds its animations and panes, and sets the label
 */
void RPTnsLytTrainingRemains::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "training_01.brlyt");

    const char* const anmNames[EAnm_Max] = {"training_01_blink_00.brlan",
                                            "training_01_in_00.brlan",
                                            "training_01_in_01.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {"N_remains_00", "T_remains_03"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[EText_Max] = {"T_remains_00", "T_remains_01",
                                              "T_remains_02", "T_remains_03"};
    i = EText_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);

    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();
    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Renzoku:
    case RPTnsConfig::EGameMode_Neraiuchi: {
        mpTexts[EText_LabelShadow]->setMessage(pMessage, MESSAGE_GROUP_BALL, 0);
        mpTexts[EText_Label]->setMessage(pMessage, MESSAGE_GROUP_BALL, 0);
        break;
    }

    case RPTnsConfig::EGameMode_Kabeuchi: {
        mpTexts[EText_LabelShadow]->setMessage(pMessage, MESSAGE_GROUP_TARGET,
                                               0);
        mpTexts[EText_Label]->setMessage(pMessage, MESSAGE_GROUP_TARGET, 0);
        break;
    }
    }
}

/**
 * @brief Hides the layout and clears the counter
 */
void RPTnsLytTrainingRemains::OnReset() {
    mFlags = EFlag_Finished;
    mpLayout->startDynAnmOut(0);

    mRemains = -1;
    SetRemains(0);
    mpAnms[EAnm_Blink]->play();
}

/**
 * @brief Updates the in/out animation and the number text
 */
void RPTnsLytTrainingRemains::OnUpdate() {
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;
            mpLayout->startDynAnmIn(0);
        } else if (mpLayout->isFinishedDynAnmIn()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (IsClosed()) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            mpLayout->startDynAnmOut(0);
        } else if (mpLayout->isFinishedDynAnmOut()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    RPSysStringUtility::GetStringHalfSizeNumber(mRemains, mRemainsStr,
                                                REMAINS_STR_MAX, false);
    mpTexts[EText_Number]->setText(mRemainsStr);
    mpTexts[EText_NumberShadow]->setText(mRemainsStr);

    mpLayout->calc();
}

/**
 * @brief Draws the layout, unless it is fully hidden
 */
void RPTnsLytTrainingRemains::OnDraw() {
    if (!IsClosed()) {
        mpLayout->draw();
    }
}

/**
 * @brief Makes the next update start the in animation
 */
void RPTnsLytTrainingRemains::Show() {
    mFlags |= EFlag_Show;
}

/**
 * @brief Makes the next update start the out animation
 */
void RPTnsLytTrainingRemains::Hide() {
    mFlags &= ~EFlag_Show;
}

/**
 * @brief Sets the number left, and animates the counter if it changed
 */
void RPTnsLytTrainingRemains::SetRemains(s32 remains) {
    if (mRemains != remains) {
        StartAnm(EAnm_Change, EPane_Remains);
    }

    mRemains = remains;
}
