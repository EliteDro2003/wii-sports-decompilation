#ifndef EGG_GFX_DRAW_HELPER_H
#define EGG_GFX_DRAW_HELPER_H
#include <egg/types_egg.h>

#include <egg/gfx/eggColor.h>
#include <egg/math.h>

namespace EGG {

// NOTE: Only the name of the class and of its color are official. The linker
// removed every function that is not an inline.
class Graphics {
public:
    static void drawPlane(const Vector3f& rPos, const Vector3f& rNormal,
                          const Vector3f& rUp, f32 size);
    static void setAlpha(u8 alpha);
    static void drawCircle(const Vector3f& rPos, f32 radius);
    static void drawMiddle(const Vector3f& rFrom, const Vector3f& rTo);

private:
    static Color mColor;
};

} // namespace EGG

#endif
