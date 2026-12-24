#ifndef RP_SPORTS_BOW_CAMERA_DATA_H
#define RP_SPORTS_BOW_CAMERA_DATA_H
#include <Pack/types_pack.h>

#include <cstring>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief One animation of the camera: a move between two poses
 *
 * Angles are in degrees. With a pitch and a yaw of 0 the camera looks along the
 * lane to the pins. A negative pitch looks down.
 */
struct CameraAnimNode {
    // total size: 0x74
    char name[0x20];             // offset 0x0, size 0x20
    u32 animType;                // offset 0x20, size 0x4 (0, the only type)
    f32 startPosX;               // offset 0x24, size 0x4
    f32 startPosY;               // offset 0x28, size 0x4
    f32 startPosZ;               // offset 0x2C, size 0x4
    f32 endPosX;                 // offset 0x30, size 0x4
    f32 endPosY;                 // offset 0x34, size 0x4
    f32 endPosZ;                 // offset 0x38, size 0x4
    f32 startPitch;              // offset 0x3C, size 0x4
    f32 startYaw;                // offset 0x40, size 0x4
    f32 endPitch;                // offset 0x44, size 0x4
    f32 endYaw;                  // offset 0x48, size 0x4

    // The part of the speed curve that the move uses. The curve is a squared
    // sine: it starts at 0, is fastest at 0.5 and stops at 1. The speed stays
    // the same when both values are equal.
    f32 easeStart;               // offset 0x4C, size 0x4
    f32 easeEnd;                 // offset 0x50, size 0x4

    f32 durationFrames;          // offset 0x54, size 0x4
    f32 fov;                     // offset 0x58, size 0x4 (vertical, degrees)
    nw4r::math::VEC3 posOffset;  // offset 0x5C, size 0xC (0 in every node)
    u8 isStill;                  // offset 0x68, size 0x1 (stay at the start)
    f32 normalizationFactor;     // offset 0x6C, size 0x4 (scales the summed
                                 // speed so that the move reaches the end)
    u32 nextNodeIdx;             // offset 0x70, size 0x4 (starts when this one
                                 // ends, 0: stay at the end)
};

/**
 * @brief The pose of the camera, for RPGrpCamera
 */
struct CameraState {
    // total size: 0x2C
    nw4r::math::VEC3 pos;     // offset 0x0, size 0xC
    nw4r::math::VEC3 target;  // offset 0xC, size 0xC
    nw4r::math::VEC3 up;      // offset 0x18, size 0xC
    f32 fov;                  // offset 0x24, size 0x4
    u32 projType;             // offset 0x28, size 0x4 (an ECameraType)
};

/**
 * @brief How far the current animation is
 */
struct CameraTimeState {
    // total size: 0xC
    f32 linearTime;    // offset 0x0, size 0x4 (0 to 1)
    f32 easedTime;     // offset 0x4, size 0x4 (sum of the speed curve, before
                       // CameraAnimNode::normalizationFactor)
    u8 isPaused;       // offset 0x8, size 0x1 (nothing sets it)
    u8 pad_0x9[0x3];   // offset 0x9, size 0x3
};

/**
 * @brief The camera animations of the Bowling scene
 *
 * RPBowScene owns it and fills the table at the start. RPBowCamera plays the
 * animations for the demos, the stage views and the Power Throws replays.
 * RPBowSequenceEditor plays them too.
 *
 * One animation of the table runs at a time. updateCameraAnimation() steps it
 * and leaves the pose in state.
 */
class RPBowCameraData : public IRPSysHostIOSocket {
public:
    // total size: 0x17D4

    static const int STAGE_NUM = 10; // Power Throws stages

    /**
     * @brief The animations, named after their debug names
     */
    enum ENode {
        ENode_Idle,

        // Start of a normal game: one of the three
        ENode_Opening1,
        ENode_Opening2,
        ENode_Opening3,

        ENode_ThrowStart, //!< Behind the scores of the players

        // Picking Up Spares: the pins. Later stages come in from the side.
        ENode_TrialStageInfo,
        ENode_TrialNextStageInfo, //!< Goes on with ENode_TrialStageInfo

        // Spin Control: the lane. Later stages come in from the side.
        ENode_GateStageInfo,
        ENode_GateNextStageInfo, //!< Goes on with ENode_GateStageInfo

        // End of a normal game: the three repeat
        ENode_Result,
        ENode_Result1,
        ENode_Result2,

        // Power Throws, one node per stage: the pins, and the three replays
        ENode_100PinStageInfo,
        ENode_100PinReplay1 = ENode_100PinStageInfo + STAGE_NUM,
        ENode_100PinReplay2 = ENode_100PinReplay1 + STAGE_NUM,
        ENode_100PinReplay3 = ENode_100PinReplay2 + STAGE_NUM,

        ENode_Max = ENode_100PinReplay3 + STAGE_NUM
    };

    CameraState state;          // offset 0x4, size 0x2C
    u32 currentNodeIdx;         // offset 0x30, size 0x4 (ENode)
    CameraAnimNode nodes[ENode_Max]; // offset 0x34, size 0x1790 (see ENode)
    CameraTimeState timeState;  // offset 0x17C4, size 0xC
    u8 _17D0[0x4];               // offset 0x17D0, size 0x4

    void resetCameraController();
    void setCameraAnimationNode(s32 nodeIndex);
    void setupCameraNodes();
    void initCameraAnimations();
    bool isCameraAnimFinished();
    void updateCameraAnimation();
    void calculateCameraPose(CameraState* pState, const CameraAnimNode* pNode,
                             f32 progress);
    void debugPrintCameraInfo();

    //! Starts an animation from its first frame
    void startNode(s32 nodeIndex) {
        std::memset(&timeState, 0, sizeof(CameraTimeState));
        currentNodeIdx = nodeIndex;
    }
};

//! @}

#endif
