#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlViewClipper.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlViewClipper::RPUtlViewClipper() {
    mNear = 0.0f;
    mFar = 0.0f;

    nw4r::math::VEC3* pPlane = &mPlanes[PLANE_NUM - 1];
    do {
        pPlane->x = RPUtlDirMath::VEC3_ZERO.x;
        pPlane->y = RPUtlDirMath::VEC3_ZERO.y;
        pPlane->z = RPUtlDirMath::VEC3_ZERO.z;
    } while (--pPlane >= mPlanes);

    mPos.x = RPUtlDirMath::VEC3_ZERO.x;
    mPos.y = RPUtlDirMath::VEC3_ZERO.y;
    mPos.z = RPUtlDirMath::VEC3_ZERO.z;
    mRadius = 0.0f;
    mStep = 0;
}

/**
 * @brief Sets the view
 *
 * @param width Width of the screen
 * @param height Height of the screen
 * @param fovy Vertical field of view in degrees
 * @param near Distance of the near plane
 * @param far Distance of the far plane
 * @param left Part of the left half to use, 1 for all of it
 * @param right The same for the right half
 * @param top The same for the top half
 * @param bottom The same for the bottom half
 */
void RPUtlViewClipper::SetFrustum(f32 width, f32 height, f32 fovy, f32 near,
                                  f32 far, f32 left, f32 right, f32 top,
                                  f32 bottom) {
    mNear = near;
    mFar = far;

    f32 halfFovy = 0.5f * fovy;
    f32 t = mNear * nw4r::math::TanDeg(halfFovy);
    f32 r = t * width / height;

    // Corners of the near plane (bottom left, top left, ...). Each side plane
    // goes through the camera and two of them.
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
 * @brief Sets the sphere and starts a new test
 *
 * @param rViewMtx View matrix
 * @param rPos Center in world space
 * @param radius Radius. A negative one demands a distance from the edge.
 */
void RPUtlViewClipper::SetSphere(const nw4r::math::MTX34& rViewMtx,
                                 const nw4r::math::VEC3& rPos, f32 radius) {
    PSMTXMultVec(rViewMtx, rPos, mPos);
    mRadius = radius;
    mStep = 0;
}

/**
 * @brief Tests the planes until the sphere is outside of one
 * @details The next call goes on with the next pair of planes. So it reports
 * only one plane of each pair.
 *
 * @param[out] pNormal Normal of the last side tested, or NULL. It is in view
 * space and points outward.
 * @param[out] pDist Distance between the sphere and the plane, or NULL. Only
 * set if the sphere is outside.
 * @return Side at which the sphere is outside, or RESULT_INSIDE at the end
 */
int RPUtlViewClipper::Test(nw4r::math::VEC3* pNormal, f32* pDist) {
    int result;
    f32 dist;

    switch (mStep) {
    case 0:
        // Near and far (the view goes along -Z)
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
    case 1:
        // Left and right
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
    case 2:
        // Top and bottom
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
