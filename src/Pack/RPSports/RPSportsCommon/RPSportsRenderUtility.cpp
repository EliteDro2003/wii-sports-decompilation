#include <Pack/RPGraphics.h>
#include <RPSports/RPSportsCommon/RPSportsRenderUtility.h>

/**
 * @brief Gets the renderer's current draw pass
 */
s32 RPSportsRenderUtility::GetDrawPass() {
    return RPGrpRenderer::GetDrawPass();
}

/**
 * @brief Gets the renderer's current view
 */
u8 RPSportsRenderUtility::GetCurrentViewID() {
    return RPGrpRenderer::GetCurrentViewID();
}
