#ifndef RP_UTILITY_VIEW_CLIPPER_H
#define RP_UTILITY_VIEW_CLIPPER_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Tests a sphere against the view of a camera
 * @details The cameras of Tennis use it. SetFrustum sets the view, then
 * SetSphere starts a test. Each call of Test goes on with the next pair of
 * planes, so a loop gets up to three sides at which the sphere is outside.
 */
class RPUtlViewClipper {
public:
    /**
     * @brief Side at which the sphere is completely outside
     */
    enum EResult {
        RESULT_INSIDE,
        RESULT_NEAR,
        RESULT_FAR,
        RESULT_TOP,
        RESULT_BOTTOM,
        RESULT_RIGHT,
        RESULT_LEFT,
    };

    RPUtlViewClipper();

    void SetFrustum(f32 width, f32 height, f32 fovy, f32 near, f32 far,
                    f32 left, f32 right, f32 top, f32 bottom);

    void SetSphere(const nw4r::math::MTX34& rViewMtx,
                   const nw4r::math::VEC3& rPos, f32 radius);

    int Test(nw4r::math::VEC3* pNormal, f32* pDist);

private:
    static const int PLANE_NUM = 4;

    f32 mNear; // at 0x0
    f32 mFar;  // at 0x4
    //! Normals of the sides: left, top, right, bottom. They point outward.
    nw4r::math::VEC3 mPlanes[PLANE_NUM]; // at 0x8
    //! Center of the sphere in view space
    nw4r::math::VEC3 mPos; // at 0x38
    f32 mRadius;           // at 0x44
    //! Next planes to test: 0 near and far, 1 left and right, 2 top and
    //! bottom, 3 none
    s32 mStep; // at 0x48
};

//! @}

#endif
