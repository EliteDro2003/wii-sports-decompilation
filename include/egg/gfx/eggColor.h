#ifndef EGG_GFX_COLOR_H
#define EGG_GFX_COLOR_H
#include <egg/types_egg.h>

#include <nw4r/ut/ut_Color.h>

namespace EGG {

// NOTE: The class name comes from the symbol of the destructor. The rest is a
// guess.
struct Color : public nw4r::ut::Color {
    Color(int red, int green, int blue, int alpha)
        : nw4r::ut::Color(red, green, blue, alpha) {}
    ~Color(); // in eggDrawHelper.cpp
};

} // namespace EGG

#endif
