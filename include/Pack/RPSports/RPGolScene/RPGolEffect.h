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
 * @brief Orientation and position
 */
struct RPGolPose {
    RPGolPose() {}
    RPGolPose(const RPGolDir& rDir, const RPGolVec3& rPos)
        : dir(rDir), pos(rPos) {}

    nw4r::math::MTX34 ToMtx() const {
        return nw4r::math::MTX34(dir.x.x, dir.y.x, dir.z.x, pos.x, //
                                 dir.x.y, dir.y.y, dir.z.y, pos.y, //
                                 dir.x.z, dir.y.z, dir.z.z, pos.z);
    }

    RPGolDir dir;  // at 0x0
    RPGolVec3 pos; // at 0x24
};

/**
 * @brief Effect that starts when it is constructed, and fades away by itself
 * after it is destroyed
 */
class RPGolEffect : public RPSysEffect {
public:
    RPGolEffect(const char* pName, const RPGolPose& rPose);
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
