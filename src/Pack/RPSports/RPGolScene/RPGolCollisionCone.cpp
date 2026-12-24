#include <Pack/RPSports/RPGolScene/RPGolCollisionCone.h>

/**
 * @brief Maps a value from the range x0-x1 to the range y0-y1, without a limit
 */
static inline f32 Lerp(f32 x, f32 x0, f32 x1, f32 y0, f32 y1) {
    f32 range = x1 - x0;
    if (0.0f == range) {
        return y0;
    }
    return y0 + (y1 - y0) * (x - x0) / range;
}

/**
 * @brief Tests whether a point is inside a cone
 *
 * @param rPos Point
 * @param rBase Center of the base
 * @param radius Radius of the base
 * @param height Height of the tip above the base
 */
BOOL RPGolCollisionCone::Test(const RPGolVec3& rPos, const RPGolVec3& rBase,
                              f32 radius, f32 height) {
    RPGolVec3 diff = rPos - rBase;
    if (diff.y > height) {
        return FALSE;
    }
    if (diff.y < 0.0f) {
        return FALSE;
    }

    // Radius at the height of the point
    radius = Lerp(diff.y, 0.0f, height, radius, 0.0f);
    RPGolVec2 xz(diff.x, diff.z);
    if (xz.LenSq() > radius * radius) {
        return FALSE;
    }
    return TRUE;
}
