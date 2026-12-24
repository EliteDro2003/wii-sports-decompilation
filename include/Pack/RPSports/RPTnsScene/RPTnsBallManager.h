#ifndef RP_SPORTS_TNS_BALL_MANAGER_H
#define RP_SPORTS_TNS_BALL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpModel;
class RPGrpModelRecord;
class RPTnsBall;
template <typename T> class RPTnsObjPool;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the tennis balls
 *
 * @details It creates every ball at the start and hands them out from a pool.
 * PreCalc, SubCalc, Calc and Draw run for the balls in use. The models and the
 * shadows are handled for every ball: in a replay, the record decides which
 * ones are visible.
 */
class RPTnsBallManager : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Size of every ball, with the values that are derived from it
     */
    struct Size {
        f32 radius;        // at 0x0
        f32 radiusSq;      // at 0x4
        f32 diameter;      // at 0x8
        f32 diameterSq;    // at 0xC
        f32 distPerDegree; // at 0x10, distance rolled per degree, never read
        f32 degreePerDist; // at 0x14, never read
    };

public:
    RPTnsBallManager();
    virtual ~RPTnsBallManager() {} // at 0x8

    void LoadResource();
    void CreateRecord(u16 frames, RPGrpModel* pModel);
    void Reset();
    void ReleaseAll();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    void DrawShadow();
    void Draw();

    RPTnsBall* CreateBall();
    void ReleaseBall(RPTnsBall* pBall);
    RPTnsBall* GetFirstBall() const;

private:
    void CollideBalls();

public:
    int mBallNum;                    // at 0x4, balls in the pool
    RPTnsObjPool<RPTnsBall>* mpPool; // at 0x8
    Size mSize;                      // at 0xC
    RPGrpModelRecord* mpRecord;      // at 0x24, shared by every ball
};

//! @}

#endif
