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
 * @brief Target of the training game and the fitness test "Target Practice"
 * @details RPGolFieldManager creates one for each target in the map data, only
 * in these two games.
 *
 * A target is a flat disk with up to four rings. A hit on the top gives the
 * points of the ring. A hit on the side gives none. Type A lies on the ground.
 * The others float: an animation moves them, and with them the space for the
 * hit test. Each target has extra models for the map.
 */
class RPGolTarget : public RPGolDebugObject {
public:
    //! Type, also the letter in the names of the models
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

    void Create(RPGolModel::Placement* pPlacement, int unused, int type);
    void CalcModel(BOOL isMapHidden);
    void Calc();

    const RPGolVec3& GetPos() const;

    BOOL TestHit(const RPGolVec3& rPos, f32 radius, RPGolVec3* pNormal,
                 f32* pDepth, int* pScore, RPGolVec3* pLocalPos);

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
    RPGolModel* mpModel;    // at 0x4
    RPGolModel* mpWater;    // at 0x8, NULL for type A
    RPGolModel* mpWave;     // at 0xC, NULL for type A
    RPGolModel* mpMapModel; // at 0x10, on the map
    RPGolModel* mpMapWave;  // at 0x14, on the map, NULL for type A
    int mType;              // at 0x18, see EType
    RPGrpHandle mHandle;    // at 0x1C
    nw4r::math::MTX34 mMtx; // at 0x20, movement, not set for type A
};

//! @}

#endif
