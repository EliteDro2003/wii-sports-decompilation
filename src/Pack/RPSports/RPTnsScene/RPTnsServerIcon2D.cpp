#include <Pack/RPSports/RPTnsScene/RPTnsServerIcon2D.h>

#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <nw4r/math.h>

//! Height of the icon above the feet of the player
static const f32 ICON_HEIGHT = 14.0f;

RPTnsServerIcon2DItem::RPTnsServerIcon2DItem() : mFlags(0) {}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsServerIcon2DItem::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "serverIcon.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "serverIcon_00.brlyt");

    mpAnmPoint = mpLayout->createAnmObj(NULL, pAccessor,
                                        "serverIcon_00_point_00.brlan");
    mpAnmOut =
        mpLayout->createAnmObj(NULL, pAccessor, "serverIcon_00_out_00.brlan");
    mpAnmIn =
        mpLayout->createAnmObj(NULL, pAccessor, "serverIcon_00_in_00.brlan");

    mpPaneRoot = mpLayout->findPane("N_serverIcon_00");
    mpPaneWindow = mpLayout->findPane("W_serverIcon_00");
    mpPaneMark = mpLayout->findPane("P_serverMark_00");
    mpPaneText = mpLayout->findPane("T_server_00");
    mpText = mpLayout->findTextBox("T_server_00");
}

/**
 * @brief Forgets the player and hides the icon
 */
void RPTnsServerIcon2DItem::OnReset() {
    mpPlayer = NULL;
    mFlags = EFlag_Finished;
}

/**
 * @brief Updates the in/out animation and moves the icon above the player
 *
 * @details After the out animation, the icon goes back to its pool.
 */
void RPTnsServerIcon2DItem::OnUpdate() {
    // Start the in or the out animation when EFlag_Show changes
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;

            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObjToPane(mpAnmIn, mpPaneWindow);
            mpLayout->bindAnmObjToPane(mpAnmIn, mpPaneMark);
            mpLayout->bindAnmObjToPane(mpAnmIn, mpPaneText);
            mpLayout->bindAnmObjToPane(mpAnmPoint, mpPaneMark);
            mpAnmPoint->play();
            mpAnmIn->play();
        } else if (mpAnmIn->isFinished()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);

            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObjToPane(mpAnmOut, mpPaneWindow);
            mpLayout->bindAnmObjToPane(mpAnmOut, mpPaneMark);
            mpLayout->bindAnmObjToPane(mpAnmOut, mpPaneText);
            mpLayout->bindAnmObjToPane(mpAnmPoint, mpPaneMark);
            mpAnmOut->play();
        } else if (mpAnmOut->isFinished()) {
            mFlags |= EFlag_Finished;
            mpPool->Free(this);
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    // Follow the player on the screen
    nw4r::math::VEC3 pos = mpPlayer->mPos;
    pos.y += ICON_HEIGHT;

    nw4r::math::VEC3 screen;
    BOOL visible = RPTnsMain::GetInstance()->GetDrawManager()->WorldToScreen(
        mViewNo, &pos, &screen);
    mpPaneRoot->SetVisible(visible);
    RPTnsMain::GetInstance()->GetDrawManager()->AdjustAspect(&screen, &screen);
    mpPaneRoot->SetTranslate(screen);

    mpLayout->calc();
}

/**
 * @brief Draws the icon
 */
void RPTnsServerIcon2DItem::OnDraw() {
    mpLayout->draw();
}

/**
 * @brief Resets the icon and attaches it to a player
 *
 * @param pPlayer Player to follow
 * @param viewNo View number
 * @param mark Text in the icon: 0 for "Server", 1 for "Miss"
 */
inline void RPTnsServerIcon2DItem::Setup(RPTnsPlayer* pPlayer, int viewNo,
                                         int mark) {
    Reset();
    mViewNo = viewNo;
    mpPlayer = pPlayer;

    // SP_MSG_21100_000 and SP_MSG_21110_000 of sports_message.h
    const u32 groups[] = {0x526C, 0x5276};
    const u32 indices[] = {0, 0};
    mpText->setMessage(RPTnsMain::GetInstance()->GetMessage(), groups[mark],
                       indices[mark]);
}

RPTnsServerIcon2D::RPTnsServerIcon2D() {
    mpPool = new RPTnsObjPool<RPTnsServerIcon2DItem>(ITEM_MAX);

    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->SetPool(mpPool);
    } while (--i >= 0);
}

/**
 * @brief Loads the layout of every icon
 */
void RPTnsServerIcon2D::OnLoadResource() {
    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Removes every icon at once
 */
void RPTnsServerIcon2D::OnReset() {
    mpPool->FreeAll();

    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);
}

/**
 * @brief Updates the icons in use
 */
void RPTnsServerIcon2D::OnUpdate() {
    RPTnsServerIcon2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Update();
    }
}

/**
 * @brief Draws the icons in use
 */
void RPTnsServerIcon2D::OnDraw() {
    RPTnsServerIcon2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Draw();
    }
}

/**
 * @brief Shows an icon above a player in every view
 *
 * @details The sequences call this in each frame of the wait for the serve, and
 * each call takes new icons from the pool. So all four are soon in use, on top
 * of each other: four in one view, or two in each half of a split screen.
 *
 * @param pPlayer Player to follow
 * @param mark Text in the icon, see RPTnsServerIcon2DItem::Setup. The game
 * always passes 0
 */
void RPTnsServerIcon2D::Show(RPTnsPlayer* pPlayer, int mark) {
    int i = RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit ? 1 : 0;
    do {
        RPTnsServerIcon2DItem* pItem = mpPool->Alloc();
        if (pItem == NULL) {
            break;
        }

        pItem->Setup(pPlayer, i, mark);
        pItem->Show();
    } while (--i >= 0);
}

/**
 * @brief Starts the out animation of every icon
 */
void RPTnsServerIcon2D::Hide() {
    RPTnsServerIcon2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Hide();
    }
}
