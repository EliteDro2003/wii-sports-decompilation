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
 */
class RPGolCameraMap : public RPGolCameraBase {
public:
    RPGolCameraMap();
    virtual ~RPGolCameraMap(); // at 0x8

    virtual void Calc(); // at 0x1C

    /**
     * @brief Moves the camera to the start of a shot
     *
     * @param player Player that takes the shot, or nonzero to keep the map
     */
    void SetupShot(int player);
    /**
     * @brief Starts the camera without waiting for the zoom
     */
    void StartZoomed();
    /**
     * @brief Starts the camera
     */
    void StartZoom();
    /**
     * @brief Tests whether the camera has been started
     */
    BOOL IsStarted() const;

    // NOTE: Name is a guess (RPGolFieldManager)
    bool IsZoom() const {
        return mIsZoom;
    }
    /**
     * @brief Gets the scale of the map compared with its last scale
     * @note Name is a guess (RPGolFieldManager)
     */
    f32 GetZoomScale() const {
        if (!mIsZoom) {
            return 1.0f;
        }
        return SmoothStep(mHoleScale, mBallScale, mZoomRate) / mBallScale;
    }

private:
    //! Frames before the zoom
    enum { WAIT_FRAME = 40 };

    bool mIsZoom;     // at 0x48, zoom in on the area between ball and pin
    int mWait;        // at 0x4C, more than WAIT_FRAME until the camera starts
    f32 mZoomRate;    // at 0x50
    f32 mHoleScale;   // at 0x54
    f32 mBallScale;   // at 0x58
    RPGolSystemSound* mpSound; // at 0x5C
};

//! @}

#endif
