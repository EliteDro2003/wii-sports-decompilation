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
 */
class RPGolTargetPin : public RPGolModel {
public:
    RPGolTargetPin();
    virtual ~RPGolTargetPin() {} // at 0x8

    void LoadResource();
    void Reset();
    void Calc();

    /**
     * @brief Shows the pin
     *
     * @param rPos Position (in the space of the matrix, if there is one)
     * @param pMtx Matrix of a moving target, or NULL
     */
    void Start(const RPGolVec3& rPos, const nw4r::math::MTX34* pMtx);

    /**
     * @brief Draws the model
     */
    void CalcModel();

    /**
     * @brief Gets the frame of the color animation
     */
    int GetFrame();

private:
    bool mIsActive;                 // at 0x50
    const nw4r::math::MTX34* mpMtx; // at 0x54
    RPGolVec3 mLocalPos;            // at 0x58
    RPSysEffect* mpLight;           // at 0x64
    RPSysEffect* mpGlow;            // at 0x68
    RPSysEffect* mpRing;            // at 0x6C
};

//! @}

#endif
