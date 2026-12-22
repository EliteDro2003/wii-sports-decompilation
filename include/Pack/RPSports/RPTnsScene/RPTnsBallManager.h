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
        f32 distPerDegree; // at 0x10, distance rolled per degree
        f32 degreePerDist; // at 0x14
    };

public:
    RPTnsBallManager();
    virtual ~RPTnsBallManager() {} // at 0x8

    void LoadResource();
    /**
     * @brief Creates the record of the balls for the replay
     */
    void CreateRecord(u16 frames, RPGrpModel* pModel);
    void Reset();
    /**
     * @brief Releases every ball
     */
    void ReleaseAll();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    /**
     * @brief Draws the shadows, before the players
     */
    void DrawShadow();
    void Draw();

    /**
     * @brief Takes a ball from the pool
     */
    RPTnsBall* CreateBall();
    /**
     * @brief Returns a ball to the pool
     */
    void ReleaseBall(RPTnsBall* pBall);
    /**
     * @brief Gets the newest active ball, or NULL
     */
    RPTnsBall* GetFirstBall() const;

private:
    /**
     * @brief Collides the active balls with each other
     */
    void CollideBalls();

public:
    int mBallNum;                    // at 0x4
    RPTnsObjPool<RPTnsBall>* mpPool; // at 0x8
    // TODO: Other units still use mRadius. Drop the union when they use mSize.
    union {
        f32 mRadius; // at 0xC
        Size mSize;  // at 0xC
    };
    RPGrpModelRecord* mpRecord;      // at 0x24, shared by every ball
};

//! @}

#endif
