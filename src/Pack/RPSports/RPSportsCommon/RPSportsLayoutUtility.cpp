#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutUtility.h>

#include <egg/gfxe/eggScreen.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

// The functions are written in reverse address order (-inline deferred).

nw4r::math::VEC2
RPSportsLayoutUtility::GetPaneCenter(nw4r::lyt::Pane* pPane) {
    nw4r::math::MTX34 mtx = pPane->GetGlobalMtx();
    nw4r::lyt::Size size = pPane->GetSize();

    u8 h = pPane->GetBasePositionH();
    u8 v = pPane->GetBasePositionV();

    f32 x = mtx._03;
    f32 y = mtx._13;
    f32 scaleX = mtx._00;
    f32 scaleY = mtx._11;

    nw4r::math::VEC2 pos;

    if (h == nw4r::lyt::HORIZONTALPOSITION_LEFT) {
        pos.x = x + -(size.width / 2.0f * scaleX);
    } else if (h == nw4r::lyt::HORIZONTALPOSITION_CENTER) {
        pos.x = x;
    } else {
        pos.x = x + size.width / 2.0f * scaleX;
    }

    if (v == nw4r::lyt::VERTICALPOSITION_TOP) {
        pos.y = y + -(size.height / 2.0f * scaleY);
    } else if (v == nw4r::lyt::VERTICALPOSITION_CENTER) {
        pos.y = y;
    } else {
        pos.y = y + size.height / 2.0f * scaleY;
    }

    return pos;
}

EGG::Vector2f RPSportsLayoutUtility::ToScreenRatio(EGG::Vector2f pos) {
    EGG::Vector2f ret;
    ret.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    ret.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    return ret;
}
