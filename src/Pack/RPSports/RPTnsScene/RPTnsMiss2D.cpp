#include <Pack/RPSports/RPTnsScene/RPTnsMiss2D.h>

#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

//! Message group with the texts
static const u32 MESSAGE_GROUP = 0x5280;

RPTnsMiss2DItem::RPTnsMiss2DItem() : mFlags(0) {}

/**
 * @brief Creates the layout and finds its panes
 */
void RPTnsMiss2DItem::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "miss.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "miss_00.brlyt");

    mpPaneRoot = mpLayout->findPane("N_arrowPoint_00");
    mpTexts[0] = mpLayout->findTextBox("T_miss_00");
    mpTexts[1] = mpLayout->findTextBox("T_miss_01");
}

/**
 * @brief Hides the text at once
 */
void RPTnsMiss2DItem::OnReset() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mTime = -1;
    mFlags = EFlag_Finished;
    mpTarget = NULL;
}

/**
 * @brief Counts down the time and moves the text to its position
 */
void RPTnsMiss2DItem::OnUpdate() {
    // A text that ends here is moved one last time, but not drawn anymore
    if (mTime > 0 && --mTime == 0) {
        Hide();
    }

    if (!(mFlags & EFlag_Show)) {
        mpPool->Free(this);
    }

    if (mpTarget != NULL) {
        mPos = *mpTarget;
        mPos.y += 2.0f;
    }

    nw4r::math::VEC3 screen;
    BOOL visible = RPTnsMain::GetInstance()->GetDrawManager()->WorldToScreen(
        mViewNo, &mPos, &screen);
    mpPaneRoot->SetVisible(visible);

    // Keep the arrow above the bottom of the screen, on the line from the
    // position to the center
    f32 bottom = 0.5f * -RPGrpScreen::GetSizeYMax() + 20.0f;
    if (screen.y <= bottom) {
        screen.x *= bottom / screen.y;
        screen.y = bottom;
    }

    RPTnsMain::GetInstance()->GetDrawManager()->AdjustAspect(&screen, &screen);
    mpPaneRoot->SetTranslate(screen);

    mpLayout->calc();
}

void RPTnsMiss2DItem::OnDraw() {
    mpLayout->draw();
}

/**
 * @brief Resets the text and sets what it shows
 *
 * @param viewNo View number
 * @param rPos Position to point at
 * @param pTarget Position to follow, or NULL to stay at rPos
 * @param message Text, see RPTnsMiss2D::EMessage
 * @param time Updates until the text goes away (the one of this frame counts),
 * or a negative number to keep it
 */
inline void RPTnsMiss2DItem::Setup(int viewNo, const nw4r::math::VEC3& rPos,
                                   const nw4r::math::VEC3* pTarget, int message,
                                   int time) {
    Reset();
    mViewNo = viewNo;
    mPos = rPos;
    mTime = time;
    mpTarget = pTarget;

    // Index: RPTnsMiss2D::EMessage
    const u32 groups[] = {MESSAGE_GROUP, MESSAGE_GROUP, MESSAGE_GROUP};
    const u32 indices[] = {1, 2, 3};
    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();
    mpTexts[0]->setMessage(pMessage, groups[message], indices[message]);
    mpTexts[1]->setMessage(pMessage, groups[message], indices[message]);
}

RPTnsMiss2D::RPTnsMiss2D() {
    mpPool = new RPTnsObjPool<RPTnsMiss2DItem>(ITEM_MAX);

    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->SetPool(mpPool);
    } while (--i >= 0);
}

/**
 * @brief Loads the resources of every text in the pool
 */
void RPTnsMiss2D::OnLoadResource() {
    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

/**
 * @brief Removes every text
 */
void RPTnsMiss2D::OnReset() {
    mpPool->FreeAll();

    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);
}

/**
 * @brief Updates the texts in use
 */
void RPTnsMiss2D::OnUpdate() {
    RPTnsMiss2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Update();
    }
}

/**
 * @brief Draws the texts in use
 */
void RPTnsMiss2D::OnDraw() {
    RPTnsMiss2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Draw();
    }
}

inline void RPTnsMiss2D::Hide() {
    RPTnsMiss2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Hide();
    }
}

/**
 * @brief Shows a text at a fixed position in every view, instead of the old one
 *
 * @param rPos Position to point at
 * @param message Text, see EMessage
 * @param time Updates until the text goes away (the one of this frame counts),
 * or a negative number to keep it
 */
void RPTnsMiss2D::Show(const nw4r::math::VEC3& rPos, int message, int time) {
    Hide();

    int i = RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit ? 1 : 0;
    do {
        RPTnsMiss2DItem* pItem = mpPool->Alloc();
        if (pItem == NULL) {
            break;
        }

        pItem->Setup(i, rPos, NULL, message, time);
        pItem->Show();
    } while (--i >= 0);
}

/**
 * @brief Shows a text that follows a position in every view, instead of the old
 * one
 *
 * @param pTarget Position to follow. The text points a little above it
 * @param message Text, see EMessage
 * @param time Updates until the text goes away (the one of this frame counts),
 * or a negative number to keep it
 */
void RPTnsMiss2D::Show(const nw4r::math::VEC3* pTarget, int message, int time) {
    Hide();

    int i = RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit ? 1 : 0;
    do {
        RPTnsMiss2DItem* pItem = mpPool->Alloc();
        if (pItem == NULL) {
            break;
        }

        pItem->Setup(i, *pTarget, pTarget, message, time);
        pItem->Show();
    } while (--i >= 0);
}
