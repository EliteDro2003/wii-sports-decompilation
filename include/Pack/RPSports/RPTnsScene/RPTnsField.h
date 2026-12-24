#ifndef RP_SPORTS_TNS_FIELD_H
#define RP_SPORTS_TNS_FIELD_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPUtlCollisionChecker;
class RPUtlModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tennis court: the model, and the collision of the ground and the walls
 *
 * @details RPTnsObjManager has one in each game. There are two courts, the
 * stadium and the training court (see RPTnsConfig). The net is a separate
 * object, and so are the wall and the poles of the training games.
 */
class RPTnsField : public RPTnsObjBase {
public:
    RPTnsField();
    virtual ~RPTnsField(); // at 0x8

    virtual void OnReset();                              // at 0xC
    virtual void LoadResource();                         // at 0x10
    virtual void PreCalc();                              // at 0x14
    virtual void Calc();                                 // at 0x1C
    virtual void CalcModel();                            // at 0x24
    virtual void CollideBall(RPTnsBall* pBall, int isReal); // at 0x34
    virtual void CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                               const nw4r::math::VEC3* pPos, int part,
                               void* pArg, f32 radius); // at 0x38

    int GetType() const {
        return mType;
    }

    BOOL IsNearSideWall(const nw4r::math::VEC3* pPos) const;

    RPUtlCollisionChecker* GetCollision() const {
        return mpCollision;
    }

private:
    RPUtlModel* mpModel;                // at 0x8
    RPUtlCollisionChecker* mpCollision; // at 0xC
    int mType;                          // at 0x10, RPTnsConfig::EFieldType
};

//! @}

#endif
