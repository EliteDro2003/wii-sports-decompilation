#ifndef RP_SPORTS_GOL_UTL_MTX_H
#define RP_SPORTS_GOL_UTL_MTX_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Orientation helpers of golf
 * @details An RPGolDir holds the X, Y and Z axes of an orientation, in world
 * space. Models face along Z. The Z axis of a camera points backwards.
 */
class RPGolUtlMtx {
public:
    static const RPGolDir IDENTITY;

public:
    static void FromQuat(RPGolDir* pOut, const nw4r::math::QUAT& rQuat);
    static void ToQuat(const RPGolDir& rDir, nw4r::math::QUAT* pOut);
    static void Rotate(RPGolDir* pDir, const nw4r::math::MTX34& rMtx);
    static void MakeInvMtx(RPGolDir& rDir, const RPGolVec3& rPos,
                           nw4r::math::MTX34* pOut);

    static void FromUpDir(RPGolDir* pOut, const RPGolVec3& rUp,
                          const RPGolVec3& rDir);
    static void FromDirUp(RPGolDir* pOut, const RPGolVec3& rDir,
                          const RPGolVec3& rUp);

    static void FromRotY(RPGolDir* pOut, f32 rad);
    static void FromRotX(RPGolDir* pOut, f32 rad);

    static void FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir, f32 rad);
    static void FromDir(RPGolDir* pOut, const RPGolVec3& rDir);
    static void FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir);

    static void MultTranspose(RPGolDir* pOut, const RPGolDir& rA,
                              const RPGolDir& rB);
    static void Normalize(RPGolDir* pDir);
    static void MakeFromZ(RPGolDir* pDir);
};

//! @}

#endif
