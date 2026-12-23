#include <egg/gfxe.h>

namespace EGG {

DrawPathBase::DrawPathBase() {}

void DrawPathBase::calc() {
    if (isEnable()) {
        setScreen(IDrawGX::getScreen());
        internalCalc();
    }
}

void DrawPathBase::internalCalc() {}

void DrawPathBase::internalResetForDraw() {}

} // namespace EGG
