#include <Pack/RPUtility/RPUtlDirMath.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Oriented box corners and face normals
 */
struct RPUtlBoxShape {
    nw4r::math::VEC3 corners[8]; // at 0x0
    nw4r::math::VEC3 normals[6]; // at 0x60
};

/**
 * @brief Push-out direction and depth for a point inside a box
 */
struct RPUtlBoxPushOut {
    nw4r::math::VEC3 normal; // at 0x0
    f32 depth;               // at 0xC
};

/**
 * @brief Tests whether a point is inside an oriented box, and if so finds the
 * nearest face
 *
 * @param rPoint Point to test
 * @param rCenter Box center
 * @param rDir Box axes
 * @param rHalf Box half extents
 * @param pOut Nearest face normal (world space) and distance to it
 * @return Whether the point is inside the box
 */
extern "C" bool fn_801CBE74(const nw4r::math::VEC3& rPoint,
                            const nw4r::math::VEC3& rCenter,
                            const RPUtlDir& rDir,
                            const nw4r::math::VEC3& rHalf,
                            RPUtlBoxPushOut* pOut) {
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

extern "C" void fn_801CBE70() {}

/**
 * @brief Builds the corners and face normals of an oriented box
 *
 * @param pOut Box shape
 * @param rCenter Box center
 * @param rDir Box axes
 * @param rHalf Box half extents
 */
extern "C" void fn_801CBB98(RPUtlBoxShape* pOut,
                            const nw4r::math::VEC3& rCenter,
                            const RPUtlDir& rDir,
                            const nw4r::math::VEC3& rHalf) {
    f32 zx, zy, zz;
    f32 xx, xy, xz;
    f32 yx, yy, yz;
    yx = rDir.y.x;
    yy = rDir.y.y;
    yz = rDir.y.z;
    xx = rDir.x.x;
    xy = rDir.x.y;
    xz = rDir.x.z;
    zx = rDir.z.x;
    zy = rDir.z.y;
    zz = rDir.z.z;

    f32 eyx = yx * rHalf.y;
    f32 eyy = yy * rHalf.y;
    f32 eyz = yz * rHalf.y;

    f32 exx = xx * rHalf.x;
    f32 exy = xy * rHalf.x;
    f32 exz = xz * rHalf.x;

    f32 pxx = rCenter.x + exx;
    f32 mxx = rCenter.x - exx;
    f32 pxy = rCenter.y + exy;
    f32 mxy = rCenter.y - exy;
    f32 pxz = rCenter.z + exz;
    f32 mxz = rCenter.z - exz;

    f32 ezx = zx * rHalf.z;
    f32 ezy = zy * rHalf.z;
    f32 ezz = zz * rHalf.z;

    f32 ppx = eyx + ezx;
    f32 pmx = eyx - ezx;
    f32 ppy = eyy + ezy;
    f32 pmy = eyy - ezy;
    f32 ppz = eyz + ezz;
    f32 pmz = eyz - ezz;

    pOut->normals[0].x = yx;
    pOut->normals[0].y = yy;
    pOut->normals[0].z = yz;
    pOut->normals[1].x = zx;
    pOut->normals[1].y = zy;
    pOut->normals[1].z = zz;
    pOut->normals[2].x = xx;
    pOut->normals[2].y = xy;
    pOut->normals[2].z = xz;
    pOut->normals[3].x = -xx;
    pOut->normals[3].y = -xy;
    pOut->normals[3].z = -xz;
    pOut->normals[4].x = -zx;
    pOut->normals[4].y = -zy;
    pOut->normals[4].z = -zz;
    pOut->normals[5].x = -yx;
    pOut->normals[5].y = -yy;
    pOut->normals[5].z = -yz;

    pOut->corners[0].x = mxx + ppx;
    pOut->corners[0].y = mxy + ppy;
    pOut->corners[0].z = mxz + ppz;

    pOut->corners[1].x = pxx + ppx;
    pOut->corners[1].y = pxy + ppy;
    pOut->corners[1].z = pxz + ppz;

    pOut->corners[2].x = pxx + pmx;
    pOut->corners[2].y = pxy + pmy;
    pOut->corners[2].z = pxz + pmz;

    pOut->corners[3].x = mxx + pmx;
    pOut->corners[3].y = mxy + pmy;
    pOut->corners[3].z = mxz + pmz;

    pOut->corners[4].x = pxx - pmx;
    pOut->corners[4].y = pxy - pmy;
    pOut->corners[4].z = pxz - pmz;

    pOut->corners[5].x = mxx - pmx;
    pOut->corners[5].y = mxy - pmy;
    pOut->corners[5].z = mxz - pmz;

    pOut->corners[6].x = mxx - ppx;
    pOut->corners[6].y = mxy - ppy;
    pOut->corners[6].z = mxz - ppz;

    pOut->corners[7].x = pxx - ppx;
    pOut->corners[7].y = pxy - ppy;
    pOut->corners[7].z = pxz - ppz;
}
