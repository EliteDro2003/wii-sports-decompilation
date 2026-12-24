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

// NOTE: No official symbols exist for this unit. It manages 18 bowling
// layouts (show, hide, update). Names are guesses.

// Finds an archive by name (in RPUtility)
extern "C" void fn_801C4034(void* pLoader, const char* pName, void* pArc);

RPBowLayoutManager* lbl_804BFA00;

/**
 * @brief Creates the layout set
 */
void RPBowLayoutManager::CreateInstance() {
    lbl_804BFA00 = new RPBowLayoutManager();
}

/**
 * @brief Destroys the layout set
 */
void RPBowLayoutManager::DestroyInstance() {
    delete lbl_804BFA00;
    lbl_804BFA00 = NULL;
}

RPBowLayoutManager::~RPBowLayoutManager() {}

// Whether the scorecard shows Golf (1) or Bowling (0)
extern "C" s32 lbl_804BF6E8;

extern "C" {

/**
 * @brief Creates the accessors, every layout and the capture texture
 */
void fn_8034FBE8(RPBowLayoutManager* pSet, u8 scene0, u8 scene1, RPGrpScreen* pScreen,
                 u8 scene2, u8 scene3, u8 scene4) {
    lbl_804BF6E8 = 0;

    pSet->_04[0] = scene0;
    pSet->_04[1] = scene1;
    pSet->_04[2] = scene2;
    pSet->_04[3] = scene3;
    pSet->_04[4] = scene4;

    for (int i = 0; i < 3; i++) {
        pSet->pAccessors[i] = RPSysLytResAccessor::create(NULL);
    }

    std::memset(pSet->entries, 0, sizeof(pSet->entries));

    pSet->entries[0].pLayout = new RPBowLytScore();
    pSet->entries[1].pLayout = new RPBowLytPin();
    pSet->entries[2].pLayout = new RPSportsLytPlayerChange();
    pSet->entries[3].pLayout = new RPSportsLytPlayerRecord();
    pSet->entries[4].pLayout = new RPBowLytPinNagitaoshi();
    pSet->entries[5].pLayout = new RPBowGuidanceLayout();
    pSet->entries[6].pLayout = new RPBowEventTextLayout();
    pSet->entries[7].pLayout = new RPBowLytCount();
    pSet->entries[8].pLayout = new RPBowLytCountNagitaoshi();
    pSet->entries[9].pLayout = new RPBowLytMoveExplain();
    pSet->entries[10].pLayout = new RPBowTrainingStageLayout();
    pSet->entries[11].pLayout = new RPBowPowerThrowsStageLayout();
    pSet->entries[12].pLayout = new RPSportsLytChallenge();
    pSet->entries[13].pLayout = new RPSportsLytBwgGlfScorecard();
    pSet->entries[14].pLayout = new RPBowGameOverLayout();
    pSet->entries[15].pLayout = new RPBowStrikeLayout();
    pSet->entries[16].pLayout = new RPBowLytPerfect();
    pSet->entries[17].pLayout = new RPBowTutorialLayout();

    for (int i = 0; i < 18; i++) {
        pSet->entries[i].pLayout->Configure();
        pSet->entries[i].pLayout->SetEffectScene(1);
    }

    pSet->pScreen = pScreen;
    pSet->pCapture = new RPGrpCaptureTexture(pSet->pScreen, GX_TF_RGBA8);
    pSet->pCapture->SetEfbFlags(7);
}

/**
 * @brief Finds the three layout archives and loads every layout
 */
void fn_8034FAF4(RPBowLayoutManager* pSet, void* pLoaderA, void* pLoaderB,
                 void* pArg) {
    fn_801C4034(pLoaderA, "bowling.arc", pSet->pAccessors[0]);
    fn_801C4034(pLoaderB, "playerIntroduction.arc", pSet->pAccessors[1]);
    fn_801C4034(pLoaderA, "BwgGlfScorecard.arc", pSet->pAccessors[2]);

    for (int i = 0; i < 18; i++) {
        if (i == 13) {
            pSet->entries[i].pLayout->Init(pSet->pAccessors[2], static_cast<RPSysMessage*>(pArg));
        } else if (i == 2 || i == 3) {
            pSet->entries[i].pLayout->Init(pSet->pAccessors[1], static_cast<RPSysMessage*>(pArg));
        } else {
            pSet->entries[i].pLayout->Init(pSet->pAccessors[0], static_cast<RPSysMessage*>(pArg));
        }
    }
}

/**
 * @brief Hides every layout and stops them
 */
void fn_8034FA68(RPBowLayoutManager* pSet) {
    for (int i = 0; i < 18; i++) {
        pSet->entries[i].pLayout->Reset();
        pSet->entries[i].active = false;
        pSet->entries[i].visible = false;
        pSet->entries[i].timer = 0;
    }

    pSet->current = -1;
    pSet->field_0x100 = 0;
}

/**
 * @brief Updates every layout
 */
void fn_8034F984(RPBowLayoutManager* pSet) {
    if (pSet->pContext == NULL) {
        return;
    }

    RPBowLayoutEntry* pEntry = pSet->entries;
    for (int i = 0; i < 18; i++, pEntry++) {
        pEntry->pLayout->SetOpen(pEntry->visible);

        if (pEntry->active) {
            pEntry->pLayout->Calc(reinterpret_cast<const RPSportsLayoutArg*>(pSet->pContext));
            pEntry->timer++;
        } else {
            pEntry->timer = 0;
        }

        if (!pEntry->visible && pEntry->pLayout->IsClosed()) {
            pEntry->active = false;
        }
    }
}

/**
 * @brief Draws the layouts for one draw scene and pass. Layout 15 draws in
 * the other scenes. With capture on, the first scene captures the screen
 * and draws it back as a quad.
 */
void fn_8034F710(RPBowLayoutManager* pSet, u32 scene, int pass) {
    if (pSet->field_0x100 == 1 && scene == pSet->_04[2]) {
        if (pass == 5) {
            EGG::StateGX::GXSetAlphaUpdate_(true);
            pSet->entries[0].pLayout->DrawOver();
        }

        if (pass == 3) {
            pSet->pCapture->Capture(-1);
            pSet->field_0x100 = 2;
        }
    }

    if ((scene == pSet->_04[0] || scene == pSet->_04[3]) && pass == 5) {
        RPBowLayoutEntry* pEntry = pSet->entries;
        for (int i = 0; i < 18; i++, pEntry++) {
            if (i == 15) {
                if (scene == pSet->_04[0]) {
                    continue;
                }
            } else if (scene != pSet->_04[0]) {
                continue;
            }

            if (pEntry->active) {
                pEntry->pLayout->Draw();
                if (pSet->field_0x100 == 0) {
                    pEntry->pLayout->DrawOver();
                }
            }
        }
    }

    if (scene == pSet->_04[4] && pass == 5) {
        int i;
        RPBowLayoutEntry* pEntry = pSet->entries;
        for (i = 0; i < 18; i++, pEntry++) {
            if (pEntry->active) {
                pEntry->pLayout->DrawFrontView();
            }
        }
    }

    if (pSet->field_0x100 == 2 && scene == pSet->_04[0] && pass == 3) {
        RPGrpScreen* pScreen = RPGrpRenderer::GetCurrentScreen();

        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        mtx._00 = static_cast<u16>(pScreen->GetSize().x);
        mtx._11 = static_cast<u16>(pScreen->GetSize().y) / 2;
        mtx._13 = static_cast<RPBowLytScore*>(pSet->entries[0].pLayout)->mCaptureY;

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
 */
void fn_8034F6A0(RPBowLayoutManager* pSet, int idx, bool show) {
    if (idx == 0) {
        if (show && !pSet->entries[idx].active) {
            pSet->field_0x100 = 1;
        }

        if (!show || !pSet->pContext->showAllFrames) {
            pSet->field_0x100 = 0;
        }
    }

    pSet->entries[idx].visible = show;

    if (show) {
        pSet->entries[idx].active = true;
        pSet->current = idx;
    }
}

/**
 * @brief Hides the first finished layout among a fixed list
 *
 * @return Whether the layout at idx is free to show
 */
bool fn_8034F570(RPBowLayoutManager* pSet, int idx) {
    const int order[4] = {2, 13, 14, 15};

    for (u32 i = 0; i < 4; i++) {
        int n = order[i];

        if (pSet->entries[n].active && pSet->entries[n].pLayout->IsClosed() &&
            pSet->entries[n].timer > 0) {
            if (n == 0) {
                pSet->field_0x100 = 0;
            }

            pSet->entries[n].visible = false;
            pSet->entries[n].pLayout->SetOpen(false);
            pSet->entries[n].active = false;
            return true;
        }

        if (n == idx) {
            return false;
        }
    }

    if (idx != -1) {
        return !pSet->entries[idx].active;
    }

    return !pSet->entries[pSet->current].active;
}

/**
 * @brief Tells whether the current layout has finished
 */
bool fn_8034F53C(RPBowLayoutManager* pSet) {
    if (pSet->current == -1) {
        return true;
    }

    return pSet->entries[pSet->current].pLayout->VF_0x2C();
}

} // extern "C"
