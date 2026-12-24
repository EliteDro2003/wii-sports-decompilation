#ifndef RP_SPORTS_BOW_CHALLENGE_DATA_MANAGER_H
#define RP_SPORTS_BOW_CHALLENGE_DATA_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief A pin of a stage, as the data file has it
 *
 * The pin stands when both values are at least -1000. They are likely its
 * position on the lane, but the game does not use them for that.
 */
struct PinDef {
    // total size: 0x8
    f32 unk_00;  // offset 0x0, size 0x4
    f32 unk_04;  // offset 0x4, size 0x4
};

/**
 * @brief An obstacle of a stage, as the data file has it
 */
struct ObstacleDef {
    // total size: 0x10
    f32 scale;    // offset 0x0, size 0x4 (half of the width, 0 when not used)
    f32 unk_04;   // offset 0x4, size 0x4 (not read)
    f32 offsetX;  // offset 0x8, size 0x4 (from the middle of the lane)
    f32 offsetZ;  // offset 0xC, size 0x4 (distance from the foul line)
};

/**
 * @brief The obstacles and the pins of one stage
 */
struct ObstacleSet {
    // total size: 0x150
    static const int OBSTACLE_NUM = 16;
    static const int PIN_NUM = 10;

    ObstacleDef obstacles[OBSTACLE_NUM];  // offset 0x0, size 0x100
    PinDef pins[PIN_NUM];                 // offset 0x100, size 0x50
};

/**
 * @brief One triangle of an obstacle's box, in the scene
 */
struct CollisionTriangleState {
    // total size: 0x58
    nw4r::math::VEC3 vec[3];    // offset 0x0, size 0x24 (the corners)

    // The normal of the face, then of the edges 0-1, 1-2 and 2-0. The normals
    // of the edges lie in the plane of the triangle and point outward.
    nw4r::math::VEC3 cross[4];  // offset 0x24, size 0x30

    f32 edgeBias;             // offset 0x54, size 0x4 (distance from corner 0
                              // to the edge 1-2)
};

/**
 * @brief An obstacle on a lane: a wall that the ball can push
 */
struct ObstacleInstance {
    // total size: 0x524
    u8 active;                             // offset 0x0, size 0x1
    u8 pad0[0x3];                          // offset 0x1, size 0x3
    CollisionTriangleState triangles[12];  // offset 0x4, size 0x420
    PhysicsBody body;                      // offset 0x424, size 0xFC
    f32 baseScale;                         // offset 0x520, size 0x4 (half of
                                           // the width)
};

/**
 * @brief The stages of Spin Control or Picking Up Spares: obstacles and pins
 *
 * RPBowScene owns one for each of the two modes and gives it the data file:
 * GateChallengeData.bin or TrialData.bin. RPBowSequenceChallenge sets up the
 * obstacles of a stage, and RPBowLaneChallenge collides the ball with them.
 *
 * There are three groups of obstacles: the current lane, the lane of the stage
 * before and the lane of the next stage. This class sets up the first group.
 * RPBowSequenceChallenge copies the other two from its own records.
 */
class RPBowChallengeDataManager {
public:
    // total size: 0x14
    static const int OBSTACLE_MAX = ObstacleSet::OBSTACLE_NUM * 3;

    ObstacleInstance* obstacles;       // offset 0x0, size 0x4
    ObstacleInstance* savedObstacles;  // offset 0x4, size 0x4 (for the replay)
    void* pFile;                       // offset 0x8, size 0x4
    void* unkPtr_0xC;                  // offset 0xC, size 0x4 (another part of
                                       // the file, not read)
    ObstacleSet* stages;               // offset 0x10, size 0x4 (in the file)

    u32 isBallNearObstacle(u32 stage, nw4r::math::VEC3* pBall);
    u32 hasBallPassedObstacles(u32 stage, nw4r::math::VEC3* pBall);
    void resetLaneObstacles(u32 stage, u32 isRightHand, f32 laneX);
    void updateObstacleCollisionBounds();
};

//! @}

#endif
