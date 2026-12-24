#ifndef RP_SPORTS_GOL_CAMERA_DEMO_H
#define RP_SPORTS_GOL_CAMERA_DEMO_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>

#include <nw4r/g3d/res/g3d_resanmscn.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that plays a camera animation of the course
 * @details RPGolCameraManager owns it. RPGolFieldManager selects the animation
 * of the course when it loads the models, and the sequences start the camera to
 * introduce a hole.
 */
class RPGolCameraDemo : public RPGolCameraBase {
public:
    RPGolCameraDemo();
    virtual ~RPGolCameraDemo(); // at 0x8

    virtual void Start();                                   // at 0x14
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

    void SetAnim(RPGrpHandle handle, const char* pName, int end);

    BOOL IsPlaying() const {
        return mFrame < mEndFrame;
    }

private:
    nw4r::g3d::ResAnmScn mScn; // at 0x48
    int mFrame;                // at 0x4C, next frame to show
    int mEndFrame;             // at 0x50, number of frames to play
};

//! @}

#endif
