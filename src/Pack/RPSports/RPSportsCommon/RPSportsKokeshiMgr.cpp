#include <Pack/RPGraphics.h>
#include <Pack/RPGraphics/RPGrpDrawPathLightMap.h>
#include <Pack/RPGraphics/RPGrpDrawPathManager.h>
#include <Pack/RPGraphics/RPGrpDrawPathXluSnap.h>
#include <Pack/RPGraphics/RPGrpLightManager.h>
#include <Pack/RPKernel.h>
#include <Pack/RPKernel/RPSysConKokeStoreManager.h>
#include <Pack/RPKernel/RPSysKokeshiIterater.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsKokeshiHead.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsKokeshiMgr.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>

#include <egg/core.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

namespace {

/**
 * @brief Tests whether a create ID is set
 *
 * @param rID Create ID
 */
inline bool IsValidCreateID(const RFLCreateID& rID) {
    bool valid = false;

    for (int i = 0; i < RFL_CREATEID_LEN; i++) {
        if (rID.data[i] != 0) {
            valid = true;
        }
    }

    return valid;
}

} // namespace

/**
 * @brief Constructor
 *
 * @param viewNo View that draws the heads
 * @param scene Draw scene of the heads
 */
RPSportsKokeshiMgr::RPSportsKokeshiMgr(u8 viewNo, u8 scene)
    : IRPSysHostIOSocket("KokeshiMgr"),
      mIsVisible(false),
      mAlpha(0),
      mIsErased(false),
      mViewNo(viewNo),
      mScene(scene) {
    mHighlightColor.r = 130;
    mHighlightColor.g = 140;
    mHighlightColor.b = 150;
    mHighlightColor.a = 0;

    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_LookAt);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(EGG::Frustum::CANVAS_CC);
    pScreen->SetFovy(5.0f);
    pScreen->SetAlignEfb();

    RPGrpRenderer::GetCurrent()->CreateView3D(mViewNo, mpCamera, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(mViewNo)->SetDrawScene(mScene);
    RPGrpRenderer::GetCurrent()->GetView(mViewNo)->EnableFillBufferTexture();

    for (int i = 0; i < EGroup_Max; i++) {
        mHeadNum[i] = 0;
    }

    // Maximum number of Miis in each group
    const int nums[EGroup_Max] = {100, 6, 10, 10, 10, 10};

    for (int i = 0; i < EGroup_Max; i++) {
        mPaneSets[i].ppPosPanes = new nw4r::lyt::Pane*[nums[i]];
        mPaneSets[i].ppScalePanes = new nw4r::lyt::Pane*[nums[i]];
    }

    for (int i = 0; i < EGroup_Max; i++) {
        for (int j = 0; j < nums[i]; j++) {
            mPaneSets[i].ppPosPanes[j] = NULL;
            mPaneSets[i].ppScalePanes[j] = NULL;
        }
    }

    for (int i = 0; i < EGroup_Max; i++) {
        mppHeads[i] = new RPSportsKokeshiHead*[nums[i]];
    }

    for (int i = 0; i < EGroup_Max; i++) {
        for (int j = 0; j < nums[i]; j++) {
            mppHeads[i][j] = NULL;
        }
    }

    // Create the heads of the console and guest Miis. The heads of the remotes
    // follow in createKokeshi
    RFLDataSource sources[] = {RFLDataSource_Official, RFLDataSource_Default};

    for (int i = 0; i <= EGroup_Default; i++) {
        RPSysKokeshiIterater iterater(sources[i]);

        RPSysKokeshiLocation location;
        location.SetDataSource(sources[i]);

        RPSysKokeshiGenInfo info;
        info.SetGenType(RPSysKokeshiManager::cGenType_Direct);
        info.SetBodyType(BODY_TYPE);

        for (int j = 0; j < RFL_DATABASE_SIZE; j++) {
            if (!iterater.Update()) {
                break;
            }

            location.SetIndex(iterater.GetIndex());
            info.SetLocation(location);

            mppHeads[i][j] = new RPSportsKokeshiHead(&info);
            mHeadNum[i]++;
        }
    }

    mpStoreManager = new RPSysConKokeStoreManager(
        this, EGG::Heap::getCurrentHeap(), STORE_HEAP_SIZE);
}

/**
 * @brief Creates resources for the specified controller Mii
 *
 * @param chan Remote channel used by the database
 * @param index Controller database index
 */
void RPSportsKokeshiMgr::createKokeshi(s32 chan, u8 index) {
    int group = chan + EGroup_Controller1;

    RPSysKokeshiLocation location;
    location.SetDataSource(
        static_cast<RFLDataSource>(chan + RFLDataSource_Controller1));
    location.SetIndex(index);

    RPSysKokeshiGenInfo info;
    info.SetGenType(RPSysKokeshiManager::cGenType_Direct);
    info.SetBodyType(BODY_TYPE);
    info.SetLocation(location);

    mppHeads[group][mHeadNum[group]] = new RPSportsKokeshiHead(&info);

    RPSysKokeshiOverloadInfo overloadInfo;
    overloadInfo.SetClothesType(
        static_cast<u16>(RPSysKokeshiManager::cClothesType_Favorite));

    mppHeads[group][mHeadNum[group]]->LoadResource(&overloadInfo);
    mppHeads[group][mHeadNum[group]]->GetHeadModel()->SetDrawScene(mScene);
    mppHeads[group][mHeadNum[group]]->GetBodyModel()->SetDrawScene(mScene);
    mppHeads[group][mHeadNum[group]]->ApplyLightTexture(mScene);
    mppHeads[group][mHeadNum[group]]->Reset();

    mHeadNum[group]++;
}

/**
 * @brief Destructor
 */
RPSportsKokeshiMgr::~RPSportsKokeshiMgr() {}

/**
 * @brief Releases resources for the specified controller Mii
 *
 * @param chan Remote channel used by the database
 * @param index Controller database index
 */
void RPSportsKokeshiMgr::releaseKokeshi(s32 chan, u8 index) {
    int group = chan + EGroup_Controller1;

    mppHeads[group][index] = NULL;
    mHeadNum[group] = 0;
}

/**
 * @brief Loads the light settings and the models
 *
 * @param pArchive Archive with the light settings
 */
void RPSportsKokeshiMgr::LoadResource(EGG::Archive* pArchive) {
    RPSysKokeshiManager::CreateLightTexture(mScene);

    void* pLight = RPSysResourceManager::GetFileFromArchive(
        pArchive, "Environment/scene_Light.plight");
    RPGrpModelManager::GetCurrent()->GetLightManager(mScene)->SetBinary(pLight);

    void* pLightMap = RPSysResourceManager::GetFileFromArchive(
        pArchive, "Environment/scene_Lm.plmap");
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(mScene)
        ->GetDrawPathLightMap()
        ->LoadBinary(pLightMap);

    RPSysKokeshiOverloadInfo overloadInfo;
    overloadInfo.SetClothesType(
        static_cast<u16>(RPSysKokeshiManager::cClothesType_Favorite));

    for (int i = 0; i < EGroup_Max; i++) {
        for (int j = 0; j < mHeadNum[i]; j++) {
            if (mppHeads[i][j] != NULL) {
                mppHeads[i][j]->LoadResource(&overloadInfo);
                mppHeads[i][j]->GetHeadModel()->SetDrawScene(mScene);
                mppHeads[i][j]->GetBodyModel()->SetDrawScene(mScene);
                mppHeads[i][j]->ApplyLightTexture(mScene);
            }
        }
    }

    Sort();
}

/**
 * @brief Sorts the console's Miis
 * @details Miis with a debut time in the save data come first, the latest time
 * first. Favorite Miis come first among the others.
 *
 * If all Miis have a debut time, the favorites come first in the whole list.
 */
void RPSportsKokeshiMgr::Sort() {
    // First Mii without a debut time
    int start = 0;

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        EraseSportsData();

        // Latest debut time first. Miis without one have 0 and go to the end
        for (int i = 0; i < mHeadNum[EGroup_Official] - 1; i++) {
            for (int j = i + 1; j < mHeadNum[EGroup_Official]; j++) {
                u16 lhs = GetHeadIndex(i);
                u16 rhs = GetHeadIndex(j);

                u32 lhsTime = RP_GET_INSTANCE(RPSysSaveDataMgr)
                                  ->getSportsPlayerData(lhs)
                                  .getDebutTime();
                u32 rhsTime = RP_GET_INSTANCE(RPSysSaveDataMgr)
                                  ->getSportsPlayerData(rhs)
                                  .getDebutTime();

                if (lhsTime < rhsTime) {
                    SwapHead(i, j);
                }
            }
        }

        for (int i = 0; i < mHeadNum[EGroup_Official]; i++) {
            if (RP_GET_INSTANCE(RPSysSaveDataMgr)
                    ->getSportsPlayerData(GetHeadIndex(i))
                    .getDebutTime() == 0) {
                start = i;
                break;
            }
        }
    } else {
        ErasePartyData();

        // The same with the save data of the Party Pack
        for (int i = 0; i < mHeadNum[EGroup_Official] - 1; i++) {
            for (int j = i + 1; j < mHeadNum[EGroup_Official]; j++) {
                u16 lhs = GetHeadIndex(i);
                u16 rhs = GetHeadIndex(j);

                u32 lhsTime = RP_GET_INSTANCE(RPSysSaveDataMgr)
                                  ->getPartyPlayerData(lhs)
                                  .getDebutTime();
                u32 rhsTime = RP_GET_INSTANCE(RPSysSaveDataMgr)
                                  ->getPartyPlayerData(rhs)
                                  .getDebutTime();

                if (lhsTime < rhsTime) {
                    SwapHead(i, j);
                }
            }
        }

        for (int i = 0; i < mHeadNum[EGroup_Official]; i++) {
            if (RP_GET_INSTANCE(RPSysSaveDataMgr)
                    ->getPartyPlayerData(GetHeadIndex(i))
                    .getDebutTime() == 0) {
                start = i;
                break;
            }
        }
    }

    // Favorites first in the rest of the list
    for (int i = start; i < mHeadNum[EGroup_Official] - 1; i++) {
        if (!mppHeads[EGroup_Official][i]->GetAdditionalInfo().favorite) {
            for (int j = i + 1; j < mHeadNum[EGroup_Official]; j++) {
                if (mppHeads[EGroup_Official][j]
                        ->GetAdditionalInfo()
                        .favorite) {
                    SwapHead(i, j);
                }
            }
        }
    }
}

/**
 * @brief Resets the state
 */
void RPSportsKokeshiMgr::Reset() {
    mIsVisible = false;
    mAlpha = 0;
    mOffsetY = -2.0f;
    mScale = 14.0f;

    mpCamera->SetPosition(EGG::Vector3f(0.0f, 0.0f, 50.0f));

    for (int i = 0; i < EGroup_Max; i++) {
        for (int j = 0; j < mHeadNum[i]; j++) {
            mppHeads[i][j]->Reset();
            Hide(i, j);
        }
    }

    UpdateHighlight(0);
}

/**
 * @brief Updates the fade and moves the heads to their panes
 */
void RPSportsKokeshiMgr::Calc() {
    if (mIsVisible) {
        mAlpha += ALPHA_STEP;
        if (mAlpha > 255) {
            mAlpha = 255;
        }
    } else {
        mAlpha -= ALPHA_STEP;
        if (mAlpha < 0) {
            mAlpha = 0;
        }
    }

    u8 alpha = GetAlpha();
    RPGrpModelManager::GetCurrent()
        ->GetDrawPathManager(1)
        ->GetDrawPathXluSnap()
        ->SetAlpha(alpha);

    mpCamera->CalcMatrix();

    for (int i = 0; i < EGroup_Max; i++) {
        for (int j = 0; j < mHeadNum[i]; j++) {
            if (mPaneSets[i].ppPosPanes[j] != NULL) {
                EGG::Vector3f scale(mScale, mScale, mScale);

                if (mPaneSets[i].ppScalePanes[j] != NULL) {
                    scale = CalcScale(mPaneSets[i].ppScalePanes[j]);
                }

                mppHeads[i][j]->SetMtx(CalcMtx(mPaneSets[i].ppPosPanes[j]),
                                       scale);
                mppHeads[i][j]->Calc(mAlpha != 255);
            }
        }
    }

    mpStoreManager->calc();
}

/**
 * @brief Sets up the screen for a player select layout
 *
 * @param layout Layout (see ELayout)
 * @param playerNum Number of players (only for ELayout_Confirm)
 */
void RPSportsKokeshiMgr::SetLayout(int layout, int playerNum) {
    // Offset and scale of the heads. The first pair is for the other layouts,
    // the rest are for one to four players
    nw4r::math::_VEC2 params[] = {
        {-2.0f, 14.0f}, {6.0f, 18.0f}, {6.0f, 18.0f},
        {5.0f, 17.0f},  {2.0f, 16.0f}};

    int index = layout == ELayout_Confirm ? playerNum : 0;
    mOffsetY = params[index].x;
    mScale = params[index].y;

    RPGrpScreen* pScreen =
        RPGrpRenderer::GetCurrent()->GetView(mViewNo)->GetScreen();

    if (layout == ELayout_Icon) {
        if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD) {
            pScreen->SetPositionX(38.0f);
            pScreen->SetSizeX(532.0f);
        } else {
            pScreen->SetPositionX(51.0f);
            pScreen->SetSizeX(734.0f);
        }
    } else {
        pScreen->SetPositionX(0.0f);
        pScreen->SetSizeX(EGG::Screen::GetSizeXMax());
    }
}

/**
 * @brief Shows a head
 *
 * @param pPosPane Pane that gives the position
 * @param pScalePane Pane that gives the scale (optional)
 * @param group Group of the head
 * @param index Index in the group
 */
void RPSportsKokeshiMgr::Show(nw4r::lyt::Pane* pPosPane,
                              nw4r::lyt::Pane* pScalePane, int group,
                              int index) {
    mppHeads[group][index]->GetHeadModel()->SetVisible(true);
    mppHeads[group][index]->GetBodyModel()->SetVisible(true);
    mPaneSets[group].ppPosPanes[index] = pPosPane;
    mPaneSets[group].ppScalePanes[index] = pScalePane;
}

/**
 * @brief Hides a head
 *
 * @param group Group of the head
 * @param index Index in the group
 */
void RPSportsKokeshiMgr::Hide(int group, int index) {
    mppHeads[group][index]->GetHeadModel()->SetVisible(false);
    mppHeads[group][index]->GetBodyModel()->SetVisible(false);
    mPaneSets[group].ppPosPanes[index] = NULL;
    mPaneSets[group].ppScalePanes[index] = NULL;
}

/**
 * @brief Hides all heads of a group
 *
 * @param group Group
 */
void RPSportsKokeshiMgr::HideGroup(int group) {
    for (int i = 0; i < mHeadNum[group]; i++) {
        Hide(group, i);
    }
}

/**
 * @brief Selects a Mii by its position in the head list
 *
 * @param group Group of the head
 * @param index Index in the group
 * @param entry Entry to set
 */
void RPSportsKokeshiMgr::SetEntry(int group, u16 index, int entry) {
    mEntries[entry].pHead = mppHeads[group][index];
    mEntries[entry].group = group;
    mEntries[entry].index = index;

    switch (group) {
    case EGroup_Official: {
        mEntries[entry].dataSource = RFLDataSource_Official;
        break;
    }

    case EGroup_Default: {
        mEntries[entry].dataSource = RFLDataSource_Default;
        break;
    }

    case EGroup_Controller1: {
        mEntries[entry].dataSource = RFLDataSource_Controller1;
        break;
    }

    case EGroup_Controller2: {
        mEntries[entry].dataSource = RFLDataSource_Controller2;
        break;
    }

    case EGroup_Controller3: {
        mEntries[entry].dataSource = RFLDataSource_Controller3;
        break;
    }

    case EGroup_Controller4: {
        mEntries[entry].dataSource = RFLDataSource_Controller4;
        break;
    }
    }

    mEntries[entry].dbIndex =
        mEntries[entry].pHead->GetGenInfo().GetLocation().GetIndex();
}

/**
 * @brief Selects a Mii by its position in the face library's database
 *
 * @param dataSource Data source
 * @param dbIndex Index in the database
 * @param entry Entry to set
 */
void RPSportsKokeshiMgr::SetEntry(s8 dataSource, u16 dbIndex, int entry) {
    mEntries[entry].dataSource = dataSource;
    mEntries[entry].dbIndex = dbIndex;

    switch (dataSource) {
    case RFLDataSource_Official: {
        mEntries[entry].group = EGroup_Official;
        break;
    }

    case RFLDataSource_Default: {
        mEntries[entry].group = EGroup_Default;
        break;
    }

    case RFLDataSource_Controller1: {
        mEntries[entry].group = EGroup_Controller1;
        break;
    }

    case RFLDataSource_Controller2: {
        mEntries[entry].group = EGroup_Controller2;
        break;
    }

    case RFLDataSource_Controller3: {
        mEntries[entry].group = EGroup_Controller3;
        break;
    }

    case RFLDataSource_Controller4: {
        mEntries[entry].group = EGroup_Controller4;
        break;
    }
    }

    for (int i = 0; i < mHeadNum[mEntries[entry].group]; i++) {
        if (dbIndex == mppHeads[mEntries[entry].group][i]
                           ->GetGenInfo()
                           .GetLocation()
                           .GetIndex()) {
            mEntries[entry].pHead = mppHeads[mEntries[entry].group][i];
            mEntries[entry].index = i;
            break;
        }
    }
}

/**
 * @brief Gets a selected Mii
 *
 * @param entry Entry
 */
RPSportsKokeshiMgr::Entry* RPSportsKokeshiMgr::GetEntry(int entry) {
    return &mEntries[entry];
}

/**
 * @brief Tests whether a Mii is already selected
 *
 * @param group Group of the head
 * @param index Index in the group
 * @param num Number of entries to test
 */
bool RPSportsKokeshiMgr::IsSelected(int group, u16 index, u16 num) {
    for (int i = 0; i < num; i++) {
        if (group == mEntries[i].group && index == mEntries[i].index) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Highlights the selected Miis
 *
 * @param num Number of selected Miis
 */
void RPSportsKokeshiMgr::UpdateHighlight(int num) {
    RPSysKokeshiManager* pManager = RP_GET_INSTANCE(RPSysKokeshiManager);

    for (int i = 0; i < EGroup_Max; i++) {
        for (int j = 0; j < mHeadNum[i]; j++) {
            RPGrpModel* pHeadModel = mppHeads[i][j]->GetHeadModel();
            RPGrpModel* pBodyModel = mppHeads[i][j]->GetBodyModel();

            pManager->SetMaterialType(pHeadModel,
                                      RPGrpModelRfl::MaterialType_Normal);
            pManager->SetMatTevColorEffect(pBodyModel, 255, 0, 0, 0);
        }
    }

    for (int i = 0; i < num; i++) {
        RPSportsKokeshiHead* pHead =
            mppHeads[mEntries[i].group][mEntries[i].index];
        RPGrpModel* pHeadModel = pHead->GetHeadModel();
        RPGrpModel* pBodyModel = pHead->GetBodyModel();

        pManager->SetMaterialType(pHeadModel,
                                  RPGrpModelRfl::MaterialType_FlatColor);
        pManager->SetBrightnessColor(pHeadModel, mHighlightColor);
        pManager->SetMatTevColorEffect(pBodyModel, mHighlightColor.a,
                                       mHighlightColor.r, mHighlightColor.g,
                                       mHighlightColor.b);
    }
}

/**
 * @brief Starts to load the Miis of a remote
 *
 * @param chan Remote channel
 */
void RPSportsKokeshiMgr::RequestLoad(s32 chan) {
    mpStoreManager->requestLoad(chan);
}

/**
 * @brief Tests whether the Miis of a remote are ready
 *
 * @param chan Remote channel
 */
bool RPSportsKokeshiMgr::IsFinish(s32 chan) {
    return mpStoreManager->isFinish(chan) != FALSE;
}

/**
 * @brief Starts to create the Miis of a remote
 *
 * @param chan Remote channel
 */
void RPSportsKokeshiMgr::RequestCreate(s32 chan) {
    mpStoreManager->requestCreate(chan);
}

/**
 * @brief Tests whether the Miis of a remote failed to load
 *
 * @param chan Remote channel
 */
BOOL RPSportsKokeshiMgr::IsErrorOccured(s32 chan) {
    return mpStoreManager->isErrorOccured(chan);
}

/**
 * @brief Tests whether save data of deleted Miis was erased
 */
bool RPSportsKokeshiMgr::IsErased() {
    return mIsErased;
}

/**
 * @brief Clears the erased flag
 */
void RPSportsKokeshiMgr::ClearErased() {
    mIsErased = false;
}

/**
 * @brief Erases the Sports Pack data of Miis that were deleted or moved
 */
void RPSportsKokeshiMgr::EraseSportsData() {
    mIsErased = false;
    RPSysSaveDataMgr* pSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);

    for (int i = 0; i < RFL_DATABASE_SIZE; i++) {
        RPSportsPlayerData data = pSaveDataMgr->getSportsPlayerData(i);

        RFLCreateID id;
        data.getCreateID(&id);

        if (IsValidCreateID(id) &&
            i != RPSysKokeshiManager::GetOfficialDBIndexFromCreateID(&id)) {
            mIsErased = true;
            data.reset();
            pSaveDataMgr->setSportsPlayerData(data, i);
        }
    }
}

/**
 * @brief Erases the Party Pack data of Miis that were deleted or moved
 */
void RPSportsKokeshiMgr::ErasePartyData() {
    mIsErased = false;
    RPSysSaveDataMgr* pSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);

    for (int i = 0; i < RFL_DATABASE_SIZE; i++) {
        RPPartyPlayerData data = pSaveDataMgr->getPartyPlayerData(i);

        RFLCreateID id;
        data.getCreateID(&id);

        if (IsValidCreateID(id) &&
            i != RPSysKokeshiManager::GetOfficialDBIndexFromCreateID(&id)) {
            mIsErased = true;
            data.reset();
            pSaveDataMgr->setPartyPlayerData(data, i);
        }
    }
}

/**
 * @brief Fades the heads in or out
 *
 * @param visible Whether to show the heads
 */
void RPSportsKokeshiMgr::SetVisible(bool visible) {
    mIsVisible = visible;
}

/**
 * @brief Gets the current opacity
 */
u8 RPSportsKokeshiMgr::GetAlpha() {
    return mAlpha;
}

/**
 * @brief Gets the name of a Mii
 *
 * @param group Group of the head
 * @param index Index in the group
 */
const wchar_t* RPSportsKokeshiMgr::GetName(int group, int index) {
    return mppHeads[group][index]->GetAdditionalInfo().name;
}

/**
 * @brief Calculates the head scale for a pane
 *
 * @param pPane Pane
 */
EGG::Vector3f RPSportsKokeshiMgr::CalcScale(const nw4r::lyt::Pane* pPane) {
    nw4r::math::VEC2 paneScale = pPane->GetScale();

    EGG::Vector3f scale(paneScale.x, paneScale.y, paneScale.x);
    scale *= mScale;
    return scale;
}

/**
 * @brief Calculates a head matrix that faces the camera from a pane
 *
 * @param pPane Pane
 */
EGG::Matrix34f RPSportsKokeshiMgr::CalcMtx(nw4r::lyt::Pane* pPane) {
    nw4r::math::MTX34 paneMtx = pPane->GetGlobalMtx();

    EGG::Vector3f pos;
    RPGrpRenderer::GetCurrent()->GetView(mViewNo)->GetScreenToWorld(
        &pos, nw4r::math::VEC2(paneMtx._03, paneMtx._13));
    pos.y += mOffsetY;

    nw4r::math::MTX34 viewMtx = mpCamera->GetViewMtx();
    EGG::Vector3f cameraPos(viewMtx._03, viewMtx._13, viewMtx._23);

    EGG::Vector3f forward = cameraPos - pos;
    EGG::Vector3f up(0.0f, 1.0f, 0.0f);
    EGG::Vector3f right = up.cross(forward);
    up = forward.cross(right);

    right.normalise();
    up.normalise();
    forward.normalise();

    EGG::Matrix34f mtx;
    mtx.setBase(0, right);
    mtx.setBase(1, up);
    mtx.setBase(2, forward);
    mtx.setBase(3, pos);
    return mtx;
}
