#include <egg/gfx/eggProjection.h>

#include <egg/math.h>

namespace EGG {

// NOTE: This function is a guess. Only the subtraction operator of Vector3f is
// left of this file, so some removed function called it.
f32 Projection::getDistance(const Vector3f& rA, const Vector3f& rB) {
    return (rA - rB).length();
}

} // namespace EGG
