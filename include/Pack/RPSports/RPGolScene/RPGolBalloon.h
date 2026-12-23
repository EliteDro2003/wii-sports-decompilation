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
    void fn_802B03B8(RPGolBall* pBall);
    void LoadResource(int player);

private:
    // TODO: not mapped yet
    char unk54[0x60 - 0x54]; // at 0x54
};

//! @}

#endif
