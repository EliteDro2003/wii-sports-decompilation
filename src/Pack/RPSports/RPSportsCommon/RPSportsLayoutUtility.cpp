#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutUtility.h>

#include <egg/gfxe/eggScreen.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

nw4r::math::VEC2
RPSportsLayoutUtility::GetPaneCenter(const nw4r::lyt::Pane* pPane) {
    u8 h = pPane->GetBasePositionH();
    u8 v = pPane->GetBasePositionV();

    nw4r::math::MTX34 mtx = pPane->GetGlobalMtx();
    nw4r::lyt::Size size = pPane->GetSize();

    f32 x = mtx._03;
    f32 y = mtx._13;
    f32 scaleX = mtx._00;
    f32 scaleY = mtx._11;

    nw4r::math::VEC2 pos;

    // TODO: Not matching yet. The original loads the four matrix values
    // before branching and compares with clrlwi./cmplwi.
    if (h == nw4r::lyt::HORIZONTALPOSITION_LEFT) {
        pos.x = x + -(size.width * 0.5f * scaleX);
    } else if (h == nw4r::lyt::HORIZONTALPOSITION_CENTER) {
        pos.x = x;
    } else {
        pos.x = x + size.width * 0.5f * scaleX;
    }

    if (v == nw4r::lyt::VERTICALPOSITION_TOP) {
        pos.y = y + -(size.height * 0.5f * scaleY);
    } else if (v == nw4r::lyt::VERTICALPOSITION_CENTER) {
        pos.y = y;
    } else {
        pos.y = y + size.height * 0.5f * scaleY;
    }

    return pos;
}

EGG::Vector2f RPSportsLayoutUtility::ToScreenRatio(EGG::Vector2f pos) {
    EGG::Vector2f ret;
    ret.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    ret.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    return ret;
}
