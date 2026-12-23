#include <Pack/RPSports/RPGolScene/RPGolCollision.h>

#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

BOOL RPGolCollision::TestSphere(const RPGolVec3& rPos, const RPGolVec3& rCenter,
                                f32 radius, f32 otherRadius, RPGolVec3* pNormal,
                                f32* pDepth) {
    f32 reach = radius + otherRadius;
    RPGolVec3 diff = rPos - rCenter;
    if (nw4r::math::VEC3LenSq(&diff) > reach * reach) {
        return FALSE;
    }

    if (pNormal != NULL || pDepth != NULL) {
        f32 dist = RPGolUtlVec::Normalize(diff, &diff);
        if (0.0f == dist) {
            diff.x = RPGolUtlVec::Y.x;
            diff.y = RPGolUtlVec::Y.y;
            diff.z = RPGolUtlVec::Y.z;
        }

        reach -= dist;
        if (pNormal != NULL) {
            pNormal->x = diff.x;
            pNormal->y = diff.y;
            pNormal->z = diff.z;
        }
        if (pDepth != NULL) {
            *pDepth = reach;
        }
    }
    return TRUE;
}

BOOL RPGolCollision::TestCylinder(const RPGolVec3& rPos,
                                  const RPGolVec3& rCenter, f32 radius,
                                  f32 cylRadius, f32 height, RPGolVec3* pNormal,
                                  f32* pDepth) {
    f32 reach = radius + cylRadius;
    RPGolVec2 diff;
    RPGolMath::SubXZ(&diff, rCenter, rPos);
    if (diff.LenSq() > reach * reach) {
        return FALSE;
    }

    f32 y = rPos.y - rCenter.y;
    bool isSide = y * y < height * height;
    if (isSide) {
        if (pNormal != NULL || pDepth != NULL) {
            f32 dist = RPGolMath::Normalize(&diff);
            if (0.0f == dist) {
                diff.x = RPGolMath::VEC2_X.x;
                diff.y = RPGolMath::VEC2_X.y;
            }

            reach -= dist;
            if (pNormal != NULL) {
                pNormal->Set(diff.x, 0.0f, diff.y);
            }
            if (pDepth != NULL) {
                *pDepth = reach;
            }
        }
        return TRUE;
    }

    RPGolVec3 center = rCenter;
    if (y > height) {
        center.y += height;
    } else {
        center.y -= height;
    }
    return TestSphere(rPos, center, radius, cylRadius, pNormal, pDepth);
}
