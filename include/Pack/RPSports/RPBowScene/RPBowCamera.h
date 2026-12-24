#ifndef RP_SPORTS_BOW_CAMERA_H
#define RP_SPORTS_BOW_CAMERA_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

class RPBowCameraData;

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for the types and functions of this unit.
// Names are guesses.

/**
 * @brief The projection of the scene's 3D screen
 * @details The start of EGG::Frustum. RPBowScene casts its screen to this.
 */
struct CameraProjection {
    int projType;    // at 0x0
    int canvasMode;  // at 0x4
    float resWidth;  // at 0x8
    float resHeight; // at 0xC
    float fov;       // at 0x10, vertical, in degrees
    float tanFov;    // at 0x14, tangent of half the field of view
    float nearZ;     // at 0x18, distance of the near plane
};

/**
 * @brief The changing values of the camera, cleared before every game
 * @details The game modes write the aim, the ball and the bowler. The rest is
 * the camera's own. The foul line is at z = 0, the pins are at about -183 and
 * beyond, and the players wait on the side with a positive z.
 */
struct CameraTransformSub {
    nw4r::math::VEC3 playerPos; // at 0x0, position of the bowler
    nw4r::math::VEC3 ballPos;   // at 0xC, position of the ball
    float thrown;               // at 0x18, 1.0 once the ball rolls, else 0.0
    float aimPosition;          // at 0x1C, sideways position of the bowler
    float aimRotation;          // at 0x20, direction of the throw, in radians
    // Index into CameraParams::stageFollowFov, or -1 for followFov
    int followFovStage;         // at 0x24
    float offsetX;              // at 0x28, x of the lane in use
    bool isZoomed;              // at 0x2C, the player looks at the pins

    int swingFrame;                  // at 0x30, frames since the swing began
    int rollFrame;                   // at 0x34, frames since the throw
    float throwFade;                 // at 0x38, goes from 0 to 1 after a throw
    int failFrame;                   // at 0x3C, frames since a failed throw
    nw4r::math::VEC3 smoothBallPos;  // at 0x40, ballPos, with a delay
    nw4r::math::VEC3 smoothPacedPos; // at 0x4C, pacedBallPos, with a delay
    // ballPos, but its z keeps growing behind the bowler if the ball stops
    nw4r::math::VEC3 pacedBallPos;   // at 0x58
    nw4r::math::VEC3 failTarget;     // at 0x64, last target after a failure
    nw4r::math::VEC3 playPos;        // at 0x70, last pose before a failure
    nw4r::math::VEC3 playTarget;     // at 0x7C
    float followDistance;            // at 0x88, how far the view followed
    float followSpeed;               // at 0x8C, its last step

    int zoomInFrame;                 // at 0x90, frames since the zoom went on
    int zoomOutFrame;                // at 0x94, frames since it went off
    float zoomAlpha;                 // at 0x98, opacity during the zoom
    nw4r::math::VEC3 lastPosMove;    // at 0x9C, last change of the position
    nw4r::math::VEC3 lastTargetMove; // at 0xA8, last change of the target
    float lastFovMove;               // at 0xB4, last change of the fov
    int shakeFrame;                  // at 0xB8, 0 while there is no shake
    u8 pad_0xBC[0x4];
    // The Spin Control replay sets these two. Nothing reads the first one.
    float unk_0xC0;                  // at 0xC0, z of the ball plus unk_0xD4
    u8 pad_0xC4[0x10];
    float unk_0xD4;                  // at 0xD4
    // Off while the view shows the players and the audience behind the lane
    bool isFacingPins;               // at 0xD8
};

/**
 * @brief The tuning values of the camera
 * @details initCameraTransformConstants() sets them, nothing changes them.
 * Angles are in radians, fields of view in degrees.
 */
struct CameraParams {
    // The zoomed view of the pins
    float zoomTargetY;  // at 0x0
    float zoomDistance; // at 0x4
    float zoomPitch;    // at 0x8
    float zoomFov;      // at 0xC

    // The normal view behind the bowler
    float playTargetZ;  // at 0x10, also used while zoomed
    float aimTargetY;   // at 0x14
    float aimPitch;     // at 0x18
    float aimDistance;  // at 0x1C
    float playPosY;     // at 0x20, added to the height
    float playOffsetX;  // at 0x24, added to the sideways position

    // The view during the throw
    float swingApproach;      // at 0x28, how far the swing moves it forward
    float rollApproach;       // at 0x2C, how far the rolling ball moves it
    float aimFov;             // at 0x30, of the normal view
    float followFov;          // at 0x34, the followFov curve blends to it
    float playerAlpha;        // at 0x38, opacity of the bowler before a throw
    float ballAlpha;          // at 0x3C, opacity of the ball before a throw
    float throwFadeStep;      // at 0x40, per frame
    float failRise;           // at 0x44, scale of the move after a failure
    float failBack;           // at 0x48
    float failMaxBallZ;       // at 0x4C, see RPBowCameraCalcPlay
    float followDamping;      // at 0x50, per frame
    float stageFollowFov[10]; // at 0x54, followFov of the Power Throws stages

    // The replay of Spin Control
    float fovStart;  // at 0x7C, for a curve value of 0
    float unk_0x2D8; // at 0x80, not read
    float unk_0x2DC; // at 0x84, not read
    float unk_0x2E0; // at 0x88, not read
    float unk_0x2E4; // at 0x8C, not read
    float unk_0x2E8; // at 0x90, not read
    float targetY;   // at 0x94
    float unk_0x2F0; // at 0x98, not read
    float unk_0x2F4; // at 0x9C, not read
    float posY;      // at 0xA0
    float unk_0x2FC; // at 0xA4, not read
    float fovEnd;    // at 0xA8, for a curve value of 1
    float posZ;      // at 0xAC

    float coastDamping;     // at 0xB0, per frame
    float shakeSpeed;       // at 0xB4, points of the curve per frame
    float shakeScale;       // at 0xB8
    int shakeDelay;         // at 0xBC, frames before the shake starts
    float replayShakeScale; // at 0xC0, on top of shakeScale
    float smoothRate;       // at 0xC4, part of the way per frame
    float pinViewMaxZ;      // at 0xC8, see CameraTransformSub::isFacingPins
    float pivotRate;        // at 0xCC, 0: the start of the lane, 1: the bowler
};

/**
 * @brief What the camera shows
 */
enum BowlingCameraStates {
    //! The camera stays as it is
    BOWLING_CAMERA_STATE_NULL = -1,

    //! Demo at the start of a normal game
    BOWLING_CAMERA_STATE_NORMAL_INITIAL_DEMO = 0,
    //! Scores of the players
    BOWLING_CAMERA_STATE_NORMAL_PLAYER_SCORES = 1,
    //! Record of the player, at the start of a training game
    BOWLING_CAMERA_STATE_TRAINING_RECORD = 2,

    //! The player aims
    BOWLING_CAMERA_STATE_ADJUSTING_SHOT = 3,
    //! The swing and the rolling ball
    BOWLING_CAMERA_STATE_THROWING = 4,
    //! "Failed to bowl properly" message
    BOWLING_CAMERA_STATE_FAILED_TO_BOWL_ERROR = 5,
    //! The camera slows down to a stop (Power Throws, instead of a replay)
    BOWLING_CAMERA_STATE_COASTING = 6,

    //! The next lane of Spin Control and Picking Up Spares
    BOWLING_CAMERA_STATE_LANE_TRANSITION = 7,
    //! The number of pins of a Power Throws stage
    BOWLING_CAMERA_STATE_POWER_THROWS_PIN_TRANSITION = 8,
    //! Demo at the end of a normal game
    BOWLING_CAMERA_STATE_NORMAL_FINAL_DEMO = 9,

    //! First replay of a normal game
    BOWLING_CAMERA_STATE_NORMAL_REPLAY = 10,
    //! Second and third replay, only when no pin is left
    BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_1 = 11,
    BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_2 = 12,

    //! Last or only replay of Power Throws
    BOWLING_CAMERA_STATE_POWER_THROWS_REPLAY = 13,
    //! The two replays before it, only when no pin is left
    BOWLING_CAMERA_STATE_POWER_THROWS_STRIKE_REPLAY_1 = 14,
    BOWLING_CAMERA_STATE_POWER_THROWS_STRIKE_REPLAY_2 = 15,

    BOWLING_CAMERA_STATE_SPIN_CONTROL_REPLAY = 16,
    BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY = 17
};

/**
 * @brief The camera of the Bowling scene
 * @details RPBowScene owns it. The game modes set the state, with the counter
 * at -1, and call RPBowCameraUpdate every frame. The demos, the stage views
 * and the Power Throws replays play an animation of RPBowCameraData. While the
 * player bowls, the camera is placed from the aim, the ball and the curves of
 * the Bowling Excel file.
 */
class RPBowCamera : public RPGrpCamera {
public:
    CameraProjection* projection;      // at 0x178
    CameraTransformSub ctSub;          // at 0x17C
    CameraParams params;               // at 0x258
    BowlingCameraStates state;         // at 0x328
    int counter;                       // at 0x32C, frames in this state
    RPBowCameraData* cameraController; // at 0x330
    bool animFinished;                 // at 0x334
    u8 pad_0x335[0x3];
    int powerThrowStage;               // at 0x338
    int trainingLaneIndex;             // at 0x33C
    bool isSpinControl;                // at 0x340, else Picking Up Spares
    u8 pad_0x341[0x3];
    int initialDemoType;               // at 0x344, 0 to 2
    // After a failed throw: turn around and follow the ball behind the bowler
    bool followBallBehind;             // at 0x348

    void initCameraTransformConstants(CameraProjection* proj,
                                      RPBowCameraData* ctrl);
    void resetCameraTransform();
    void applyCameraAnimation();
    nw4r::math::VEC3 calcShake();
    float GetPlayerAlpha();
    float GetBallAlpha();
};

//! @}

#endif
