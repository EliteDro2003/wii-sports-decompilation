#ifndef RP_SPORTS_GOL_BALLOON_H
#define RP_SPORTS_GOL_BALLOON_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolBall;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Balloon with the face of a player, above the ball of that player
 * @details RPGolBallManager owns one for each player, and draws those of the
 * players that wait. The balloon turns to the camera. After its timer runs out,
 * it fades out.
 */
class RPGolBalloon : public RPGolModel, public IRPGrpModelCallback {
public:
    RPGolBalloon() {}
    virtual ~RPGolBalloon() {} // at 0x8

    virtual void EditJointLocalMtx(RPGrpModel* pModel, u16 idx,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* pScale);

    void UpdateSide();
    void FadeOut(BOOL now);
    void Show();
    void SetDrawOrder(int order);
    void CalcModel(const RPGolBall* pBall);
    void LoadResource(int player);

private:
    //! Timer value of a balloon that fades out, and stays hidden until Show
    static const u32 TIMER_HIDDEN = 0x80000000;
    //! Timer value of a balloon that does not fade out
    static const int TIMER_VISIBLE = 0x7FFFFFFF;
    //! Frames that the balloon takes to fade out
    static const int FADE_FRAME = 30;

    bool mIsFlipped; // at 0x54, turned around, see UpdateSide
    int mTimer;      // at 0x58, frames before the balloon fades out
    int mFade;       // at 0x5C, frames since it started to fade out
};

//! @}

#endif
