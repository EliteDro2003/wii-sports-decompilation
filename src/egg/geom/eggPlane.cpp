#include <egg/geom.h>

namespace EGG {

// The linker strips this function. It is a guess: the original has multScalar
// ahead of project, so an unused function that also calls it comes first.
Vector3f Plane3f::getOrigin() {
    return normal.multScalar(depth);
}

// Not const, and the distance is computed before the copy: only the two together
// give the original order of the loads.
Vector3f Plane3f::project(const Vector3f& rVec) {
    f32 dist = normal.dot(rVec) - depth;
    Vector3f work(rVec);
    work -= normal.multScalar(dist);
    return work;
}

} // namespace EGG
