#ifndef RP_UTILITY_VEC_H
#define RP_UTILITY_VEC_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief 3D vector with operators and a destructor
 * @details Baseball uses it for most of its vectors. The destructor is why the
 * game registers each static vector with __register_global_object.
 */
class RPUtlVec3 : public nw4r::math::VEC3 {
public:
    RPUtlVec3() {}
    RPUtlVec3(f32 fx, f32 fy, f32 fz) : VEC3(fx, fy, fz) {}
    RPUtlVec3(const nw4r::math::VEC3& rVec) {
        x = rVec.x;
        y = rVec.y;
        z = rVec.z;
    }
    ~RPUtlVec3();

    RPUtlVec3& operator=(const nw4r::math::VEC3& rVec) {
        x = rVec.x;
        y = rVec.y;
        z = rVec.z;
        return *this;
    }

    RPUtlVec3& operator+=(const nw4r::math::VEC3& rRhs) {
        x += rRhs.x;
        y += rRhs.y;
        z += rRhs.z;
        return *this;
    }
    RPUtlVec3& operator-=(const nw4r::math::VEC3& rRhs) {
        x -= rRhs.x;
        y -= rRhs.y;
        z -= rRhs.z;
        return *this;
    }
    RPUtlVec3& operator*=(f32 scale) {
        x *= scale;
        y *= scale;
        z *= scale;
        return *this;
    }

    // These are never inlined in the original
    RPUtlVec3 operator+(const nw4r::math::VEC3& rRhs) const DECOMP_DONT_INLINE;
    RPUtlVec3 operator-(const nw4r::math::VEC3& rRhs) const DECOMP_DONT_INLINE;
    RPUtlVec3 operator*(f32 scale) const DECOMP_DONT_INLINE;
};

// The original has a normal copy of the destructor in RPUtlMtx.cpp, yet every
// other file inlines it. How the original did this is unknown.
#ifndef RP_UTILITY_VEC_NO_INLINE_DTOR
inline RPUtlVec3::~RPUtlVec3() {}
#endif

//! @}

#endif
