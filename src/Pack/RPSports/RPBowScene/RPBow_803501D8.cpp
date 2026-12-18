#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPKernel.h>

// NOTE: No official symbols exist for this unit. These functions belong to
// RPBowScoreLayout. Names are guesses.
// TODO: The update function fn_80350278 (0xD00 bytes) is not decompiled.

// Gets RPGrpRenderer's current screen (out-of-line, in RPSportsKokeshiLyt)
extern "C" RPGrpScreen* fn_801CEFC4();

extern "C" {

/**
 * @brief Draws every player's Mii icon
 */
void fn_803501D8(RPBowScoreLayout* pLayout) {
    pLayout->mpLayout->draw();

    for (int i = 0; i < pLayout->unkBA8; i++) {
        GXColor color = {255, 255, 255, pLayout->mpPlayerIconP[i]->GetGlbAlpha()};
        RPSysLayout::drawKokeshiIcon(fn_801CEFC4(), pLayout->mpPlayerIconP[i],
                                     pLayout->mpIcons[i], color);
    }
}

/**
 * @brief Draws the visible frames for every player
 * @details With three frames shown, the tenth frame uses its own layout.
 */
void fn_80350130(RPBowScoreLayout* pLayout) {
    for (int row = 0; row < pLayout->unkBA8; row++) {
        for (int col = 0; col < pLayout->unkBA4; col++) {
            int idx = col;
            if (pLayout->unkBA4 == 3 && pLayout->unkBA0 + col == 9) {
                idx = 10;
            }

            pLayout->mFrames[row][idx].layout->draw();
        }
    }
}

/**
 * @brief Tells whether the layout is idle
 */
bool fn_80350120(RPBowScoreLayout* pLayout) {
    return pLayout->unkBCC == 0;
}

} // extern "C"
