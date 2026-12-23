#ifndef RP_SPORTS_GOL_TARGET_H
#define RP_SPORTS_GOL_TARGET_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Target of the target practice
 */
class RPGolTarget : public RPGolDebugObject {
public:
    enum EType {
        EType_A, //!< On the ground
        EType_B, //!< The others float on water
        EType_C,
        EType_D,

        EType_Max
    };

public:
    RPGolTarget();
    virtual ~RPGolTarget() {} // at 0x8

    /**
     * @brief Creates the models
     *
     * @param pPlacement Placement in the course data
     * @param unused Unused
     * @param type Target type
     */
    void Create(const RPGolModel::Placement* pPlacement, int unused, int type);
    /**
     * @brief Draws the models
     *
     * @param mainOnly Whether to leave out the models of the second scene
     */
    void CalcModel(BOOL mainOnly);
    void Calc();

    const RPGolVec3& GetPos() const;

    /**
     * @brief Tests a ball against the target
     *
     * @param rPos Ball position
     * @param radius Ball radius
     * @param[out] pNormal Direction out of the target
     * @param[out] pDepth Depth of the hit
     * @param[out] pScore Points
     * @param[out] pLocalPos Position in the space of the target (only written
     * for floating targets)
     */
    BOOL TestHit(const RPGolVec3& rPos, f32 radius, RPGolVec3* pNormal,
                 f32* pDepth, int* pScore, RPGolVec3* pLocalPos);

    /**
     * @brief Converts a position in the space of the target to world space
     */
    void GetWorldPos(const RPGolVec3& rLocalPos, RPGolVec3* pPos);

    int GetType() const {
        return mType;
    }
    const nw4r::math::MTX34& GetMtx() const {
        return mMtx;
    }
    RPGolModel* GetModel() const {
        return mpModel;
    }

private:
    RPGolModel* mpModel;       // at 0x4
    RPGolModel* mpWater;       // at 0x8
    RPGolModel* mpWave;        // at 0xC
    RPGolModel* mpSubModel;    // at 0x10, for the second scene
    RPGolModel* mpSubWave;     // at 0x14, for the second scene
    int mType;                 // at 0x18
    RPGrpHandle mHandle;       // at 0x1C
    nw4r::math::MTX34 mMtx;    // at 0x20, movement on the water
};

//! @}

#endif
