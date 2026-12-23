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
 */
class RPGolUtlMtx {
public:
    static const RPGolDir IDENTITY;

public:
    /**
     * @brief Converts a quaternion to an orientation
     */
    static void FromQuat(RPGolDir* pOut, const nw4r::math::QUAT& rQuat);
    /**
     * @brief Converts an orientation to a quaternion
     */
    static void ToQuat(const RPGolDir& rDir, nw4r::math::QUAT* pOut);
    /**
     * @brief Applies a rotation in the local space of an orientation (dir *
     * mtx)
     */
    static void Rotate(RPGolDir* pDir, const nw4r::math::MTX34& rMtx);
    /**
     * @brief Makes the matrix that turns world space into the space of an
     * orientation at a position
     */
    static void MakeInvMtx(RPGolDir& rDir, const RPGolVec3& rPos,
                           nw4r::math::MTX34* pOut);

    /**
     * @brief Makes an orientation that keeps its up vector and faces a
     * direction as closely as it can
     */
    static void FromUpDir(RPGolDir* pOut, const RPGolVec3& rUp,
                          const RPGolVec3& rDir);
    /**
     * @brief Makes an orientation that faces a direction and keeps close to an
     * up vector
     */
    static void FromDirUp(RPGolDir* pOut, const RPGolVec3& rDir,
                          const RPGolVec3& rUp);

    /**
     * @brief Makes a rotation around the Y axis
     *
     * @param rad Angle, in radians
     */
    static void FromRotY(RPGolDir* pOut, f32 rad);
    /**
     * @brief Makes a rotation around the X axis
     *
     * @param rad Angle, in radians
     */
    static void FromRotX(RPGolDir* pOut, f32 rad);

    /**
     * @brief Makes an orientation that faces a direction on the ground, raised
     * by an angle
     *
     * @param rad Angle, in radians
     */
    static void FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir, f32 rad);
    /**
     * @brief Makes an orientation that faces a direction
     */
    static void FromDir(RPGolDir* pOut, const RPGolVec3& rDir);
    /**
     * @brief Makes an upright orientation that faces a direction on the ground
     */
    static void FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir);

    /**
     * @brief Multiplies an orientation by the transpose of another one
     */
    static void MultTranspose(RPGolDir* pOut, const RPGolDir& rA,
                              const RPGolDir& rB);
    /**
     * @brief Makes the axes unit length and normal to each other again
     */
    static void Normalize(RPGolDir* pDir);
    /**
     * @brief Makes the X and Y axes from the Z axis
     */
    static void MakeFromZ(RPGolDir* pDir);
};

//! @}

#endif
