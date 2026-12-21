#include <Pack/RPSports/RPBowScene/RPBowLayoutManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLytScore.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>
#include <Pack/RPGraphics.h>
#include <egg/gfxe.h>

// NOTE: No official symbols exist for this unit. It manages 18 bowling
// layouts (show, hide, update). Names are guesses.
// TODO: fn_8034FBE8 (create) is not decompiled.

// Finds an archive by name (in RPUtility)
extern "C" void fn_801C4034(void* pLoader, const char* pName, void* pArc);

RPBowLayoutManager* lbl_804BFA00;

RPBowLayoutManager::~RPBowLayoutManager() {}

/**
 * @brief Destroys the layout set
 */
void RPBowLayoutManager::DestroyInstance() {
    delete lbl_804BFA00;
    lbl_804BFA00 = NULL;
}

/**
 * @brief Creates the layout set
 */
void RPBowLayoutManager::CreateInstance() {
    lbl_804BFA00 = new RPBowLayoutManager();
}

extern "C" {


/**
 * @brief Finds the three layout archives and loads every layout
 */
void fn_8034FAF4(RPBowLayoutManager* pSet, void* pLoaderA, void* pLoaderB,
                 void* pArg) {
    fn_801C4034(pLoaderA, "bowling.arc", pSet->pBowlingArc);
    fn_801C4034(pLoaderB, "playerIntroduction.arc", pSet->pIntroArc);
    fn_801C4034(pLoaderA, "BwgGlfScorecard.arc", pSet->pScorecardArc);

    for (int i = 0; i < 18; i++) {
        if (i == 13) {
            pSet->entries[i].pLayout->Init(static_cast<RPSysLytResAccessor*>(pSet->pScorecardArc), static_cast<RPSysMessage*>(pArg));
        } else if (i == 2 || i == 3) {
            pSet->entries[i].pLayout->Init(static_cast<RPSysLytResAccessor*>(pSet->pIntroArc), static_cast<RPSysMessage*>(pArg));
        } else {
            pSet->entries[i].pLayout->Init(static_cast<RPSysLytResAccessor*>(pSet->pBowlingArc), static_cast<RPSysMessage*>(pArg));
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
 * @brief Shows or hides one layout
 */
void fn_8034F6A0(RPBowLayoutManager* pSet, int idx, bool show) {
    if (idx == 0) {
        if (show && !pSet->entries[idx].active) {
            pSet->field_0x100 = 1;
        }

        if (!show || !pSet->pContext->mUnk34) {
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

void fn_8034F56C() {}

/**
 * @brief Tells whether the current layout has finished
 */
bool fn_8034F53C(RPBowLayoutManager* pSet) {
    if (pSet->current == -1) {
        return true;
    }

    return pSet->entries[pSet->current].pLayout->VF_0x2C();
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
            pSet->entries[0].pLayout->VF_0x1C();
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
                    pEntry->pLayout->VF_0x1C();
                }
            }
        }
    }

    if (scene == pSet->_04[4] && pass == 5) {
        int i;
        RPBowLayoutEntry* pEntry = pSet->entries;
        for (i = 0; i < 18; i++, pEntry++) {
            if (pEntry->active) {
                pEntry->pLayout->VF_0x20();
            }
        }
    }

    if (pSet->field_0x100 == 2 && scene == pSet->_04[0] && pass == 3) {
        RPGrpScreen* pScreen = RPGrpRenderer::GetCurrentScreen();

        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        mtx._00 = static_cast<u16>(pScreen->GetSize().x);
        mtx._11 = static_cast<u16>(pScreen->GetSize().y) / 2;
        mtx._13 = static_cast<RPBowLytScore*>(pSet->entries[0].pLayout)->mDepth;

        EGG::DrawGX::BeginDrawQuad(EGG::DrawGX::COLORCHAN_COLOR,
                                   EGG::DrawGX::ZMODE_ALWAYS,
                                   EGG::DrawGX::BLEND_NORMAL, true, false);
        pSet->pCapture->GetCapTexture()->load(GX_TEXMAP0);

        GXColor white = {255, 255, 255, 255};
        EGG::DrawGX::DrawDL(EGG::DrawGX::DL_QUAD_TEXTURE, mtx, white);
    }
}

} // extern "C"
