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
 */
struct RPBowSwingTrack {
    enum EPhase {
        EPhase_Idle,     // The remote has to be held still
        EPhase_Ready,    // Held still, with the button pressed
        EPhase_Backswing,
        EPhase_Top,
        EPhase_Forward,
        EPhase_Released
    };

    enum ESide {
        ESide_A,
        ESide_B,
        ESide_Turned, // The remote was turned over at the end of the swing
        ESide_None
    };

    bool isReleased;           // at 0x0
    bool isPowerReady;         // at 0x1
    bool isSideReady;          // at 0x2
    bool isStarted;            // at 0x3
    int side;                  // at 0x4
    bool isEarlyRelease;       // at 0x8
    int phase;                 // at 0xC
    int phaseFrame;            // at 0x10
    f32 angle;                 // at 0x14
    f32 releaseAngle;          // at 0x18
    f32 topAngle;              // at 0x1C
    f32 swingRate;             // at 0x20
    f32 swingAccel;            // at 0x24
    f32 swingScale;            // at 0x28
    bool isStillTop;           // at 0x2C
    f32 field_0x30;            // at 0x30
    int field_0x34;            // at 0x34
    int stillFrame;            // at 0x38
    f32 shownAngle;            // at 0x3C
    f32 startAngle;            // at 0x40
    f32 prevAngle;             // at 0x44
    f32 speed;                 // at 0x48
    f32 twist;                 // at 0x4C
    int releaseFrame;          // at 0x50
    bool isHeld;               // at 0x54
    int peakState[2];          // at 0x58
    f32 maxAcc;                // at 0x60
    int peakType;              // at 0x64
    int readyLevel;            // at 0x68
    int unsteadyFrame;         // at 0x6C
    u8 _70[0x14];
    f32 sideSum;               // at 0x84
    f32 sideDiffSum;           // at 0x88
    int forwardFrame;          // at 0x8C
    f32 areaNegative;          // at 0x90
    f32 areaPositive;          // at 0x94
    f32 maxNegativeX;          // at 0x98
    f32 maxPositiveX;          // at 0x9C
    f32 restAngle;             // at 0xA0
    int movingFrame;           // at 0xA4
    int releaseMovingFrame;    // at 0xA8
    bool isRestAngleLow;       // at 0xAC
    int restFrame;             // at 0xB0
    nw4r::math::VEC3 slowAcc;  // at 0xB4
    nw4r::math::VEC3 quickAcc; // at 0xC0
    int lowAngleFrame;         // at 0xCC
    nw4r::math::VEC3 lastAcc;  // at 0xD0
};

/**
 * @brief Analyzes the Wii Remote acceleration of a bowling swing
 */
class RPBowAccAnalyzer : public IRPSysHostIOSocket {
public:
    virtual ~RPBowAccAnalyzer();

    /**
     * @brief Moves the swing to another phase
     * @note The frame counter is raised at the end of the same update
     */
    void SetPhase(int phase) {
        track.phase = phase;
        track.phaseFrame = -1;
    }

    void* pOwner;         // at 0x4
    AccHistory* pHistory; // at 0x8
    bool active;          // at 0xC
    RPBowSwingTrack track; // at 0x10

    f32 sideWeight;        // at 0xEC
    f32 sideDiffWeight;    // at 0xF0
    f32 releaseSlope0;     // at 0xF4
    f32 releaseSlope1;     // at 0xF8
    int releaseExtra;      // at 0xFC
    f32 field_0x100;       // at 0x100
    f32 field_0x104;       // at 0x104
    int twistFramesBefore; // at 0x108
    int twistFramesAfter;  // at 0x10C
    int twistSampleNum;    // at 0x110
    bool checkTurned;      // at 0x114
    f32 field_0x118;       // at 0x118
    int endFrame;          // at 0x11C
    int result;            // at 0x120
    u8 _124[0x4];
    int areaFrames;        // at 0x128
    f32 minArea;           // at 0x12C
    int minMovingFrame;    // at 0x130
    f32 restAngleMin;      // at 0x134
    f32 restAngleMax;      // at 0x138
    int minRestFrame;      // at 0x13C
    f32 lowAngleMin;       // at 0x140
    f32 lowAngleMax;       // at 0x144
    int minLowAngleFrame;  // at 0x148
};

//! @}

#endif
