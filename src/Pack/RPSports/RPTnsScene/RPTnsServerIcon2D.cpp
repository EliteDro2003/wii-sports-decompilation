#include <Pack/RPSports/RPTnsScene/RPTnsServerIcon2D.h>

#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <nw4r/math.h>

// TODO: use RPTnsDrawManager.h
struct RPTnsDrawManagerView {
    u8 unk0[0x20];
    int mIsSplit; // at 0x20
};
extern "C" int fn_8023198C(RPTnsDrawManagerView* pMgr, int viewNo,
                           const nw4r::math::VEC3& rPos,
                           nw4r::math::VEC3* pOut);
extern "C" void fn_8023191C(RPTnsDrawManagerView* pMgr, nw4r::math::VEC3* pOut,
                            const nw4r::math::VEC3& rPos);

// TODO: use RPTnsMain.h
struct RPTnsMainView {
    u8 unk0[0x14];
    RPTnsDrawManagerView* mpDrawManager; // at 0x14
    u8 unk18[0x34 - 0x18];
    RPSysMessage* mpMessage; // at 0x34
};
extern "C" RPTnsMainView* lbl_804BF768;

// TODO: use RPTnsPlayer.h
class RPTnsPlayer {
public:
    u8 unk0[0x44];
    nw4r::math::VEC3 mPos; // at 0x44
};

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

void RPTnsServerIcon2DItem::OnReset() {
    mpPlayer = NULL;
    mFlags = EFlag_Finished;
}

/**
 * @brief Updates the in/out animation and moves the icon above the player
 */
void RPTnsServerIcon2DItem::OnUpdate() {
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

    nw4r::math::VEC3 pos = mpPlayer->mPos;
    pos.y += 14.0f;

    nw4r::math::VEC3 screen;
    int visible = fn_8023198C(lbl_804BF768->mpDrawManager, mViewNo, pos,
                              &screen);
    mpPaneRoot->SetVisible(visible);
    fn_8023191C(lbl_804BF768->mpDrawManager, &screen, screen);
    mpPaneRoot->SetTranslate(screen);

    mpLayout->calc();
}

void RPTnsServerIcon2DItem::OnDraw() {
    mpLayout->draw();
}

inline void RPTnsServerIcon2DItem::Setup(RPTnsPlayer* pPlayer, int viewNo,
                                         int mark) {
    Reset();
    mViewNo = viewNo;
    mpPlayer = pPlayer;

    const u32 groups[] = {0x526C, 0x5276};
    const u32 indices[] = {0, 0};
    mpText->setMessage(lbl_804BF768->mpMessage, groups[mark], indices[mark]);
}

// TODO: Not matched. The original calls the item constructor, the list
// constructor and FreeAll here, but this version inlines them. With "#pragma
// inline_depth(3)" all of them match, so only the reason for the lower inline
// limit is unknown.
RPTnsServerIcon2D::RPTnsServerIcon2D() {
    mpPool = new RPTnsObjPool<RPTnsServerIcon2DItem>(ITEM_MAX);

    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->SetPool(mpPool);
    } while (--i >= 0);
}

void RPTnsServerIcon2D::OnLoadResource() {
    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->LoadResource();
    } while (--i >= 0);
}

void RPTnsServerIcon2D::OnReset() {
    mpPool->FreeAll();

    int i = ITEM_MAX - 1;
    do {
        mpPool->Get(i)->Reset();
    } while (--i >= 0);
}

void RPTnsServerIcon2D::OnUpdate() {
    RPTnsServerIcon2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Update();
    }
}

void RPTnsServerIcon2D::OnDraw() {
    RPTnsServerIcon2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Draw();
    }
}

void RPTnsServerIcon2D::Show(RPTnsPlayer* pPlayer, int mark) {
    int i = lbl_804BF768->mpDrawManager->mIsSplit ? 1 : 0;
    do {
        RPTnsServerIcon2DItem* pItem = mpPool->Alloc();
        if (pItem == NULL) {
            break;
        }

        pItem->Setup(pPlayer, i, mark);
        pItem->Show();
    } while (--i >= 0);
}

void RPTnsServerIcon2D::Hide() {
    RPTnsServerIcon2DItem* pItem;

    mpPool->Rewind();
    while ((pItem = mpPool->Next()) != NULL) {
        pItem->Hide();
    }
}
