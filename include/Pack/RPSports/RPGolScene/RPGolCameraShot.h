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
 */
class RPGolCameraShot : public RPGolCameraBase {
public:
    RPGolCameraShot();
    virtual ~RPGolCameraShot(); // at 0x8

    virtual void Start();                                   // at 0x14
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

    /**
     * @brief Changes between the high and the low view, with a sound
     */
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
    /**
     * @brief Makes the view
     *
     * @param start Whether to keep the camera angle
     */
    void Update(BOOL start);
    /**
     * @brief Makes the close view of the player
     */
    void UpdatePlayerView();

    RPGolVec2 mDir;     // at 0x48, direction on the ground
    f32 mHighRate;      // at 0x50, 0 for the low view and 1 for the high view
    bool mIsLow;        // at 0x54
    bool mIsPlayerView; // at 0x55
};

//! @}

#endif
