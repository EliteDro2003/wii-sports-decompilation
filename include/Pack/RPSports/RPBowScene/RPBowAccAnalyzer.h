#ifndef RP_SPORTS_BOW_ACC_ANALYZER_H
#define RP_SPORTS_BOW_ACC_ANALYZER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>

#include <nw4r/math.h>

//! @addtogroup rp_bow
//! @{

// NOTE: No official symbols exist for this class. It is named after its
// unit. The scene's create function allocates 0x14C bytes for it, and the
// functions of this unit read its fields. Its destructor and vtable sit in
// RPBowScene.

struct AccHistory;

/**
 * @brief State of one swing
 * @details RPBowCtrl reads it to pose the bowler and to throw the ball. All
 * frame counts are game frames. Angles are in radians: 0 when the remote lies
 * flat, negative in the pose before the swing, and growing in the backswing.
 */
struct RPBowSwingTrack {
    enum EPhase {
        EPhase_Idle,      // Waits until the player presses the button
        EPhase_Ready,     // Button pressed, the remote is still
        EPhase_Backswing, // The arm goes back
        EPhase_Top,       // Turning point. Nothing enters this phase.
        EPhase_Forward,   // The arm comes forward
        EPhase_Released   // Button released
    };

    enum ESide {
        ESide_A,      // The value after a reset, until isSideReady
        ESide_B,      // Never set
        ESide_Turned, // The remote was turned over at the end of the swing.
                      // The debug text of RPBowCtrl calls it a straight throw.
        ESide_None
    };

    enum EReadyLevel {
        EReadyLevel_None, // The button was pressed
        EReadyLevel_Idle, // Before the swing
        EReadyLevel_Pose  // Before the swing, held still in the right pose
    };

    enum EPeakType {
        EPeakType_None,
        EPeakType_Weak,  // Look at the search for any peak, peakState[0]
        EPeakType_Strong // Look at the search for a high peak, peakState[1]
    };

    bool isReleased;     // at 0x0
    bool isPowerReady;   // at 0x1, twist is valid
    bool isSideReady;    // at 0x2, side is valid
    bool isStarted;      // at 0x3, the button was pressed. RPBowCtrl clears it.
    int side;            // at 0x4, ESide
    bool isEarlyRelease; // at 0x8, released during the backswing
    int phase;           // at 0xC, EPhase
    int phaseFrame;      // at 0x10, frames in this phase
    f32 angle;           // at 0x14, estimated angle of the arm
    f32 releaseAngle;    // at 0x18, angle at the release
    f32 topAngle;        // at 0x1C, angle at the start of the forward swing

    // The backswing is not measured. The angle grows by swingRate each frame,
    // which itself grows with the force of the swing.
    f32 swingRate;   // at 0x20, 0 to 1
    f32 swingAccel;  // at 0x24
    f32 swingScale;  // at 0x28, falls from 1 to 0 when angle is past 90 degrees
    bool isJoltStart; // at 0x2C, a jolt began the forward swing. Not read.
    f32 field_0x30;  // at 0x30, same value as startAngle. Not read.
    int field_0x34;  // at 0x34, always 0. A release only counts while it is 0.

    int stillFrame;      // at 0x38, frames in a row without a movement
    f32 shownAngle;      // at 0x3C, angle of the bowler's arm on the screen
    f32 startAngle;      // at 0x40, angle at the start of the backswing
    f32 prevAngle;       // at 0x44, angle of the frame before
    f32 speed;           // at 0x48, highest acceleration at the release
    f32 twist;           // at 0x4C, sideways movement, relative to the speed
    int releaseFrame;    // at 0x50, frames since a release in EPhase_Forward
    bool isHeld;         // at 0x54, button state of the last update
    int peakState[2];    // at 0x58, 0: search a peak, 1: search a low, 2: done
    f32 maxAcc;          // at 0x60, highest acceleration of the backswing
    int peakType;        // at 0x64, EPeakType
    int readyLevel;      // at 0x68, EReadyLevel
    int unsteadyFrame;   // at 0x6C, frames since the remote was last steady
    u8 _70[0x14];
    f32 sideSum;         // at 0x84, parts of twist. Nothing reads these two.
    f32 sideDiffSum;     // at 0x88
    int forwardFrame;    // at 0x8C, frames since the forward swing began

    // Sideways sweep since the release, for the debug view of RPBowCtrl
    f32 areaNegative; // at 0x90
    f32 areaPositive; // at 0x94
    f32 maxNegativeX; // at 0x98
    f32 maxPositiveX; // at 0x9C

    f32 restAngle;             // at 0xA0, angle when the remote last rested
    int movingFrame;           // at 0xA4, frames since it last rested
    int releaseMovingFrame;    // at 0xA8, movingFrame at the release. Not read.
    bool isRestAngleLow;       // at 0xAC, it last rested in the right pose
    int restFrame;             // at 0xB0, like stillFrame, until the release
    nw4r::math::VEC3 slowAcc;  // at 0xB4, acceleration without fast changes
    nw4r::math::VEC3 quickAcc; // at 0xC0, 4.5 times slowAcc (see the update)
    int lowAngleFrame;         // at 0xCC, frames in the pose, held still
    nw4r::math::VEC3 lastAcc;  // at 0xD0, used in a frame without samples
};

/**
 * @brief Turns the Wii Remote acceleration of a bowling swing into a throw
 * @details RPBowScene owns the only one. RPBowCtrl feeds it the samples of
 * every frame and reads the angle, speed, twist and side from the track. The
 * members after the track are tuning values that RPBowAccAnalyzerInit sets.
 */
class RPBowAccAnalyzer : public IRPSysHostIOSocket {
public:
    /**
     * @brief Moves the swing to another phase
     * @note The frame counter is raised at the end of the same update
     */
    void SetPhase(int phase) {
        track.phase = phase;
        track.phaseFrame = -1;
    }

    void* pOwner;          // at 0x4, turns the empty debug graph on
    AccHistory* pHistory;  // at 0x8
    bool active;           // at 0xC, cleared by the resets, never set
    RPBowSwingTrack track; // at 0x10

    f32 sideWeight;         // at 0xEC, parts of twist
    f32 sideDiffWeight;     // at 0xF0
    f32 releaseSlope0;      // at 0xF4, for the spike at the release
    f32 releaseSlope1;      // at 0xF8
    int releaseExtra;       // at 0xFC
    f32 field_0x100;        // at 0x100, not read
    f32 field_0x104;        // at 0x104, not read
    int twistFramesBefore;  // at 0x108, frames of twist around the release
    int twistFramesAfter;   // at 0x10C
    int twistSampleNum;     // at 0x110, only the largest samples count
    bool checkTurned;       // at 0x114, allows ESide_Turned
    f32 field_0x118;        // at 0x118, not read
    int rumbleEndFrame;     // at 0x11C, releaseFrame at which no rumble starts
    int rumbleFrames;       // at 0x120, length of the rumble
    u8 _124[0x4];
    int areaFrames;         // at 0x128, frames of the direction check
    f32 minArea;            // at 0x12C
    int minMovingFrame;     // at 0x130, a shorter swing from the pose fails
    f32 restAngleMin;       // at 0x134, the pose for isRestAngleLow
    f32 restAngleMax;       // at 0x138
    int minRestFrame;       // at 0x13C
    f32 lowAngleMin;        // at 0x140, the pose for EReadyLevel_Pose
    f32 lowAngleMax;        // at 0x144
    int minLowAngleFrame;   // at 0x148
};

//! @}

#endif
