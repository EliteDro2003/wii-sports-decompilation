#include <egg/geom.h>

namespace EGG {

// 18 instructions differ, only by scheduling and FP registers. The original has
// no cleanup entry for the result in its exception table, so the vector type had
// no destructor here. Without the destructor multScalar gets inlined.
Vector3f Plane3f::project(const Vector3f& rVec) const {
    Vector3f work(rVec);
    work -= normal.multScalar(normal.dot(rVec) - depth);
    return work;
}

} // namespace EGG
