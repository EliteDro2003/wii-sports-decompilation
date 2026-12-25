#ifndef RP_SPORTS_GOL_TARGET_PIN_H
#define RP_SPORTS_GOL_TARGET_PIN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPSysEffect;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pin that marks where the ball hit a target
 * @details RPGolFieldManager owns one for each shot of a game of target
 * practice. RPGolSequenceTarget starts it when a shot gets points. It stays
 * until the course is reset, and moves with a target of type C.
 */
class RPGolTargetPin : public RPGolModel {
public:
    RPGolTargetPin();
    virtual ~RPGolTargetPin() {} // at 0x8

    void LoadResource();
    void Reset();
    void Calc();

    void Start(const RPGolVec3& rPos, const nw4r::math::MTX34* pMtx);

    void CalcModel();

    int GetFrame();

private:
    bool mIsActive;                 // at 0x50
    const nw4r::math::MTX34* mpMtx; // at 0x54, matrix of the target, or NULL
    RPGolVec3 mLocalPos;            // at 0x58, position in that matrix
    RPSysEffect* mpLight;           // at 0x64
    RPSysEffect* mpGlow;            // at 0x68
    RPSysEffect* mpRing;            // at 0x6C
};

//! @}

#endif
