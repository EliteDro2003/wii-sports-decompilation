#ifndef RP_SPORTS_GOL_MATH_H
#define RP_SPORTS_GOL_MATH_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Angle and 2D vector helpers of golf
 * @details The 2D vectors lie on the ground: their Y is the Z of the world.
 * FromAngle and ToAngle measure from +Z towards +X. Rotate and GetAngle count
 * the other way, from +X towards +Z.
 */
class RPGolMath {
public:
    static const RPGolVec2 VEC2_X;
    static const RPGolVec2 VEC2_Y;

public:
    static void GetXZ(RPGolVec2* pOut, const RPGolVec3& rVec);

    static void SubXZ(RPGolVec2* pOut, const RPGolVec3& rFrom,
                      const RPGolVec3& rTo);
    static void SubXZ(RPGolVec2* pOut, const RPGolVec3& rFrom,
                      const RPGolVec2& rTo);
    static void SubXZ(RPGolVec2* pOut, const RPGolVec2& rFrom,
                      const RPGolVec3& rTo);

    static f32 Normalize(RPGolVec2* pVec);

    static void FromAngle(RPGolVec2* pOut, f32 rad);
    static f32 ToAngle(const RPGolVec2& rVec);

    static void NormalizeXZ(RPGolVec2* pOut, const RPGolVec3& rVec);
    static void MakeDir(const RPGolVec2& rDir, RPGolVec3* pOut, f32 rad);

    static void Rotate(const RPGolVec2& rVec, RPGolVec2* pOut, f32 rad);
    static void Rotate(RPGolVec2* pVec, f32 rad, BOOL normalize);

    static f32 GetSlope(const RPGolVec2& rDir, const RPGolVec3& rVec);
    static f32 GetAngle(const RPGolVec2& rA, const RPGolVec2& rB);
};

//! @}

#endif
