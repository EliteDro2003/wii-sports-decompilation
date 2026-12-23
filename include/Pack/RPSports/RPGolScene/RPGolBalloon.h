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
 * @brief Balloon that shows the position of the ball of a player
 */
class RPGolBalloon : public RPGolModel, public IRPGrpModelCallback {
public:
    RPGolBalloon() {}
    virtual ~RPGolBalloon() {} // at 0x8

    virtual void EditJointLocalMtx(RPGrpModel* pModel, u16 idx,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* pScale);

    void fn_802B020C();
    void fn_802B02A8(BOOL near);
    void fn_802B02F8();
    void SetDrawOrder(int order);
    void fn_802B03B8(const RPGolBall* pBall);
    void LoadResource(int player);

private:
    //! Timer value of a balloon that stays hidden
    static const u32 TIMER_HIDDEN = 0x80000000;
    //! Timer value of a balloon that stays visible
    static const int TIMER_VISIBLE = 0x7FFFFFFF;
    //! Frames that the balloon takes to fade out
    static const int FADE_FRAME = 30;

    bool mIsFlipped; // at 0x54, whether the pin is on the left of the ball
    int mTimer;      // at 0x58, frames before the balloon fades out
    int mFade;       // at 0x5C
};

//! @}

#endif
