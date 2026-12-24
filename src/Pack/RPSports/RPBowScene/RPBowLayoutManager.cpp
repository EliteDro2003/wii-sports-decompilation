#include <Pack/RPSports/RPBowScene/RPBowLayoutManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLytCount.h>
#include <Pack/RPSports/RPBowScene/RPBowLytCountNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowLytMoveExplain.h>
#include <Pack/RPSports/RPBowScene/RPBowLytPerfect.h>
#include <Pack/RPSports/RPBowScene/RPBowLytPin.h>
#include <Pack/RPSports/RPBowScene/RPBowLytPinNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowLytScore.h>
#include <Pack/RPSports/RPBowScene/RPBowLytText.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBwgGlfScorecard.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytChallenge.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerChange.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerRecord.h>
#include <Pack/RPGraphics.h>
#include <egg/gfxe.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.

// Mounts an archive that is inside another archive (in RPUtility)
extern "C" void RPUtlLayoutSimpleBaseMountArchive(void* pLoader,
                                                  const char* pName,
                                                  void* pArc);

RPBowLayoutManager* gBowLayoutManager;

void RPBowLayoutManager::CreateInstance() {
    gBowLayoutManager = new RPBowLayoutManager();
}

void RPBowLayoutManager::DestroyInstance() {
    delete gBowLayoutManager;
    gBowLayoutManager = NULL;
}

RPBowLayoutManager::~RPBowLayoutManager() {}

// Sport of the layouts that Bowling and Golf share: 0 is Bowling, 1 is Golf
extern "C" s32 gLayoutSport;

extern "C" {

/**
 * @brief Creates the accessors, every layout and the capture texture
 *
 * @param pSet Manager
 * @param mainView View that draws the layouts
 * @param debugView View of the debug texts. Not used
 * @param pScreen Screen of captureView
 * @param captureView View that draws the frames of the score for the capture
 * @param strikeView View that draws the strike layout
 * @param frontView View that draws the DrawFrontView parts
 */
void RPBowLayoutManagerCreate(RPBowLayoutManager* pSet, u8 mainView,
                              u8 debugView, RPGrpScreen* pScreen,
                              u8 captureView, u8 strikeView, u8 frontView) {
    gLayoutSport = 0;

    pSet->viewIds[RPBowLayoutManager::EView_Main] = mainView;
    pSet->viewIds[RPBowLayoutManager::EView_Debug] = debugView;
    pSet->viewIds[RPBowLayoutManager::EView_Capture] = captureView;
    pSet->viewIds[RPBowLayoutManager::EView_Strike] = strikeView;
    pSet->viewIds[RPBowLayoutManager::EView_Front] = frontView;

    for (int i = 0; i < RPBowLayoutManager::EAccessor_Max; i++) {
        pSet->pAccessors[i] = RPSysLytResAccessor::create(NULL);
    }

    std::memset(pSet->entries, 0, sizeof(pSet->entries));

    pSet->entries[RPBowLayoutManager::ELayout_Score].pLayout =
        new RPBowLytScore();
    pSet->entries[RPBowLayoutManager::ELayout_Pin].pLayout = new RPBowLytPin();
    pSet->entries[RPBowLayoutManager::ELayout_PlayerChange].pLayout =
        new RPSportsLytPlayerChange();
    pSet->entries[RPBowLayoutManager::ELayout_PlayerRecord].pLayout =
        new RPSportsLytPlayerRecord();
    pSet->entries[RPBowLayoutManager::ELayout_PinNagitaoshi].pLayout =
        new RPBowLytPinNagitaoshi();
    pSet->entries[RPBowLayoutManager::ELayout_Guidance].pLayout =
        new RPBowGuidanceLayout();
    pSet->entries[RPBowLayoutManager::ELayout_EventText].pLayout =
        new RPBowEventTextLayout();
    pSet->entries[RPBowLayoutManager::ELayout_Count].pLayout =
        new RPBowLytCount();
    pSet->entries[RPBowLayoutManager::ELayout_CountNagitaoshi].pLayout =
        new RPBowLytCountNagitaoshi();
    pSet->entries[RPBowLayoutManager::ELayout_MoveExplain].pLayout =
        new RPBowLytMoveExplain();
    pSet->entries[RPBowLayoutManager::ELayout_TrainingStage].pLayout =
        new RPBowTrainingStageLayout();
    pSet->entries[RPBowLayoutManager::ELayout_PowerThrowsStage].pLayout =
        new RPBowPowerThrowsStageLayout();
    pSet->entries[RPBowLayoutManager::ELayout_Challenge].pLayout =
        new RPSportsLytChallenge();
    pSet->entries[RPBowLayoutManager::ELayout_BwgGlfScorecard].pLayout =
        new RPSportsLytBwgGlfScorecard();
    pSet->entries[RPBowLayoutManager::ELayout_GameOver].pLayout =
        new RPBowGameOverLayout();
    pSet->entries[RPBowLayoutManager::ELayout_Strike].pLayout =
        new RPBowStrikeLayout();
    pSet->entries[RPBowLayoutManager::ELayout_Perfect].pLayout =
        new RPBowLytPerfect();
    pSet->entries[RPBowLayoutManager::ELayout_Tutorial].pLayout =
        new RPBowTutorialLayout();

    for (int i = 0; i < RPBowLayoutManager::ELayout_Max; i++) {
        pSet->entries[i].pLayout->Configure();
        pSet->entries[i].pLayout->SetEffectScene(1);
    }

    pSet->pScreen = pScreen;
    pSet->pCapture = new RPGrpCaptureTexture(pSet->pScreen, GX_TF_RGBA8);
    // Clear the color, alpha and Z buffers after the copy
    pSet->pCapture->SetEfbFlags(7);
}

/**
 * @brief Mounts the three layout archives and builds every layout
 *
 * @param pSet Manager
 * @param pLocalArchive Archive of the Bowling scene
 * @param pStaticArchive Archive that stays loaded in all scenes
 * @param pMessage Messages of the layouts (an RPSysMessage)
 */
void RPBowLayoutManagerLoadResource(RPBowLayoutManager* pSet,
                                    void* pLocalArchive, void* pStaticArchive,
                                    void* pMessage) {
    RPUtlLayoutSimpleBaseMountArchive(
        pLocalArchive, "bowling.arc",
        pSet->pAccessors[RPBowLayoutManager::EAccessor_Bowling]);
    RPUtlLayoutSimpleBaseMountArchive(
        pStaticArchive, "playerIntroduction.arc",
        pSet->pAccessors[RPBowLayoutManager::EAccessor_PlayerIntro]);
    RPUtlLayoutSimpleBaseMountArchive(
        pLocalArchive, "BwgGlfScorecard.arc",
        pSet->pAccessors[RPBowLayoutManager::EAccessor_Scorecard]);

    for (int i = 0; i < RPBowLayoutManager::ELayout_Max; i++) {
        if (i == RPBowLayoutManager::ELayout_BwgGlfScorecard) {
            pSet->entries[i].pLayout->Init(
                pSet->pAccessors[RPBowLayoutManager::EAccessor_Scorecard],
                static_cast<RPSysMessage*>(pMessage));
        } else if (i == RPBowLayoutManager::ELayout_PlayerChange ||
                   i == RPBowLayoutManager::ELayout_PlayerRecord) {
            pSet->entries[i].pLayout->Init(
                pSet->pAccessors[RPBowLayoutManager::EAccessor_PlayerIntro],
                static_cast<RPSysMessage*>(pMessage));
        } else {
            pSet->entries[i].pLayout->Init(
                pSet->pAccessors[RPBowLayoutManager::EAccessor_Bowling],
                static_cast<RPSysMessage*>(pMessage));
        }
    }
}

/**
 * @brief Resets every layout, so that none is shown
 */
void RPBowLayoutManagerReset(RPBowLayoutManager* pSet) {
    for (int i = 0; i < RPBowLayoutManager::ELayout_Max; i++) {
        pSet->entries[i].pLayout->Reset();
        pSet->entries[i].isActive = false;
        pSet->entries[i].isOpen = false;
        pSet->entries[i].timer = 0;
    }

    pSet->current = -1;
    pSet->captureState = RPBowLayoutManager::ECapture_Off;
}

/**
 * @brief Tells the layouts whether to be open, updates the active ones, and
 * drops those that have closed
 */
void RPBowLayoutManagerCalc(RPBowLayoutManager* pSet) {
    if (pSet->pContext == NULL) {
        return;
    }

    RPBowLayoutEntry* pEntry = pSet->entries;
    for (int i = 0; i < RPBowLayoutManager::ELayout_Max; i++, pEntry++) {
        pEntry->pLayout->SetOpen(pEntry->isOpen);

        if (pEntry->isActive) {
            pEntry->pLayout->Calc(
                reinterpret_cast<const RPSportsLayoutArg*>(pSet->pContext));
            pEntry->timer++;
        } else {
            pEntry->timer = 0;
        }

        if (!pEntry->isOpen && pEntry->pLayout->IsClosed()) {
            pEntry->isActive = false;
        }
    }
}

/**
 * @brief Draws the part of the layouts that belongs to a view and a pass
 *
 * The full score card has many frames. They are drawn once into a texture, and
 * then only the texture is drawn.
 *
 * @param pSet Manager
 * @param view ID of the current view
 * @param pass Draw pass (RPGrpRenderer::RenderPassState)
 */
void RPBowLayoutManagerUserDraw(RPBowLayoutManager* pSet, u32 view, int pass) {
    // Draw the frames of the score and capture them. The 2D pass comes first.
    if (pSet->captureState == RPBowLayoutManager::ECapture_Requested &&
        view == pSet->viewIds[RPBowLayoutManager::EView_Capture]) {
        if (pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
            EGG::StateGX::GXSetAlphaUpdate_(true);
            pSet->entries[RPBowLayoutManager::ELayout_Score]
                .pLayout->DrawOver();
        }

        if (pass == RPGrpRenderer::RENDERPASS_DRAW) {
            pSet->pCapture->Capture(-1);
            pSet->captureState = RPBowLayoutManager::ECapture_Done;
        }
    }

    // Draw the layouts. The strike layout has its own view.
    if ((view == pSet->viewIds[RPBowLayoutManager::EView_Main] ||
         view == pSet->viewIds[RPBowLayoutManager::EView_Strike]) &&
        pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
        RPBowLayoutEntry* pEntry = pSet->entries;
        for (int i = 0; i < RPBowLayoutManager::ELayout_Max; i++, pEntry++) {
            if (i == RPBowLayoutManager::ELayout_Strike) {
                if (view == pSet->viewIds[RPBowLayoutManager::EView_Main]) {
                    continue;
                }
            } else if (view != pSet->viewIds[RPBowLayoutManager::EView_Main]) {
                continue;
            }

            if (pEntry->isActive) {
                pEntry->pLayout->Draw();
                if (pSet->captureState == RPBowLayoutManager::ECapture_Off) {
                    pEntry->pLayout->DrawOver();
                }
            }
        }
    }

    if (view == pSet->viewIds[RPBowLayoutManager::EView_Front] &&
        pass == RPGrpRenderer::RENDERPASS_DRAW2D) {
        int i;
        RPBowLayoutEntry* pEntry = pSet->entries;
        for (i = 0; i < RPBowLayoutManager::ELayout_Max; i++, pEntry++) {
            if (pEntry->isActive) {
                pEntry->pLayout->DrawFrontView();
            }
        }
    }

    // Draw the texture with the frames, over the whole width and half of the
    // height
    if (pSet->captureState == RPBowLayoutManager::ECapture_Done &&
        view == pSet->viewIds[RPBowLayoutManager::EView_Main] &&
        pass == RPGrpRenderer::RENDERPASS_DRAW) {
        RPGrpScreen* pScreen = RPGrpRenderer::GetCurrentScreen();

        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        mtx._00 = static_cast<u16>(pScreen->GetSize().x);
        mtx._11 = static_cast<u16>(pScreen->GetSize().y) / 2;
        mtx._13 =
            static_cast<RPBowLytScore*>(
                pSet->entries[RPBowLayoutManager::ELayout_Score].pLayout)
                ->mCaptureY;

        EGG::DrawGX::BeginDrawQuad(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_ALWAYS,
                                   EGG::DrawGX::BLEND_NORMAL, true, false);
        pSet->pCapture->GetCapTexture()->load(GX_TEXMAP0);

        GXColor white = {255, 255, 255, 255};
        EGG::DrawGX::DrawDL(EGG::DrawGX::DL_QUAD_TEXTURE, mtx, white);
    }
}

/**
 * @brief Shows or hides one layout
 *
 * @param pSet Manager
 * @param idx Layout (RPBowLayoutManager::ELayout)
 * @param show Whether to show the layout
 */
void RPBowLayoutManagerShow(RPBowLayoutManager* pSet, int idx, bool show) {
    // Only the full score card uses the capture
    if (idx == RPBowLayoutManager::ELayout_Score) {
        if (show && !pSet->entries[idx].isActive) {
            pSet->captureState = RPBowLayoutManager::ECapture_Requested;
        }

        if (!show || !pSet->pContext->showAllFrames) {
            pSet->captureState = RPBowLayoutManager::ECapture_Off;
        }
    }

    pSet->entries[idx].isOpen = show;

    if (show) {
        pSet->entries[idx].isActive = true;
        pSet->current = idx;
    }
}

/**
 * @brief Tests whether a layout is over
 *
 * It looks through the pop-ups first, and stops at the layout if that is one of
 * them. If a pop-up has closed, it drops that one, and the answer is true. So
 * for a pop-up, the answer is true only in the call that drops it.
 *
 * @param pSet Manager
 * @param idx Layout, or -1 for the last one shown
 */
bool RPBowLayoutManagerIsFinished(RPBowLayoutManager* pSet, int idx) {
    // Layouts that close without a request of the manager
    const int popups[4] = {RPBowLayoutManager::ELayout_PlayerChange,
                           RPBowLayoutManager::ELayout_BwgGlfScorecard,
                           RPBowLayoutManager::ELayout_GameOver,
                           RPBowLayoutManager::ELayout_Strike};

    for (u32 i = 0; i < 4; i++) {
        int n = popups[i];

        if (pSet->entries[n].isActive && pSet->entries[n].pLayout->IsClosed() &&
            pSet->entries[n].timer > 0) {
            // The score is not in the list, so this never happens
            if (n == RPBowLayoutManager::ELayout_Score) {
                pSet->captureState = RPBowLayoutManager::ECapture_Off;
            }

            pSet->entries[n].isOpen = false;
            pSet->entries[n].pLayout->SetOpen(false);
            pSet->entries[n].isActive = false;
            return true;
        }

        if (n == idx) {
            return false;
        }
    }

    if (idx != -1) {
        return !pSet->entries[idx].isActive;
    }

    return !pSet->entries[pSet->current].isActive;
}

/**
 * @brief Gets VF_0x2C of the last layout shown, or true if there is none
 *
 * The use is unknown. The result is always true, because no layout overrides
 * the function.
 */
bool fn_8034F53C(RPBowLayoutManager* pSet) {
    if (pSet->current == -1) {
        return true;
    }

    return pSet->entries[pSet->current].pLayout->VF_0x2C();
}

} // extern "C"
