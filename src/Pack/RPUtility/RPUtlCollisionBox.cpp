#include <Pack/RPUtility/RPUtlCollisionBox.h>
#include <Pack/RPUtility/RPUtlDirMath.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

bool RPUtlBoxShape::TestPoint(const nw4r::math::VEC3& rPoint,
                              const nw4r::math::VEC3& rCenter,
                              const RPUtlDir& rDir,
                              const nw4r::math::VEC3& rHalf, PushOut* pOut) {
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

RPUtlBoxShape::RPUtlBoxShape() {}

void RPUtlBoxShape::Set(const nw4r::math::VEC3& rCenter, const RPUtlDir& rDir,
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

    normals[0].x = yx;
    normals[0].y = yy;
    normals[0].z = yz;
    normals[1].x = zx;
    normals[1].y = zy;
    normals[1].z = zz;
    normals[2].x = xx;
    normals[2].y = xy;
    normals[2].z = xz;
    normals[3].x = -xx;
    normals[3].y = -xy;
    normals[3].z = -xz;
    normals[4].x = -zx;
    normals[4].y = -zy;
    normals[4].z = -zz;
    normals[5].x = -yx;
    normals[5].y = -yy;
    normals[5].z = -yz;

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
}
