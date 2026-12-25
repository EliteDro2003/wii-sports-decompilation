#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>

#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLytExplain.h>
#include <Pack/RPSports/RPGolScene/RPGolLytParts.h>
#include <Pack/RPSports/RPGolScene/RPGolLytScorecard.h>
#include <Pack/RPSports/RPGolScene/RPGolLytShotInfo.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBwgGlfScorecard.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytChallenge.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerChange.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerRecord.h>

#include <cstring>

// Mounts an archive that lies inside another archive (in RPUtility, no header
// yet)
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

// Sport for the layouts that Golf and Bowling share: 0 is Bowling, 1 is Golf.
// It is defined in RPSportsLytPlayerChange.cpp.
extern "C" s32 gLayoutSport;

//! Size of the pane of the small view at a scale of 1
static const f32 SMALL_WIDTH = 80.0f;
static const f32 SMALL_HEIGHT = 64.0f;

RPGolLayoutManager* RPGolLayoutManager::spInstance;

/**
 * @brief Scales the size of a pane
 */
// MATCH: The order in which the two values are loaded needs an inline function.
static inline f32 ScaleSize(f32 scale, f32 size) {
    return scale * size;
}

void RPGolLayoutManager::CreateInstance() {
    spInstance = new RPGolLayoutManager();
}

void RPGolLayoutManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolLayoutManager::RPGolLayoutManager() {
    mpArg = new RPGolLayoutArg();
    gLayoutSport = 1;
}

RPGolLayoutManager::~RPGolLayoutManager() {}

/**
 * @brief Creates the layouts and the accessors for their archives
 *
 * @param view View that draws the layouts
 * @param a5 Not used
 * @param aC4 Not used
 * @param aC8 Not used
 * @param frontView View that draws the parts over the map and the wind arrow
 * @param effectScene Draw scene for the effects of the layouts
 */
void RPGolLayoutManager::Create(u8 view, u8 a5, int aC4, int aC8, u8 frontView,
                                int effectScene) {
    unkC4 = aC4;
    unkC8 = aC8;
    mView = view;
    unk5 = a5;
    mFrontView = frontView;

    for (int i = 0; i < EAccessor_Max; i++) {
        mpAccessors[i] = RPSysLytResAccessor::create(NULL);
    }

    std::memset(mEntries, 0, sizeof(mEntries));

    mEntries[ELayout_PlayerChange].pLayout = new RPSportsLytPlayerChange();
    mEntries[ELayout_PlayerRecord].pLayout = new RPSportsLytPlayerRecord();
    mEntries[ELayout_ShotInfo].pLayout = new RPGolLytShotInfo();
    mEntries[ELayout_HoleOutText].pLayout = new RPGolLytHoleOutText();
    mEntries[ELayout_HoleDemo].pLayout = new RPGolLytHoleDemo();
    mEntries[ELayout_TargetPoint].pLayout = new RPGolLytTargetPoint();
    mEntries[ELayout_ShotNumber].pLayout = new RPGolLytShotNumber();
    mEntries[ELayout_StartPoint].pLayout = new RPGolLytStartPoint();
    mEntries[ELayout_GiveUp].pLayout = new RPGolLytGiveUp();
    mEntries[ELayout_LiePinTA].pLayout = new RPGolLytLiePinTA();
    mEntries[ELayout_Scorecard].pLayout = new RPGolLytScorecard();
    mEntries[ELayout_BwgGlfScorecard].pLayout =
        new RPSportsLytBwgGlfScorecard();
    mEntries[ELayout_Challenge].pLayout = new RPSportsLytChallenge();
    mEntries[ELayout_Explain].pLayout = new RPGolLytExplain();

    for (int i = 0; i < ELayout_Max; i++) {
        mEntries[i].pLayout->Configure();
        mEntries[i].pLayout->SetEffectScene(effectScene);
    }
}

/**
 * @brief Mounts the layout archives and builds each layout from its archive
 *
 * @param pLocalArchive Archive with the layouts of Golf and the scorecard
 * @param pStaticArchive Archive with the player introduction
 * @param pMessage Texts of the sports
 */
void RPGolLayoutManager::LoadResource(EGG::Archive* pLocalArchive,
                                      EGG::Archive* pStaticArchive,
                                      RPSysMessage* pMessage) {
    RPUtlLayoutSimpleBaseMountArchive(pLocalArchive, "golf.arc",
                                      mpAccessors[EAccessor_Golf]);
    RPUtlLayoutSimpleBaseMountArchive(pStaticArchive, "playerIntroduction.arc",
                                      mpAccessors[EAccessor_PlayerIntro]);
    RPUtlLayoutSimpleBaseMountArchive(pLocalArchive, "BwgGlfScorecard.arc",
                                      mpAccessors[EAccessor_Scorecard]);

    for (int i = 0; i < ELayout_Max; i++) {
        if (i == ELayout_BwgGlfScorecard) {
            mEntries[i].pLayout->Init(mpAccessors[EAccessor_Scorecard],
                                      pMessage);
        } else if (i == ELayout_PlayerChange || i == ELayout_PlayerRecord) {
            mEntries[i].pLayout->Init(mpAccessors[EAccessor_PlayerIntro],
                                      pMessage);
        } else {
            mEntries[i].pLayout->Init(mpAccessors[EAccessor_Golf], pMessage);
        }
    }
}

/**
 * @brief Hides all layouts at once
 */
void RPGolLayoutManager::Reset() {
    for (int i = 0; i < ELayout_Max; i++) {
        mEntries[i].pLayout->Reset();
        mEntries[i].isActive = false;
        mEntries[i].isOpen = false;
        mEntries[i].timer = 0;
    }

    mCurrent = -1;
}

/**
 * @brief Updates the active layouts, and drops those that have closed
 * @details It also opens and closes the two layouts that follow another one:
 * the shot number and the scorecard of the holes.
 */
void RPGolLayoutManager::Calc() {
    if (mpArg == NULL) {
        return;
    }

    for (int i = 0; i < ELayout_Max; i++) {
        Entry* pEntry = &mEntries[i];

        pEntry->pLayout->SetOpen(pEntry->isOpen);

        if (pEntry->isActive) {
            pEntry->pLayout->Calc(mpArg);
            pEntry->timer++;
        } else {
            pEntry->timer = 0;
        }

        if (!pEntry->isOpen && pEntry->pLayout->IsClosed()) {
            pEntry->isActive = false;
        }
    }

    // The shot number goes with the player change, and closes at the same time
    Show(ELayout_ShotNumber, mEntries[ELayout_PlayerChange].isActive);
    if (mEntries[ELayout_PlayerChange].isActive &&
        static_cast<RPSportsLytPlayerChange*>(
            mEntries[ELayout_PlayerChange].pLayout)
            ->IsClosing()) {
        mEntries[ELayout_ShotNumber].isOpen = false;
    }

    // The scorecard of the holes goes with the shared one
    Show(ELayout_Scorecard, mEntries[ELayout_BwgGlfScorecard].isActive);
    if (mEntries[ELayout_BwgGlfScorecard].isActive &&
        static_cast<RPSportsLytBwgGlfScorecard*>(
            mEntries[ELayout_BwgGlfScorecard].pLayout)
            ->IsClosing()) {
        mEntries[ELayout_Scorecard].isOpen = false;
    }
}

/**
 * @brief Draws the active layouts
 * @details A layout that has not been updated yet is left out. The front view
 * gets the parts that have to be over the map and the wind arrow.
 *
 * @param view View that is drawn now
 * @param pass Draw pass of the view (RPGrpRenderer)
 */
void RPGolLayoutManager::UserDraw(u8 view, int pass) {
    if (view == mView && pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
        for (int i = 0; i < ELayout_Max; i++) {
            Entry* pEntry = &mEntries[i];

            if (pEntry->isActive && pEntry->timer != 0) {
                pEntry->pLayout->Draw();
                pEntry->pLayout->DrawOver();
            }
        }
    }

    if (view == mFrontView && pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
        for (int i = 0; i < ELayout_Max; i++) {
            Entry* pEntry = &mEntries[i];

            if (pEntry->isActive && pEntry->timer != 0) {
                pEntry->pLayout->DrawFrontView();
            }
        }
    }

    if (view == mFrontView && pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
        // Frame of the map and texts of the wind
        RPGolLytShotInfo* pShotInfo =
            static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout);
        if (mEntries[ELayout_ShotInfo].isActive &&
            mEntries[ELayout_ShotInfo].timer != 0) {
            pShotInfo->DrawFront();
        }
    }
}

/**
 * @brief Opens or closes a layout
 */
void RPGolLayoutManager::Show(int layout, bool show) {
    mEntries[layout].isOpen = show;

    if (show) {
        mEntries[layout].isActive = true;
        mCurrent = layout;
    }
}

/**
 * @brief Tests whether a layout has finished
 * @details Some layouts close by themselves. This also drops such a layout as
 * soon as it has closed. It has to be called each frame for that, because the
 * next Calc would open the layout again.
 *
 * @param layout Layout, or -1 for the one that was opened last
 * @return Whether the layout is not active, or this call dropped any layout
 */
bool RPGolLayoutManager::IsFinished(int layout) {
    // Layouts that close by themselves
    const int popups[6] = {ELayout_PlayerChange, ELayout_HoleOutText,
                           ELayout_TargetPoint,  ELayout_StartPoint,
                           ELayout_GiveUp,       ELayout_BwgGlfScorecard};

    for (u32 i = 0; i < 6; i++) {
        int n = popups[i];

        if (mEntries[n].isActive && mEntries[n].pLayout->IsClosed() &&
            mEntries[n].timer > 0) {
            mEntries[n].isOpen = false;
            mEntries[n].pLayout->SetOpen(false);
            mEntries[n].isActive = false;
            return true;
        }
    }

    if (layout != -1) {
        return !mEntries[layout].isActive;
    }

    return !mEntries[mCurrent].isActive;
}

/**
 * @brief Gets the position of the map on the screen
 * @details The place depends on the side of the player's hand.
 */
nw4r::math::VEC2 RPGolLayoutManager::GetMapPos() const {
    if (mEntries[ELayout_ShotInfo].timer == 0) {
        // Off the screen
        return nw4r::math::VEC2(1000.0f, 0.0f);
    }

    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetMapMtx(mpArg->mSide));
    return nw4r::math::VEC2(mtx._03, mtx._13);
}

/**
 * @brief Gets the position of the small view on the screen
 */
nw4r::math::VEC2 RPGolLayoutManager::GetSmallPos() const {
    if (mEntries[ELayout_ShotInfo].timer == 0) {
        // Off the screen
        return nw4r::math::VEC2(1000.0f, 0.0f);
    }

    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetWindMtx());
    return nw4r::math::VEC2(mtx._03, mtx._13);
}

/**
 * @brief Gets the width of the small view, at least 1
 */
int RPGolLayoutManager::GetSmallWidth() const {
    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetWindMtx());

    int width = ScaleSize(mtx._00, SMALL_WIDTH);
    if (width <= 0) {
        width = 1;
    }

    return width;
}

int RPGolLayoutManager::GetSmallHeight() const {
    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetWindMtx());

    return ScaleSize(mtx._11, SMALL_HEIGHT);
}
