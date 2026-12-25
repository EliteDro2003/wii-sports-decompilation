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

/**
 * @brief Loads a layout from an archive that is a file of the scene's local
 * archive
 *
 * @param pArcName Archive file name
 * @param pLytName Layout name
 */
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

/**
 * @brief Updates the layout
 */
BOOL RPUtlLyt::OnCalculate() {
    if (mpLayout != NULL) {
        mpLayout->calc();
    }

    return FALSE;
}

/**
 * @brief Marks this object for removal
 */
void RPUtlLyt::OnExit() {
    Remove();
}

/**
 * @brief Draws the layout in the 2D pass of the view from the settings
 */
BOOL RPUtlLyt::OnUserDraw() {
    if (GetConfig().layoutView == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D &&
        mpLayout != NULL) {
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

/**
 * @brief Allocates the animation and pane tables
 *
 * @param anmNum Number of animations
 * @param paneNum Number of panes
 */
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

/**
 * @brief Creates an animation in the table
 *
 * @param idx Table index
 * @param pName Animation name
 * @param entryNum Number of entries to allocate (0 or less for none)
 */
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

/**
 * @brief Hook of the derived class: finds the panes in the layout
 * @details The derived class calls it itself, after Load.
 */
void RPUtlLyt::FindPanes() {}

void RPUtlLyt::SetPane(int idx, nw4r::lyt::Pane* pPane) {
    mppPanes[idx] = pPane;
}

void RPUtlLyt::SetPaneVisible(int idx, bool visible) {
    mppPanes[idx]->SetVisible(visible);
}

/**
 * @brief Tests whether an animation has finished
 */
bool RPUtlLyt::IsAnmFinished(int idx) {
    return mpAnms[idx].IsFinished();
}

RPUtlLytAnm::RPUtlLytAnm()
    : mpAnmObj(NULL), mpLayout(NULL), mpEntries(NULL), mEntryNum(0) {}

RPUtlLytAnm::~RPUtlLytAnm() {}

/**
 * @brief Binds the animation to a pane and its children
 */
void RPUtlLytAnm::Bind(const char* pName) {
    mpLayout->bindAnmObjToPane(mpAnmObj, pName, true);
}

void RPUtlLytAnm::Bind(nw4r::lyt::Pane* pPane) {
    RPSysLayout::bindAnmObjToPane(mpAnmObj, pPane, true);
}

void RPUtlLytAnm::Unbind(nw4r::lyt::Pane* pPane) {
    RPSysLayout::unbindAnmObjToPane(mpAnmObj, pPane, true);
}

/**
 * @brief Binds the animation to a pane and its children, even if the ID at the
 * end of the pane names differs (see RPSysLayout::forceBindAnmObjToPane)
 */
void RPUtlLytAnm::ForceBind(const char* pName) {
    RPSysLayout::forceBindAnmObjToPane(mpAnmObj, mpLayout->findPane(pName),
                                       true);
}

void RPUtlLytAnm::ForceBind(nw4r::lyt::Pane* pPane) {
    RPSysLayout::forceBindAnmObjToPane(mpAnmObj, pPane, true);
}

/**
 * @brief Plays the animation forward and loops it
 */
void RPUtlLytAnm::PlayLoop() {
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_Loop);
    mpAnmObj->setRate(1.0f);
    Rewind();
}

/**
 * @brief Plays the animation forward once
 */
void RPUtlLytAnm::Play() {
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmObj->setRate(1.0f);
    Rewind();
}

/**
 * @brief Plays the animation backward once, from the end
 */
void RPUtlLytAnm::PlayReverse() {
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
    mpAnmObj->setRate(-1.0f);
    PlayLastFrame();
}

/**
 * @brief Rewinds the animation and stops it
 */
void RPUtlLytAnm::Reset() {
    Rewind();
    Stop();
}

/**
 * @brief Jumps to the last frame and stops the animation
 */
void RPUtlLytAnm::JumpToEnd() {
    PlayLastFrame();
    Stop();
}

/**
 * @brief Stops the animation
 */
void RPUtlLytAnm::Stop() {
    mpAnmObj->setEnabled(0);
}
