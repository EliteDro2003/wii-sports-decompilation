#ifndef RP_SPORTS_GOL_CAMERA_SHOT_H
#define RP_SPORTS_GOL_CAMERA_SHOT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera behind the player before and during the shot
 * @details RPGolCameraManager owns it, and goes back to it for each shot. It
 * has two views that look along the shot:
 * - The high view is the normal one.
 * - The low view is close to the ground. The player can change to it on the
 *   green (RPGolPlayerManager), and it ends when the player addresses the ball.
 *
 * The third view shows the player from the front. The sequences use it before a
 * shot, for example when the next player is announced.
 */
class RPGolCameraShot : public RPGolCameraBase {
public:
    RPGolCameraShot();
    virtual ~RPGolCameraShot(); // at 0x8

    virtual void Start();                                   // at 0x14
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

    void ToggleView();

    bool IsPlayerView() const;
    void SetPlayerView(bool enable) {
        mIsPlayerView = enable;
    }
    void ResetView() {
        mIsLow = false;
    }
    f32 GetLowRate() const {
        return 1.0f - mHighRate;
    }
    f32 GetHighRate() const {
        return mHighRate;
    }

private:
    void Update(BOOL start);
    void UpdatePlayerView();

    RPGolVec2 mDir;     // at 0x48, direction on the ground
    f32 mHighRate;      // at 0x50, 0 for the low view and 1 for the high view
    bool mIsLow;        // at 0x54, mHighRate moves to 0 instead of 1
    bool mIsPlayerView; // at 0x55
};

//! @}

#endif
