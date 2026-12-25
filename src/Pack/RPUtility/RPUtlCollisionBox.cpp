#include <Pack/RPUtility/RPUtlCollisionBox.h>
#include <Pack/RPUtility/RPUtlDirMath.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Tests whether a point is inside an oriented box, and if so finds the
 * nearest face
 *
 * @param rPoint Point to test
 * @param rCenter Box center
 * @param rDir Box axes
 * @param rHalf Box half extents
 * @param[out] pOut Nearest face normal (world space) and distance to it. Stays
 * unset when the point is outside.
 * @return Whether the point is inside the box. A point on a face is outside.
 */
bool RPUtlBoxShape::TestPoint(const nw4r::math::VEC3& rPoint,
                              const nw4r::math::VEC3& rCenter,
                              const RPUtlDir& rDir,
                              const nw4r::math::VEC3& rHalf, PushOut* pOut) {
    // Position of the point along the box axes, relative to the center
    nw4r::math::VEC3 diff;
    diff.x = rPoint.x - rCenter.x;
    diff.y = rPoint.y - rCenter.y;
    diff.z = rPoint.z - rCenter.z;

    f32 x = rDir.x.x * diff.x + rDir.x.y * diff.y + rDir.x.z * diff.z;
    if (x >= rHalf.x) {
        return false;
    }
    if (x <= -rHalf.x) {
        return false;
    }

    f32 y = rDir.y.x * diff.x + rDir.y.y * diff.y + rDir.y.z * diff.z;
    if (y >= rHalf.y) {
        return false;
    }
    if (y <= -rHalf.y) {
        return false;
    }

    f32 z = rDir.z.x * diff.x + rDir.z.y * diff.y + rDir.z.z * diff.z;
    if (z >= rHalf.z) {
        return false;
    }
    if (z <= -rHalf.z) {
        return false;
    }

    // Distance to the nearer face of each axis, and the side it is on
    nw4r::math::VEC3 normal;
    f32 dx, dy, dz;

    if (x >= 0.0f) {
        dx = rHalf.x - x;
        normal.x = 1.0f;
    } else {
        dx = rHalf.x + x;
        normal.x = -1.0f;
    }

    if (y >= 0.0f) {
        dy = rHalf.y - y;
        normal.y = 1.0f;
    } else {
        dy = rHalf.y + y;
        normal.y = -1.0f;
    }

    if (z >= 0.0f) {
        dz = rHalf.z - z;
        normal.z = 1.0f;
    } else {
        dz = rHalf.z + z;
        normal.z = -1.0f;
    }

    // Take the smallest distance and keep only its axis in the normal. Equal
    // distances prefer X, then Y.
    f32 depth = dx;

    if (depth <= dy) {
        normal.y = 0.0f;

        if (depth <= dz) {
            normal.z = 0.0f;
        } else {
            normal.x = 0.0f;
            depth = dz;
        }
    } else {
        depth = dy;
        normal.x = 0.0f;

        if (depth <= dz) {
            normal.z = 0.0f;
        } else {
            normal.y = 0.0f;
            depth = dz;
        }
    }

    RPUtlDirMath::LocalToWorld(&pOut->normal, rDir, normal);
    pOut->depth = depth;
    return true;
}

RPUtlBoxShape::RPUtlBoxShape() {}

/**
 * @brief Builds the corners and face normals
 * @details Corners by their position on the box axes (X, Y, Z):
 * 0 (-++), 1 (+++), 2 (++-), 3 (-+-), 4 (+-+), 5 (--+), 6 (---), 7 (+--).
 *
 * @param rCenter Box center
 * @param rDir Box axes
 * @param rHalf Box half extents
 */
void RPUtlBoxShape::Set(const nw4r::math::VEC3& rCenter, const RPUtlDir& rDir,
                        const nw4r::math::VEC3& rHalf) {
    // Half extents as vectors (ex, ey, ez), one per axis
    f32 xz, xy, xx;
    f32 exx, exy, exz;

    f32 eyx = rDir.y.x * rHalf.y;
    f32 eyy = rDir.y.y * rHalf.y;
    f32 eyz = rDir.y.z * rHalf.y;

    xx = rDir.x.x;
    xy = rDir.x.y;
    xz = rDir.x.z;

    exx = xx * rHalf.x;
    exy = xy * rHalf.x;
    exz = xz * rHalf.x;

    f32 ezx = rDir.z.x * rHalf.z;
    f32 ezy = rDir.z.y * rHalf.z;
    f32 ezz = rDir.z.z * rHalf.z;

    // Center of the +X face (px) and of the -X face (mx)
    f32 pxx = rCenter.x + exx;
    f32 pxy = rCenter.y + exy;
    f32 pxz = rCenter.z + exz;

    f32 mxx = rCenter.x - exx;
    f32 mxy = rCenter.y - exy;
    f32 mxz = rCenter.z - exz;

    // From there to the corners: +Y+Z (pp) and +Y-Z (pm)
    f32 ppx = eyx + ezx;
    f32 ppy = eyy + ezy;
    f32 ppz = eyz + ezz;

    f32 pmx = eyx - ezx;
    f32 pmy = eyy - ezy;
    f32 pmz = eyz - ezz;

    // Corners
    corners[0].x = mxx + ppx;
    corners[0].y = mxy + ppy;
    corners[0].z = mxz + ppz;

    corners[1].x = pxx + ppx;
    corners[1].y = pxy + ppy;
    corners[1].z = pxz + ppz;

    corners[2].x = pxx + pmx;
    corners[2].y = pxy + pmy;
    corners[2].z = pxz + pmz;

    corners[3].x = mxx + pmx;
    corners[3].y = mxy + pmy;
    corners[3].z = mxz + pmz;

    corners[4].x = pxx - pmx;
    corners[4].y = pxy - pmy;
    corners[4].z = pxz - pmz;

    corners[5].x = mxx - pmx;
    corners[5].y = mxy - pmy;
    corners[5].z = mxz - pmz;

    corners[6].x = mxx - ppx;
    corners[6].y = mxy - ppy;
    corners[6].z = mxz - ppz;

    corners[7].x = pxx - ppx;
    corners[7].y = pxy - ppy;
    corners[7].z = pxz - ppz;

    // Face normals
    normals[0].x = rDir.y.x;
    normals[0].y = rDir.y.y;
    normals[0].z = rDir.y.z;
    normals[1].x = rDir.z.x;
    normals[1].y = rDir.z.y;
    normals[1].z = rDir.z.z;
    normals[2].x = xx;
    normals[2].y = xy;
    normals[2].z = xz;

    normals[3].x = -xx;
    normals[3].y = -xy;
    normals[3].z = -xz;
    normals[4].x = -rDir.z.x;
    normals[4].y = -rDir.z.y;
    normals[4].z = -rDir.z.z;
    normals[5].x = -rDir.y.x;
    normals[5].y = -rDir.y.y;
    normals[5].z = -rDir.y.z;
}
