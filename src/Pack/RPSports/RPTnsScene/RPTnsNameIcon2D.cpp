#include <Pack/RPSports/RPTnsScene/RPTnsNameIcon2D.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <egg/core.h>

//! Message group with the name of a player
static const u32 MESSAGE_GROUP = 0x529E;

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsNameIcon2DItem::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "tnsNameIco_00.brlyt");

    const char* const anmNames[EAnm_Max] = {
        "tnsNameIco_00_offIndi_00.brlan", "tnsNameIco_00_onIndi_01.brlan",
        "tnsNameIco_00_in_00.brlan", "tnsNameIco_00_out_00.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {
        "N_nameRoot_00",    "N_name_00",        "P_indi_00",
        "P_indi_01",        "P_indi_02",        "P_indi_03",
        "N_indiRoot_00",    "P_playerColor_00", "P_playerColor_01",
        "P_playerColor_02", "N_player_00"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[] = {"T_name_00", "T_name_01"};
    i = 2 - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);
}

/**
 * @brief Hides the icon at once and forgets the player
 */
void RPTnsNameIcon2DItem::OnReset() {
    mViewNo = 0;
    mpPlayer = NULL;
    mFlags = EFlag_Finished;

    mpLayout->unbindAllAnmObj();
    BindAnm(EAnm_Out, EPane_Name);
    mpAnms[EAnm_Out]->playFromEnd();
}

/**
 * @brief Updates the in/out animation and moves the icon above the player
 */
void RPTnsNameIcon2DItem::OnUpdate() {
    mpLayout->unbindAllAnmObj();

    if (mFlags & EFlag_Show) {
        BindAnm(EAnm_In, EPane_Name);

        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;
            mpAnms[EAnm_In]->play();
        } else if (mpAnms[EAnm_In]->isFinished()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        BindAnm(EAnm_Out, EPane_Name);

        if (IsClosed()) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            mpAnms[EAnm_Out]->play();
        } else if (mpAnms[EAnm_Out]->isFinished()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    // Position above the player. If WorldToScreen fails, it does not set the
    // result. With the clamp, the icon stays visible even then
    nw4r::math::VEC3 pos = mpPlayer->mPos;
    pos.y += 6.5f;

    nw4r::math::VEC3 screen;
    BOOL visible = RPTnsMain::GetInstance()->GetDrawManager()->WorldToScreen(
        mViewNo, &pos, &screen);
    RPTnsMain::GetInstance()->GetDrawManager()->AdjustAspect(&screen, &screen);
    screen.y += -35.0f;

    if (mpParent->IsClamp()) {
        // Keep the icon between the left and the right edge of the screen
        f32 limit = EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE
                        ? 217.0f
                        : 195.0f;
        if (screen.x > limit) {
            screen.x = limit;
        } else if (screen.x < -limit) {
            screen.x = -limit;
        }

        // Keep the icon inside its half of the split screen
        if (RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit) {
            f32 center = EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE
                             ? 64.0f
                             : 87.0f;
            if (mViewNo == 0) {
                if (screen.x > -center) {
                    screen.x = -center;
                }
            } else if (screen.x < center) {
                screen.x = center;
            }
        }

        mpPanes[EPane_Root]->SetVisible(true);
    } else {
        mpPanes[EPane_Root]->SetVisible(visible);
    }

    mpPanes[EPane_Root]->SetTranslate(screen);

    // Lights with the controller number. A CPU has none
    int channel = mpPlayer->mpData->GetChannel();

    if (channel < 0) {
        mpPanes[EPane_IndiRoot]->SetVisible(false);
    } else {
        mpPanes[EPane_IndiRoot]->SetVisible(true);

        int i = INDI_MAX - 1;
        do {
            if (i == EGG::CoreControllerMgr::instance()
                         ->getNthController(channel)
                         ->getChannelID()) {
                BindAnm(EAnm_IndiOn, EPane_Indi + i);
            } else {
                BindAnm(EAnm_IndiOff, EPane_Indi + i);
            }
        } while (--i >= 0);
    }

    if (channel >= 0) {
        RPSysLayout::castToPicture(mpPanes[EPane_Color + 0])
            ->applyPlayerColor(channel);
        RPSysLayout::castToPicture(mpPanes[EPane_Color + 1])
            ->applyPlayerColor(channel);
        RPSysLayout::castToPicture(mpPanes[EPane_Color + 2])
            ->applyPlayerColor(channel);
    } else {
        RPSysLayout::castToPicture(mpPanes[EPane_Color + 0])->applyCpuColor();
        RPSysLayout::castToPicture(mpPanes[EPane_Color + 1])->applyCpuColor();
        RPSysLayout::castToPicture(mpPanes[EPane_Color + 2])->applyCpuColor();
    }

    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();
    mpTexts[0]->setMessage(pMessage, MESSAGE_GROUP, 0, 1,
                           mpPlayer->mpData->mpName);
    mpTexts[1]->setMessage(pMessage, MESSAGE_GROUP, 0, 1,
                           mpPlayer->mpData->mpName);

    mpLayout->calc();
}

/**
 * @brief Draws the layout and the Mii icon
 */
void RPTnsNameIcon2DItem::OnDraw() {
    if (IsClosed()) {
        return;
    }

    mpLayout->draw();

    if (mpPanes[EPane_Root]->IsVisible()) {
        // The icon is not part of the layout, so give it the alpha of the pane
        GXColor color = {255, 255, 255, 0};
        color.a = mpPanes[EPane_Name]->GetGlbAlpha();

        nw4r::lyt::Pane* pPane = mpPanes[EPane_Icon];
        RPSysKokeshiIcon* pIcon =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetColorIcon(
                mpPlayer->mIndex);
        RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(), pPane,
                                     pIcon, color);
    }

    RPGrpRenderer::BeginDraw2D();
}

RPTnsNameIcon2D::RPTnsNameIcon2D() {
    int i = ITEM_MAX - 1;
    do {
        mpItems[i] = new RPTnsNameIcon2DItem();
        mpItems[i]->SetParent(this);
    } while (--i >= 0);

    mIsClamp = TRUE;
}

/**
 * @brief Loads the resources of the four icons
 */
void RPTnsNameIcon2D::OnLoadResource() {
    int i = ITEM_MAX - 1;
    do {
        mpItems[i]->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Hides the four icons at once
 */
void RPTnsNameIcon2D::OnReset() {
    mWaitTime = 0;

    int i = ITEM_MAX - 1;
    do {
        mpItems[i]->Reset();
    } while (--i >= 0);
}

/**
 * @brief Counts down the wait time and updates the four icons
 */
void RPTnsNameIcon2D::OnUpdate() {
    if (--mWaitTime < 0) {
        mWaitTime = 0;
    }

    int i = ITEM_MAX - 1;
    do {
        mpItems[i]->Update();
    } while (--i >= 0);
}

/**
 * @brief Draws the icons from the farthest player to the nearest one
 * @details The distance is always the one from the camera of view 0, also for
 * the icons of view 1.
 */
void RPTnsNameIcon2D::OnDraw() {
    struct Entry {
        int index;
        f32 depth;
    };
    Entry entries[ITEM_MAX];

    int i = ITEM_MAX - 1;
    do {
        entries[i].index = i;

        RPTnsPlayer* pPlayer = mpItems[i]->GetPlayer();
        if (pPlayer == NULL) {
            entries[i].depth = 0.0f;
        } else {
            const RPTnsCameraBase* pCamera = RPTnsMain::GetInstance()
                                                 ->GetDrawManager()
                                                 ->GetCameraManager(0)
                                                 ->mpCurrent;
            // The camera looks along the negative z axis
            nw4r::math::VEC3 diff = pCamera->mPos - pPlayer->mPos;
            entries[i].depth = pCamera->mDir.z.x * diff.x +
                               pCamera->mDir.z.y * diff.y +
                               pCamera->mDir.z.z * diff.z;
        }
    } while (--i >= 0);

    // Sort by distance, the farthest one last
    i = ITEM_MAX - 1;
    do {
        int j = i - 1;
        do {
            if (entries[i].depth < entries[j].depth) {
                Entry temp = entries[i];
                entries[i] = entries[j];
                entries[j] = temp;
            }
        } while (--j >= 0);
    } while (--i >= 1);

    i = ITEM_MAX - 1;
    do {
        mpItems[entries[i].index]->Draw();
    } while (--i >= 0);
}

/**
 * @brief Shows the icon of every player, unless the wait time is running
 * @details On a split screen, each icon is only in the view of the player's
 * team.
 */
void RPTnsNameIcon2D::Show() {
    if (mWaitTime > 0) {
        return;
    }

    RPTnsPlayerManager* pPlayerManager =
        RPTnsMain::GetInstance()->GetPlayerManager();

    if (RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit) {
        int i = ITEM_MAX - 1;
        do {
            RPTnsPlayer* pPlayer = pPlayerManager->GetPlayer(i);
            mpItems[i]->Show(pPlayer->GetTeam(), pPlayer);
        } while (--i >= 0);
    } else {
        int i = ITEM_MAX - 1;
        do {
            mpItems[i]->Show(0, pPlayerManager->GetPlayer(i));
        } while (--i >= 0);
    }
}

/**
 * @brief Hides every icon and clears the wait time
 */
void RPTnsNameIcon2D::Hide() {
    mWaitTime = 0;

    int i = ITEM_MAX - 1;
    do {
        mpItems[i]->Hide();
    } while (--i >= 0);
}
