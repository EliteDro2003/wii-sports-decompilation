#include <egg/gfx/eggDrawHelper.h>

#include <egg/math.h>

#include <revolution/GX.h>

namespace EGG {

Color Graphics::mColor;

// NOTE: The four functions below are guesses. The linker removed the drawing
// functions of this file. Only the inline functions that they called are left,
// and the order of those shows which of them were called together.
void Graphics::drawPlane(const Vector3f& rPos, const Vector3f& rNormal,
                         const Vector3f& rUp, f32 size) {
    Vector2f half(size / 2, size / 2);
    Vector3f side = rUp.cross(rNormal);

    GXBegin(GX_LINES, GX_VTXFMT0, 2);
    GXPosition3f32(rPos.x - side.x * half.x, rPos.y - side.y * half.y,
                   rPos.z - side.z * half.x);
    GXPosition3f32(rPos.x + side.x * half.x, rPos.y + side.y * half.y,
                   rPos.z + side.z * half.x);
    GXEnd();
}

void Graphics::setAlpha(u8 alpha) {
    Color color(mColor.r, mColor.g, mColor.b, alpha);
    mColor = color;
}

void Graphics::drawCircle(const Vector3f& rPos, f32 radius) {
    static const int POINT_NUM = 32;
    Vector3f points[POINT_NUM];

    for (int i = 0; i < POINT_NUM; i++) {
        f32 angle = 2 * NW4R_MATH_PI * i / POINT_NUM;
        points[i].x = rPos.x + radius * nw4r::math::CosRad(angle);
        points[i].y = rPos.y + radius * nw4r::math::SinRad(angle);
        points[i].z = rPos.z;
    }

    GXBegin(GX_LINESTRIP, GX_VTXFMT0, POINT_NUM);
    for (int i = 0; i < POINT_NUM; i++) {
        points[i].vtx();
    }
    GXEnd();
}

void Graphics::drawMiddle(const Vector3f& rFrom, const Vector3f& rTo) {
    Vector3f middle = (rFrom + rTo) * 0.5f;

    GXBegin(GX_POINTS, GX_VTXFMT0, 1);
    middle.vtx();
    GXEnd();
}

} // namespace EGG
