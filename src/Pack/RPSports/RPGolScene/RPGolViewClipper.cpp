#include <Pack/RPSports/RPGolScene/RPGolViewClipper.h>

#include <Pack/RPSports/RPGolScene/RPGolMath2.h>

#include <egg/gfxe/eggScreen.h>

/**
 * @brief Clears the planes and the sphere
 */
RPGolViewClipper::RPGolViewClipper() {
    mNear = 0.0f;
    mFar = 0.0f;

    nw4r::math::VEC3* pPlane = &mPlanes[PLANE_NUM - 1];
    do {
        pPlane->x = RPGolMath2::VEC3_ZERO.x;
        pPlane->y = RPGolMath2::VEC3_ZERO.y;
        pPlane->z = RPGolMath2::VEC3_ZERO.z;
    } while (--pPlane >= mPlanes);

    mPos.x = RPGolMath2::VEC3_ZERO.x;
    mPos.y = RPGolMath2::VEC3_ZERO.y;
    mPos.z = RPGolMath2::VEC3_ZERO.z;
    mRadius = 0.0f;
    mStep = 0;
}

/**
 * @brief Gets how far a sphere is above the top plane of the view
 *
 * @return Distance, or zero if the sphere is not completely above that plane
 */
f32 RPGolViewClipper::GetTopDistance(const nw4r::math::MTX34& rViewMtx,
                                     const nw4r::math::VEC3& rPos,
                                     f32 radius) {
    PSMTXMultVec(rViewMtx, rPos, mPos);
    mRadius = radius;
    mStep = 0;

    int result;
    f32 dist;
    while ((result = Test(NULL, &dist)) != RESULT_INSIDE) {
        if (result == RESULT_TOP) {
            return dist;
        }
    }

    return 0.0f;
}

/**
 * @brief Builds the frustum planes from a screen
 *
 * @param scale Scale of every edge
 */
void RPGolViewClipper::SetFrustum(const EGG::Screen* pScreen, f32 scale) {
    SetFrustum(static_cast<u16>(pScreen->GetWidth()),
               static_cast<u16>(pScreen->GetHeight()), pScreen->GetFovy(),
               pScreen->GetNearZ(), pScreen->GetFarZ(), scale, scale, scale,
               scale);
}

/**
 * @brief Builds the frustum planes
 *
 * @param width Viewport width
 * @param height Viewport height
 * @param fovy Vertical field of view, in degrees
 * @param near Near plane distance
 * @param far Far plane distance
 * @param left Left edge scale
 * @param right Right edge scale
 * @param top Top edge scale
 * @param bottom Bottom edge scale
 */
void RPGolViewClipper::SetFrustum(f32 width, f32 height, f32 fovy, f32 near,
                                  f32 far, f32 left, f32 right, f32 top,
                                  f32 bottom) {
    mNear = near;
    mFar = far;

    f32 halfFovy = 0.5f * fovy;
    f32 t = mNear * nw4r::math::TanDeg(halfFovy);
    f32 r = t * width / height;

    // Corners of the near plane
    nw4r::math::VEC3 bl(-r * left, -t * bottom, -mNear);
    nw4r::math::VEC3 tl(-r * left, t * top, -mNear);
    nw4r::math::VEC3 tr(r * right, t * top, -mNear);
    nw4r::math::VEC3 br(r * right, -t * bottom, -mNear);

    PSVECCrossProduct(tl, bl, mPlanes[0]);
    PSVECCrossProduct(tr, tl, mPlanes[1]);
    PSVECCrossProduct(br, tr, mPlanes[2]);
    PSVECCrossProduct(bl, br, mPlanes[3]);

    PSVECNormalize(mPlanes[0], mPlanes[0]);
    PSVECNormalize(mPlanes[1], mPlanes[1]);
    PSVECNormalize(mPlanes[2], mPlanes[2]);
    PSVECNormalize(mPlanes[3], mPlanes[3]);
}

/**
 * @brief Runs the clip test up to the next plane that the sphere is outside of
 * @details There are three steps with two planes each: near and far, left and
 * right, top and bottom. A call goes on after the step in which the last one
 * stopped. If a sphere is outside of the first plane of a step, the second one
 * is not tested. The function does not reset mStep.
 *
 * @param[out] pNormal Normal of the last plane tested, or NULL
 * @param[out] pDist Distance of the sphere outside of that plane, or NULL. Not
 * set for RESULT_INSIDE
 * @return EResult
 */
int RPGolViewClipper::Test(nw4r::math::VEC3* pNormal, f32* pDist) {
    int result;
    f32 dist;

    switch (mStep) {
    // Near and far. The view looks along the negative Z axis
    case 0:
        mStep++;

        dist = mNear + mPos.z - mRadius;
        if (dist > 0.0f) {
            if (pNormal != NULL) {
                pNormal->x = pNormal->y = 0.0f;
                pNormal->z = 1.0f;
            }

            result = RESULT_NEAR;
            break;
        }

        dist = -mFar - mPos.z - mRadius;
        if (dist > 0.0f) {
            if (pNormal != NULL) {
                pNormal->x = pNormal->y = 0.0f;
                pNormal->z = -1.0f;
            }

            result = RESULT_FAR;
            break;
        }
    // Left and right
    case 1:
        mStep++;

        dist = mPos.x * mPlanes[0].x + mPos.y * mPlanes[0].y +
               mPos.z * mPlanes[0].z - mRadius;
        if (pNormal != NULL) {
            pNormal->x = mPlanes[0].x;
            pNormal->y = mPlanes[0].y;
            pNormal->z = mPlanes[0].z;
        }
        if (dist > 0.0f) {
            result = RESULT_LEFT;
            break;
        }

        dist = mPos.x * mPlanes[2].x + mPos.y * mPlanes[2].y +
               mPos.z * mPlanes[2].z - mRadius;
        if (pNormal != NULL) {
            pNormal->x = mPlanes[2].x;
            pNormal->y = mPlanes[2].y;
            pNormal->z = mPlanes[2].z;
        }
        if (dist > 0.0f) {
            result = RESULT_RIGHT;
            break;
        }
    // Top and bottom
    case 2:
        mStep++;

        dist = mPos.x * mPlanes[1].x + mPos.y * mPlanes[1].y +
               mPos.z * mPlanes[1].z - mRadius;
        if (pNormal != NULL) {
            pNormal->x = mPlanes[1].x;
            pNormal->y = mPlanes[1].y;
            pNormal->z = mPlanes[1].z;
        }
        if (dist > 0.0f) {
            result = RESULT_TOP;
            break;
        }

        dist = mPos.x * mPlanes[3].x + mPos.y * mPlanes[3].y +
               mPos.z * mPlanes[3].z - mRadius;
        if (pNormal != NULL) {
            pNormal->x = mPlanes[3].x;
            pNormal->y = mPlanes[3].y;
            pNormal->z = mPlanes[3].z;
        }
        if (dist > 0.0f) {
            result = RESULT_BOTTOM;
            break;
        }
    case 3:
        return RESULT_INSIDE;
    }

    if (pDist != NULL) {
        *pDist = dist;
    }

    return result;
}
