#ifndef RP_SPORTS_TNS_CAMERA_BASE_H
#define RP_SPORTS_TNS_CAMERA_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsCameraManager;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the cameras of RPTnsCameraManager
 *
 * @details Each view has one object of every camera, and one of them is current.
 * A camera sets its position, orientation and field of view, and the manager
 * reads them through GetView.
 *
 * The Z axis of the orientation points backwards, from the scene to the
 * camera.
 */
class RPTnsCameraBase : public RP_DEBUG_STUB_2 {
public:
    RPTnsCameraBase();
    virtual ~RPTnsCameraBase() {} // at 0x8

    virtual void OnReset(); // at 0xC
    virtual void Calc() {}  // at 0x10
    /**
     * @brief Called when the camera becomes the current one
     */
    virtual void OnEnter() {} // at 0x14
    /**
     * @brief Called when another camera becomes the current one
     */
    virtual void OnLeave() {} // at 0x18
    /**
     * @brief Updates the camera after the objects
     */
    virtual void OnCalcView(); // at 0x1C
    /**
     * @brief Gets the view of the camera
     *
     * @param[out] pPos Position
     * @param[out] pDir Orientation
     * @param[out] pFovy Field of view
     */
    virtual void GetView(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                         f32* pFovy) {
        *pPos = mPos;
        *pDir = mDir;
        *pFovy = mFovy;
    } // at 0x20

    /**
     * @brief Calls OnReset
     */
    void Reset();
    /**
     * @brief Calls OnCalcView
     */
    void CalcView();

    void GetAngles(f32* pPitch, f32* pYaw);
    void CalcAngles(const nw4r::math::VEC3& rVec, const RPUtlDir& rDir,
                    f32* pPitch, f32* pYaw);

public:
    RPTnsCameraManager* mpManager;     // at 0x4
    nw4r::math::VEC3 mPos;             // at 0x8
    RPUtlDir mDir;                     // at 0x14
    f32 mFovy;                         // at 0x38, in degrees
    f32 mNear;                         // at 0x3C
    const nw4r::math::VEC3* mpTarget;  // at 0x40, never read
    nw4r::math::VEC3 unk44;            // at 0x44, set to 0, never read
    //! Point that the camera looks at, for RPTnsCameraNormal::EBlend_Target.
    //! Only RPTnsCameraNormal and RPTnsCameraIntro set it
    nw4r::math::VEC3 mLookPos;         // at 0x50
    //! How far the picture is moved to the right, in screen units
    f32 mScreenOffsetX;                // at 0x5C
};

//! @}

#endif
