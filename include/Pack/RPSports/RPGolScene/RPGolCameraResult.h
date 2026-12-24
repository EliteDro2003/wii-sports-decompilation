#ifndef RP_SPORTS_GOL_CAMERA_RESULT_H
#define RP_SPORTS_GOL_CAMERA_RESULT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Fixed camera behind the scorecard at the end of a normal game
 * @details RPGolCameraManager owns it, and RPGolSequenceStroke starts it. Each
 * course where a game can end has its own place.
 */
class RPGolCameraResult : public RPGolCameraBase {
public:
    RPGolCameraResult();
    virtual ~RPGolCameraResult(); // at 0x8

    virtual f32 GetBallScaleDepth(const RPGolBall* pBall);  // at 0xC
    virtual void Start();                                   // at 0x14
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C
};

//! @}

#endif
