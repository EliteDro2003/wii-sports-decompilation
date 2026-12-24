#include <Pack/RPSports/RPTnsScene/RPTnsLytCamera.h>

#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

RPTnsLytCamera::~RPTnsLytCamera() {}

RPTnsLytCamera::RPTnsLytCamera() : mFlags(0) {}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytCamera::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "tnsCamera_00.brlyt");

    const char* const anmNames[EAnm_Max] = {"tnsCamera_00_upDown_00.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {"N_cameraRoot_00",
                                              "N_camera_00"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);
}

/**
 * @brief Hides the icon and starts its up and down animation
 */
void RPTnsLytCamera::OnReset() {
    mFlags = 0;

    StartAnm(EAnm_UpDown, EPane_Camera);
    mpAnms[EAnm_UpDown]->setRate(1.0f);

    mpPanes[EPane_Root]->SetVisible(false);
}

/**
 * @brief Shows or hides the icon, and updates its animation
 */
void RPTnsLytCamera::OnUpdate() {
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mpPanes[EPane_Root]->SetVisible(true);
        }
    } else {
        if (!(mFlags & EFlag_Open)) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~EFlag_Open;
            mpPanes[EPane_Root]->SetVisible(false);
        }
    }

    mpLayout->calc();
}

/**
 * @brief Draws the icon while it is visible
 */
void RPTnsLytCamera::OnDraw() {
    if (mFlags & EFlag_Open) {
        mpLayout->draw();
    }
}

/**
 * @brief Shows the icon from the next update on
 */
void RPTnsLytCamera::Show() {
    mFlags |= EFlag_Show;
}

/**
 * @brief Hides the icon from the next update on
 */
void RPTnsLytCamera::Hide() {
    mFlags &= ~EFlag_Show;
}
