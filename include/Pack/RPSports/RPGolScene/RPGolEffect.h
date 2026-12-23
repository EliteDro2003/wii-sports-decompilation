#ifndef RP_SPORTS_GOL_EFFECT_H
#define RP_SPORTS_GOL_EFFECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Effect that starts when it is constructed, and fades away by itself
 * after it is destroyed
 */
class RPGolEffect : public RPSysEffect {
public:
    RPGolEffect(const char* pName, const nw4r::math::MTX34* pMtx);
    /**
     * @brief Constructor
     *
     * @param pName Effect name
     * @param rPos Position
     * @param rNormal Normal of the ground
     * @param depth Distance to move against the normal
     */
    RPGolEffect(const char* pName, const RPGolVec3& rPos,
                const RPGolVec3& rNormal, f32 depth);
    RPGolEffect(const char* pName, const RPGolVec3& rPos,
                const RPGolVec3& rDir);
    RPGolEffect(const char* pName, const RPGolVec3& rPos);

    virtual ~RPGolEffect(); // at 0x8
};

//! @}

#endif
