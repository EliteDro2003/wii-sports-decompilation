#include <egg/geom.h>

namespace EGG {

// 18 instructions differ, only by scheduling and FP registers. The original has
// no cleanup entry for the result in its exception table, so the vector type had
// no destructor here. Without the destructor multScalar gets inlined, unless its
// body comes after this function. The original has multScalar first, so neither
// form explains it. Tried: other forms of the dot product, a local for the
// distance, and several ways to copy and subtract. None moves the scheduling.
Vector3f Plane3f::project(const Vector3f& rVec) const {
    Vector3f work(rVec);
    work -= normal.multScalar(normal.dot(rVec) - depth);
    return work;
}

} // namespace EGG
