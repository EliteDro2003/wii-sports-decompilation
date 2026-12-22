#ifndef RP_SPORTS_BOW_CAMERA_DATA_H
#define RP_SPORTS_BOW_CAMERA_DATA_H
#include <Pack/types_pack.h>

#include <cstring>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

struct CameraAnimNode {
    // total size: 0x74
    char name[0x20];             // offset 0x0, size 0x20
    u32 animType;                // offset 0x20, size 0x4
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
    f32 easeStart;               // offset 0x4C, size 0x4
    f32 easeEnd;                 // offset 0x50, size 0x4
    f32 durationFrames;          // offset 0x54, size 0x4
    f32 fov;                     // offset 0x58, size 0x4
    nw4r::math::VEC3 posOffset;  // offset 0x5C, size 0xC
    u8 flags;                    // offset 0x68, size 0x1
    f32 normalizationFactor;     // offset 0x6C, size 0x4
    u32 nextNodeIdx;             // offset 0x70, size 0x4
};

struct CameraState {
    // total size: 0x2C
    nw4r::math::VEC3 pos;     // offset 0x0, size 0xC
    nw4r::math::VEC3 target;  // offset 0xC, size 0xC
    nw4r::math::VEC3 up;      // offset 0x18, size 0xC
    f32 fov;                  // offset 0x24, size 0x4
    u32 projType;             // offset 0x28, size 0x4
};

struct CameraTimeState {
    // total size: 0xC
    f32 linearTime;    // offset 0x0, size 0x4
    f32 easedTime;     // offset 0x4, size 0x4
    u8 isPaused;       // offset 0x8, size 0x1
    u8 pad_0x9[0x3];   // offset 0x9, size 0x3
};

class RPBowCameraData : public IRPSysHostIOSocket {
public:
    // total size: 0x17D4 (new in the scene's create function)
    virtual ~RPBowCameraData();
    CameraState state;          // offset 0x4, size 0x2C
    u32 currentNodeIdx;         // offset 0x30, size 0x4
    CameraAnimNode nodes[52];   // offset 0x34, size 0x1790
    CameraTimeState timeState;  // offset 0x17C4, size 0xC
    u8 _17D0[0x4];               // offset 0x17D0, size 0x4

    void resetCameraController();
    void setCameraAnimationNode(s32 nodeIndex);
    void setupCameraNodes();
    void initCameraAnimations();
    bool isCameraAnimFinished();
    void updateCameraAnimation();
    void calculateCameraPose(CameraState* state, const CameraAnimNode* node, f32 easedProgress);
    void debugPrintCameraInfo();

    // Starts an animation from its first frame
    void startNode(s32 nodeIndex) {
        std::memset(&timeState, 0, sizeof(CameraTimeState));
        currentNodeIdx = nodeIndex;
    }
};

//! @}

#endif
