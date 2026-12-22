#ifndef RP_SPORTS_TNS_BALL_PREDICT_H
#define RP_SPORTS_TNS_BALL_PREDICT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Predicted path of a ball
 */
class RPTnsBallPredict : public RP_DEBUG_STUB_2 {
public:
    enum { cPointNum = 1200 };

    struct Point {
        nw4r::math::VEC3 pos; // at 0x0
        int step;             // at 0xC
    };

public:
    RPTnsBallPredict();
    virtual ~RPTnsBallPredict(); // at 0x8

    void Reset();

    /**
     * @brief Finds the path of a ball
     *
     * @param pBall Ball, which does not move
     * @param isFarEnd Whether the path is for the far end of the court
     */
    void Calc(RPTnsBall* pBall, BOOL isFarEnd);

    /**
     * @brief Gets a point on the part of the path where a player can hit
     *
     * @param t Ratio (0-1)
     * @param[out] pPos Position
     * @param[out] pStep Number of steps until the ball is there
     */
    void GetPoint(f32 t, nw4r::math::VEC3* pPos, f32* pStep);

public:
    Point mPoints[cPointNum]; // at 0x4
    Point* mpPoint;           // at 0x4B04, next point to write
    Point* mpStart;           // at 0x4B08, first point in reach
    Point* mpEnd;             // at 0x4B0C, last point in reach
};

//! @}

#endif
