#include <Pack/RPSports/RPTnsScene/RPTnsLytTrainingPoint.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

//! Message group with the unit of the points
static const u32 MESSAGE_GROUP = 0x533E;

RPTnsLytTrainingPoint::~RPTnsLytTrainingPoint() {}

RPTnsLytTrainingPoint::RPTnsLytTrainingPoint() : mFlags(0) {}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytTrainingPoint::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "training_00.brlyt");

    const char* const anmNames[EAnm_Max] = {"training_00_in_00.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {"N_point_00"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[EText_Max] = {"T_point_00", "T_point_01",
                                              "T_point_02", "T_point_03",
                                              "T_point_04", "T_point_05"};
    i = EText_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);

    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();
    mpTexts[EText_Singular]->setMessage(pMessage, MESSAGE_GROUP, 0);
    mpTexts[EText_SingularShadow]->setMessage(pMessage, MESSAGE_GROUP, 0);
    mpTexts[EText_Plural]->setMessage(pMessage, MESSAGE_GROUP, 1);
    mpTexts[EText_PluralShadow]->setMessage(pMessage, MESSAGE_GROUP, 1);
}

/**
 * @brief Hides the layout and clears the points
 */
void RPTnsLytTrainingPoint::OnReset() {
    mFlags = EFlag_Finished;
    mpLayout->startDynAnmOut(0);

    mPoint = -1;
    SetPoint(0);
}

/**
 * @brief Updates the in/out animation and the point text
 */
void RPTnsLytTrainingPoint::OnUpdate() {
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

    RPSysStringUtility::GetStringHalfSizeNumber(mPoint, mPointStr,
                                                POINT_STR_MAX, false);
    mpTexts[EText_Number]->setText(mPointStr);
    mpTexts[EText_NumberShadow]->setText(mPointStr);

    BOOL isSingular = RPSysStringUtility::IsSingular(mPoint);
    mpTexts[EText_Singular]->SetVisible(isSingular);
    mpTexts[EText_SingularShadow]->SetVisible(isSingular);
    mpTexts[EText_Plural]->SetVisible(!isSingular);
    mpTexts[EText_PluralShadow]->SetVisible(!isSingular);

    mpLayout->calc();
}

/**
 * @brief Draws the layout, unless it is fully hidden
 */
void RPTnsLytTrainingPoint::OnDraw() {
    if (!IsClosed()) {
        mpLayout->draw();
    }
}

/**
 * @brief Makes the next update start the in animation
 */
void RPTnsLytTrainingPoint::Show() {
    mFlags |= EFlag_Show;
}

/**
 * @brief Makes the next update start the out animation
 */
void RPTnsLytTrainingPoint::Hide() {
    mFlags &= ~EFlag_Show;
}

/**
 * @brief Sets the number of points, and animates the counter if it changed
 */
void RPTnsLytTrainingPoint::SetPoint(s32 point) {
    if (mPoint != point) {
        StartAnm(EAnm_Change, EPane_Point);
    }

    mPoint = point;
}
