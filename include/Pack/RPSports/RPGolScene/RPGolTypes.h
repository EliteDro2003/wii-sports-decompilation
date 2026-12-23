#ifndef RP_SPORTS_GOL_TYPES_H
#define RP_SPORTS_GOL_TYPES_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: No official symbols exist for these types. All names are guesses. Golf
// uses its own vectors: unlike the nw4r ones, they have a destructor.

/**
 * @brief 2D vector
 */
struct RPGolVec2 : public nw4r::math::VEC2 {
    RPGolVec2() {}
    RPGolVec2(f32 fx, f32 fy) : nw4r::math::VEC2(fx, fy) {}
    RPGolVec2(const RPGolVec2& rVec) {
        x = rVec.x;
        y = rVec.y;
    }
    ~RPGolVec2() {}

    f32 LenSq() const {
        return x * x + y * y;
    }

    void Set(f32 fx, f32 fy) {
        x = fx;
        y = fy;
    }
    f32 Dot(const RPGolVec2& rRhs) const {
        return x * rRhs.x + y * rRhs.y;
    }

    RPGolVec2 operator-() const {
        return RPGolVec2(-x, -y);
    }
    RPGolVec2 operator+(const RPGolVec2& rRhs) const {
        return RPGolVec2(x + rRhs.x, y + rRhs.y);
    }
    RPGolVec2 operator*(f32 scale) const {
        return RPGolVec2(x * scale, y * scale);
    }
};

/**
 * @brief 3D vector
 */
struct RPGolVec3 : public nw4r::math::VEC3 {
    RPGolVec3() {}
    RPGolVec3(f32 fx, f32 fy, f32 fz) : nw4r::math::VEC3(fx, fy, fz) {}
    RPGolVec3(const nw4r::math::VEC3& rVec) : nw4r::math::VEC3(rVec) {}
    ~RPGolVec3() {}

    void Set(f32 fx, f32 fy, f32 fz) {
        x = fx;
        y = fy;
        z = fz;
    }

    /**
     * @brief Moves the point along a direction
     */
    void AddScaled(const RPGolVec3& rDir, f32 dist) {
        x += rDir.x * dist;
        y += rDir.y * dist;
        z += rDir.z * dist;
    }

    f32 LenSq() const {
        return nw4r::math::VEC3LenSq(this);
    }

    RPGolVec3 operator-(const RPGolVec3& rRhs) const {
        RPGolVec3 out;
        nw4r::math::VEC3Sub(&out, this, &rRhs);
        return out;
    }
    RPGolVec3 operator+(const RPGolVec3& rRhs) const {
        RPGolVec3 out;
        nw4r::math::VEC3Add(&out, this, &rRhs);
        return out;
    }
    RPGolVec3 operator*(f32 scale) const {
        RPGolVec3 out;
        nw4r::math::VEC3Scale(&out, this, scale);
        return out;
    }

    RPGolVec3& operator+=(const RPGolVec3& rRhs) {
        nw4r::math::VEC3Add(this, this, &rRhs);
        return *this;
    }
    RPGolVec3& operator-=(const RPGolVec3& rRhs) {
        nw4r::math::VEC3Sub(this, this, &rRhs);
        return *this;
    }
    RPGolVec3& operator*=(f32 scale) {
        nw4r::math::VEC3Scale(this, this, scale);
        return *this;
    }
};

/**
 * @brief Orientation stored as three axis vectors (the columns of a rotation
 * matrix)
 */
struct RPGolDir {
    RPGolDir() {}
    RPGolDir(const RPGolVec3& rX, const RPGolVec3& rY, const RPGolVec3& rZ)
        : x(rX), y(rY), z(rZ) {}
    explicit RPGolDir(const RPGolVec3& rScale)
        : x(rScale.x, 0.0f, 0.0f),
          y(0.0f, rScale.y, 0.0f),
          z(0.0f, 0.0f, rScale.z) {}
    ~RPGolDir() {}

    void SetIdentity() {
        x.x = 1.0f;
        x.y = 0.0f;
        x.z = 0.0f;
        y.x = 0.0f;
        y.y = 1.0f;
        y.z = 0.0f;
        z.x = 0.0f;
        z.y = 0.0f;
        z.z = 1.0f;
    }

    RPGolVec3 x; // at 0x0
    RPGolVec3 y; // at 0xC
    RPGolVec3 z; // at 0x18
};

//! @}

#endif
