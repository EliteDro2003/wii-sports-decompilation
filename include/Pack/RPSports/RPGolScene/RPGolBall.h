#ifndef RP_SPORTS_GOL_BALL_H
#define RP_SPORTS_GOL_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Golf ball
 */
class RPGolBall : public RPGolDebugObject {
public:
    virtual ~RPGolBall(); // at 0x8

    // NOTE: These two only return a constant.
    static f32 fn_80297924();
    static f32 fn_8029792C();

public:
    // TODO: not mapped yet
    char unk4[0x4C - 0x4];    // at 0x4
    RPGolVec3* mpPos;         // at 0x4C
    char unk50[0x1AC - 0x50]; // at 0x50
};

//! @}

#endif
