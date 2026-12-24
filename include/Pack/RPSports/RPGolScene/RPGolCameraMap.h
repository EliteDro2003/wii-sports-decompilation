#ifndef RP_SPORTS_GOL_CAMERA_MAP_H
#define RP_SPORTS_GOL_CAMERA_MAP_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolSystemSound;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Interpolates with a slow start and end
 */
static inline f32 SmoothStep(f32 from, f32 to, f32 t) {
    return from + (2.0f * t - 3.0f) * (t * (t * (from - to)));
}

/**
 * @brief Camera of the course map
 * @details RPGolCameraManager owns it, and updates it in each frame next to the
 * active camera. It looks straight down, in a view without perspective.
 *
 * The map first shows the hole, from the tee to the target of the map
 * (RPGolConfig::GetMapTarget). If the ball is close enough to the pin, it then
 * zooms in on the area between the ball and the pin. The sequences start this
 * with StartZoom when the player can shoot.
 */
class RPGolCameraMap : public RPGolCameraBase {
public:
    RPGolCameraMap();
    virtual ~RPGolCameraMap(); // at 0x8

    virtual void Calc(); // at 0x1C

    void SetupShot(BOOL retry);
    void StartZoomed();
    void StartZoom();
    BOOL IsStarted() const;

    /**
     * @brief Tests whether the map zooms in for this shot
     */
    bool IsZoom() const {
        return mIsZoom;
    }
    /**
     * @brief Gets the scale of the map, relative to the scale at the end of the
     * zoom
     */
    f32 GetZoomScale() const {
        if (!mIsZoom) {
            return 1.0f;
        }
        return SmoothStep(mHoleScale, mBallScale, mZoomRate) / mBallScale;
    }

private:
    //! Frames from the start of the camera to the zoom
    enum { WAIT_FRAME = 40 };

    bool mIsZoom;    // at 0x48, zoom in on the area between ball and pin
    int mWait;       // at 0x4C, frames until the zoom, see WAIT_FRAME
    f32 mZoomRate;   // at 0x50, 0 (whole hole) to 1 (ball and pin)
    f32 mHoleScale;  // at 0x54, scale that shows the whole hole
    f32 mBallScale;  // at 0x58, scale that shows the ball and the pin
    RPGolSystemSound* mpSound; // at 0x5C
};

//! @}

#endif
