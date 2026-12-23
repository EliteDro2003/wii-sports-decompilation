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

// Mounts an archive by name (in RPUtility, no header yet)
extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor);

// Whether the shared scorecard is for Golf (1) or Bowling (0). It belongs to
// RPSportsLytBwgGlfScorecard.
extern "C" s32 lbl_804BF6E8;

RPGolLayoutManager* RPGolLayoutManager::spInstance;

/**
 * @brief Scales the size of a pane (guessed: the load order of the operands
 * needs an inline function)
 */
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
    lbl_804BF6E8 = 1;
}

RPGolLayoutManager::~RPGolLayoutManager() {}

void RPGolLayoutManager::Create(u8 view, u8 a5, int aC4, int aC8, u8 frontView,
                                int effectView) {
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
        mEntries[i].pLayout->VF_0x08();
        mEntries[i].pLayout->SetUnk8(effectView);
    }
}

void RPGolLayoutManager::LoadResource(EGG::Archive* pLocalArchive,
                                      EGG::Archive* pStaticArchive,
                                      RPSysMessage* pMessage) {
    fn_801C4034(pLocalArchive, "golf.arc", mpAccessors[EAccessor_Golf]);
    fn_801C4034(pStaticArchive, "playerIntroduction.arc",
                mpAccessors[EAccessor_PlayerIntro]);
    fn_801C4034(pLocalArchive, "BwgGlfScorecard.arc",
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

void RPGolLayoutManager::Reset() {
    for (int i = 0; i < ELayout_Max; i++) {
        mEntries[i].pLayout->Reset();
        mEntries[i].isActive = false;
        mEntries[i].isOpen = false;
        mEntries[i].timer = 0;
    }

    mCurrent = -1;
}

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

    // The shot number goes with the player change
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

void RPGolLayoutManager::UserDraw(u8 view, int pass) {
    if (view == mView && pass == 5) {
        for (int i = 0; i < ELayout_Max; i++) {
            Entry* pEntry = &mEntries[i];

            if (pEntry->isActive && pEntry->timer != 0) {
                pEntry->pLayout->Draw();
                pEntry->pLayout->VF_0x1C();
            }
        }
    }

    if (view == mFrontView && pass == 5) {
        for (int i = 0; i < ELayout_Max; i++) {
            Entry* pEntry = &mEntries[i];

            if (pEntry->isActive && pEntry->timer != 0) {
                pEntry->pLayout->VF_0x20();
            }
        }
    }

    if (view == mFrontView && pass == 5) {
        RPGolLytShotInfo* pShotInfo =
            static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout);
        if (mEntries[ELayout_ShotInfo].isActive &&
            mEntries[ELayout_ShotInfo].timer != 0) {
            pShotInfo->DrawFront();
        }
    }
}

void RPGolLayoutManager::Show(int layout, bool show) {
    mEntries[layout].isOpen = show;

    if (show) {
        mEntries[layout].isActive = true;
        mCurrent = layout;
    }
}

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

nw4r::math::VEC2 RPGolLayoutManager::GetMapPos() {
    if (mEntries[ELayout_ShotInfo].timer == 0) {
        // Off the screen
        return nw4r::math::VEC2(1000.0f, 0.0f);
    }

    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetMapMtx(mpArg->mSide));
    return nw4r::math::VEC2(mtx._03, mtx._13);
}

nw4r::math::VEC2 RPGolLayoutManager::GetSmallPos() {
    if (mEntries[ELayout_ShotInfo].timer == 0) {
        // Off the screen
        return nw4r::math::VEC2(1000.0f, 0.0f);
    }

    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetWindMtx());
    return nw4r::math::VEC2(mtx._03, mtx._13);
}

// NOTE: Nearly matches. The original loads the layout before it saves r31, here
// the two are swapped. Tried without effect: a pointer or reference local for
// the layout, inline getters, the matrix by value, a clamp helper, and other
// forms of the test.
int RPGolLayoutManager::GetSmallWidth() {
    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetWindMtx());

    int width = ScaleSize(mtx._00, 80.0f);
    if (width <= 0) {
        width = 1;
    }

    return width;
}

int RPGolLayoutManager::GetSmallHeight() {
    nw4r::math::MTX34 mtx = nw4r::math::MTX34(
        static_cast<RPGolLytShotInfo*>(mEntries[ELayout_ShotInfo].pLayout)
            ->GetWindMtx());

    return ScaleSize(mtx._11, 64.0f);
}
