#ifndef RP_SPORTS_GOL_CAMERA_MAP_H
#define RP_SPORTS_GOL_CAMERA_MAP_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPAudio/RPSndActor2D.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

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
     * @brief Stops the zoom at the start
     */
    void Stop();
    /**
     * @brief Shows the whole area around the ball at once
     */
    void Finish();
    /**
     * @brief Tests whether the zoom has started
     */
    BOOL IsStart() const;

private:
    //! Frames before the zoom starts
    enum { WAIT_FRAME = 40 };

    bool mIsZoom;          // at 0x48
    int mWait;             // at 0x4C
    f32 mZoomRate;         // at 0x50
    f32 mHoleScale;        // at 0x54
    f32 mBallScale;        // at 0x58
    TRPSndActor2D<5, 5>* mpSound; // at 0x5C
};

//! @}

#endif
