#ifndef RP_SPORTS_GOL_VIEW_CLIPPER_H
#define RP_SPORTS_GOL_VIEW_CLIPPER_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
namespace EGG {
class Screen;
}

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. The code is almost the same as RPUtlViewClipper.

/**
 * @brief Tests a sphere against a view frustum, one plane pair per call
 */
class RPGolViewClipper {
public:
    /**
     * @brief Result of a clip test
     */
    enum EResult {
        RESULT_INSIDE,
        RESULT_NEAR,
        RESULT_FAR,
        RESULT_PLANE_1,
        RESULT_PLANE_3,
        RESULT_PLANE_2,
        RESULT_PLANE_0,
    };

    RPGolViewClipper();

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
    void SetFrustum(f32 width, f32 height, f32 fovy, f32 near, f32 far,
                    f32 left, f32 right, f32 top, f32 bottom);
    /**
     * @brief Builds the frustum planes from a screen
     *
     * @param scale Scale of every edge
     */
    void SetFrustum(const EGG::Screen* pScreen, f32 scale);

    /**
     * @brief Runs the next step of the clip test
     *
     * @param[out] pNormal Normal of the last plane tested (optional)
     * @param[out] pDist Distance outside of that plane (optional)
     * @return Which plane the sphere is outside of, or RESULT_INSIDE
     */
    int Test(nw4r::math::VEC3* pNormal, f32* pDist);
    /**
     * @brief Gets the distance of a sphere outside of the second plane
     *
     * @return Distance, or zero if the sphere is inside of that plane
     */
    f32 TestPlane1(const nw4r::math::MTX34& rViewMtx,
                   const nw4r::math::VEC3& rPos, f32 radius);

private:
    static const int PLANE_NUM = 4;

    f32 mNear;                               // at 0x0
    f32 mFar;                                // at 0x4
    nw4r::math::VEC3 mPlanes[PLANE_NUM];     // at 0x8
    nw4r::math::VEC3 mPos;                   // at 0x38
    f32 mRadius;                             // at 0x44
    s32 mStep;                               // at 0x48
};

//! @}

#endif
