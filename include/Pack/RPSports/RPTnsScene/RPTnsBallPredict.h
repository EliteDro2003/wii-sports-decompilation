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
 *
 * @details Every RPTnsBall has one, and RPTnsPlayer calculates it after a hit.
 * The receivers use the part between mpStart and mpEnd, where the ball is in
 * reach, to find out where to go. With the training wall, the receiver is the
 * player who hit the ball.
 */
class RPTnsBallPredict : public RP_DEBUG_STUB_2 {
public:
    //! 5 seconds, with four steps per frame
    enum { cPointNum = 1200 };

    /**
     * @brief Position of the ball after a number of steps
     */
    struct Point {
        nw4r::math::VEC3 pos; // at 0x0
        int step;             // at 0xC, from the start of the path
    };

public:
    RPTnsBallPredict();
    virtual ~RPTnsBallPredict(); // at 0x8

    void Reset();
    void Calc(RPTnsBall* pBall, BOOL isFarEnd);
    void GetPoint(f32 t, nw4r::math::VEC3* pPos, f32* pStep);

public:
    Point mPoints[cPointNum]; // at 0x4
    Point* mpPoint;           // at 0x4B04, next point to write
    Point* mpStart;           // at 0x4B08, first point in reach
    Point* mpEnd;             // at 0x4B0C, last point in reach
};

//! @}

#endif
