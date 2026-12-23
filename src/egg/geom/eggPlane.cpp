#include <egg/geom.h>

namespace EGG {

// Not const, and the distance is computed before the copy: only the two together
// give the original order of the loads.
Vector3f Plane3f::project(const Vector3f& rVec) {
    f32 dist = normal.dot(rVec) - depth;
    Vector3f work(rVec);
    work -= normal.multScalar(dist);
    return work;
}

} // namespace EGG
