#ifndef EGG_GFX_PROJECTION_H
#define EGG_GFX_PROJECTION_H
#include <egg/types_egg.h>

#include <egg/math.h>

namespace EGG {

// NOTE: The class is a guess, from the name of the file. The linker removed all
// of its functions.
class Projection {
public:
    static f32 getDistance(const Vector3f& rA, const Vector3f& rB);
};

} // namespace EGG

#endif
