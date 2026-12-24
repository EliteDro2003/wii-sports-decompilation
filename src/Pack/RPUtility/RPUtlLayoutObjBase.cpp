#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlLyt.h>
#include <Pack/RPUtility/RPUtlResourceManager.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlLyt::RPUtlLyt()
    : mpAccessor(NULL),
      mpLayout(NULL),
      mpAnms(NULL),
      mAnmNum(0),
      mppPanes(NULL),
      mPaneNum(0) {}

RPUtlLyt::~RPUtlLyt() {}

void RPUtlLyt::OnConfigure() {}

void RPUtlLyt::OnLoadResource() {}

void RPUtlLyt::Load(const char* pArcName, const char* pLytName) {
    RPUtlResourceManager* pResMgr = RPUtlResourceManager::instance();

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create();
    pAccessor->mountArchive(
        pResMgr->GetFile(pArcName, RPUtlResourceManager::EArchive_GameLocal));

    RPSysLayout* pLayout = RPSysLayout::create(NULL, pAccessor, pLytName);

    mpAccessor = pAccessor;
    mpLayout = pLayout;
}

void RPUtlLyt::OnReset() {}

BOOL RPUtlLyt::OnCalculate() {
    if (mpLayout != NULL) {
        mpLayout->calc();
    }

    return FALSE;
}

void RPUtlLyt::OnExit() {
    Remove();
}

BOOL RPUtlLyt::OnUserDraw() {
    if (GetConfig().layoutView == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == 5 && mpLayout != NULL) {
        mpLayout->draw();
    }

    return FALSE;
}

RPUtlLytAnm* RPUtlLyt::GetAnm(int idx) {
    return &mpAnms[idx];
}

nw4r::lyt::Pane* RPUtlLyt::GetPane(int idx) {
    return mppPanes[idx];
}

void RPUtlLyt::InitTables(int anmNum, int paneNum) {
    mAnmNum = anmNum;
    if (anmNum > 0) {
        mpAnms = new RPUtlLytAnm[anmNum];
    }

    mPaneNum = paneNum;
    if (paneNum > 0) {
        mppPanes = new nw4r::lyt::Pane*[paneNum];

        for (int i = 0; i < mPaneNum; i++) {
            mppPanes[i] = NULL;
        }
    }
}

RPUtlLytAnm* RPUtlLyt::CreateAnm(int idx, const char* pName, int entryNum) {
    RPUtlLytAnm* pAnm = &mpAnms[idx];

    RPSysLytAnmObj* pAnmObj = mpLayout->createAnmObj(NULL, mpAccessor, pName);
    pAnm->mpLayout = mpLayout;
    pAnm->mpAnmObj = pAnmObj;

    if (entryNum > 0) {
        pAnm->mEntryNum = entryNum;
        pAnm->mpEntries = new RPUtlLytAnm::Entry[entryNum];
    }

    return pAnm;
}

void RPUtlLyt::VF_0x28() {}

void RPUtlLyt::SetPane(int idx, nw4r::lyt::Pane* pPane) {
    mppPanes[idx] = pPane;
}

void RPUtlLyt::SetPaneVisible(int idx, bool visible) {
    mppPanes[idx]->SetVisible(visible);
}

bool RPUtlLyt::IsAnmFinished(int idx) {
    return mpAnms[idx].IsFinished();
}

RPUtlLytAnm::RPUtlLytAnm()
    : mpAnmObj(NULL), mpLayout(NULL), mpEntries(NULL), mEntryNum(0) {}

RPUtlLytAnm::~RPUtlLytAnm() {}

void RPUtlLytAnm::Bind(const char* pName) {
    mpLayout->bindAnmObjToPane(mpAnmObj, pName, true);
}

void RPUtlLytAnm::Bind(nw4r::lyt::Pane* pPane) {
    RPSysLayout::bindAnmObjToPane(mpAnmObj, pPane, true);
}

void RPUtlLytAnm::Unbind(nw4r::lyt::Pane* pPane) {
    RPSysLayout::unbindAnmObjToPane(mpAnmObj, pPane, true);
}

void RPUtlLytAnm::ForceBind(const char* pName) {
    RPSysLayout::forceBindAnmObjToPane(mpAnmObj, mpLayout->findPane(pName),
                                       true);
}

void RPUtlLytAnm::ForceBind(nw4r::lyt::Pane* pPane) {
    RPSysLayout::forceBindAnmObjToPane(mpAnmObj, pPane, true);
}

void RPUtlLytAnm::PlayLoop() {
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);
    mpAnmObj->setRate(1.0f);
    Rewind();
}

void RPUtlLytAnm::Play() {
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmObj->setRate(1.0f);
    Rewind();
}

void RPUtlLytAnm::PlayReverse() {
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
    mpAnmObj->setRate(-1.0f);
    PlayLastFrame();
}

void RPUtlLytAnm::Reset() {
    Rewind();
    Stop();
}

void RPUtlLytAnm::JumpToEnd() {
    PlayLastFrame();
    Stop();
}

void RPUtlLytAnm::Stop() {
    mpAnmObj->setEnabled(0);
}
