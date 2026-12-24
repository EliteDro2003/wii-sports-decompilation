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
 * @details RPGolCameraZoom owns the only one, and uses it to see how far the
 * highest point of the shot is above the screen.
 */
class RPGolViewClipper {
public:
    /**
     * @brief Plane that the sphere is outside of
     */
    enum EResult {
        RESULT_INSIDE, //!< None
        RESULT_NEAR,
        RESULT_FAR,
        RESULT_TOP,
        RESULT_BOTTOM,
        RESULT_RIGHT,
        RESULT_LEFT,
    };

    RPGolViewClipper();

    void SetFrustum(f32 width, f32 height, f32 fovy, f32 near, f32 far,
                    f32 left, f32 right, f32 top, f32 bottom);
    void SetFrustum(const EGG::Screen* pScreen, f32 scale);

    int Test(nw4r::math::VEC3* pNormal, f32* pDist);
    f32 GetTopDistance(const nw4r::math::MTX34& rViewMtx,
                       const nw4r::math::VEC3& rPos, f32 radius);

private:
    static const int PLANE_NUM = 4;

    f32 mNear; // at 0x0
    f32 mFar;  // at 0x4
    //! Normals that point out of the view: left, top, right, bottom
    nw4r::math::VEC3 mPlanes[PLANE_NUM]; // at 0x8
    nw4r::math::VEC3 mPos;               // at 0x38, sphere, in view space
    f32 mRadius;                         // at 0x44
    s32 mStep;                           // at 0x48, next step of Test (0-3)
};

//! @}

#endif
