#ifndef RP_SPORTS_TNS_BALL_MANAGER_H
#define RP_SPORTS_TNS_BALL_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the tennis balls
 */
class RPTnsBallManager : public RP_DEBUG_STUB_2 {
public:
    RPTnsBallManager();
    virtual ~RPTnsBallManager(); // at 0x8

    void LoadResource();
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
    int mBallNum;  // at 0x4
    void* mpPool;  // at 0x8, object pool (0x14): balls 0x4, count 0x8, active
                   // list 0xC, free list 0x10. Class not written yet
    f32 mRadius;   // at 0xC
    f32 mRadiusSq; // at 0x10
    f32 unk14;     // at 0x14
    f32 unk18;     // at 0x18, square of unk14
    f32 unk1C;     // at 0x1C
    f32 unk20;     // at 0x20
    int unk24;     // at 0x24
};

//! @}

#endif
