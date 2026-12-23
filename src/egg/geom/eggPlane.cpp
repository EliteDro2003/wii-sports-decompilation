#include <egg/geom.h>

namespace EGG {

// Not const, and the distance is computed before the copy: only the two together
// give the original order of the loads.
// TODO: The code matches, but the original has multScalar first and no cleanup
// entry in the exception table. Both come out right when Vector3f has no
// destructor and multScalar is defined in this file, above this function, and
// is not inlined. The destructor cannot go: other units call it.
Vector3f Plane3f::project(const Vector3f& rVec) {
    f32 dist = normal.dot(rVec) - depth;
    Vector3f work(rVec);
    work -= normal.multScalar(dist);
    return work;
}

} // namespace EGG
