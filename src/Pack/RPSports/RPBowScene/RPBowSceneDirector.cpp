#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: fn_8034C230 (per-frame camera and pin update) is not decompiled.
// TODO: The destructor (fn_8034C8F8) and its thunk (fn_8034C954) destroy an
// IRPSysHostIOSocket at offset 0x4, so this class has another base at 0x0.
// The header does not model that yet.

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, f32 rate);
extern "C" void fn_803165D8(RPBowSceneObjectManager* pMgr);
extern "C" void fn_80316B08(RPBowSceneObjectManager* pMgr, int arg, u8 value);
extern "C" void fn_80316C04(RPBowSceneObjectManager* pMgr, int arg);
extern "C" void fn_8031FDC4(RPBowLaneDataHolder* pData, int a, int b);

/**
 * @brief Stores the scene's subsystems
 */
void RPBowSceneDirector::fn_8034C8D4(RPBowSceneObjectManager* objectManager,
                                     RPBowCameraController* camController,
                                     RPBowCameraTransform* cameraTransform,
                                     CameraProjection* cameraProjection,
                                     RPBowLaneDataHolder* laneData,
                                     LaneContext* laneContext) {
    this->objectManager = objectManager;
    this->cameraController = camController;
    this->cameraTransform = cameraTransform;
    this->cameraProjection = cameraProjection;
    this->laneData = laneData;
    this->laneContext = laneContext;
    this->frame = 1;
}

/**
 * @brief Sets up a new rack of pins
 *
 * @param frame Rack size index: the rack has frame + 3 rows
 */
void RPBowSceneDirector::fn_8034C6B0(int, int, u8* param3, int, int frame) {
    if (frame < 0) {
        frame = 9;
    }
    if (frame >= 10) {
        frame = 9;
    }

    fn_8031FDC4(laneData, 0, 1);
    fn_80316B08(objectManager, 0, *param3);
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(laneData) + 0x8) = 0;

    PinStatus status;
    status.pinBits[3] = -1;
    status.pinBits[2] = -1;
    status.pinBits[1] = -1;
    status.pinBits[0] = -1;
    status.pinCount = 10;

    int pinCount = 0;
    for (int row = 1; row <= frame + 3; row++) {
        pinCount += row;
    }

    status.pinCount = pinCount;
    status.pinBits[3] = -1;
    status.pinBits[2] = -1;
    status.pinBits[1] = -1;
    status.pinBits[0] = -1;

    static_cast<LaneContextExt*>(laneContext)->field_0x294C = frame + 3;
    laneContext->fn_80327330(&status);
    laneContext->ResetPinSetterState(0);
    fn_80316C04(objectManager, 1);
}

void RPBowSceneDirector::fn_8034C6AC() {}

/**
 * @brief Runs debug actions for the scene
 */
void RPBowSceneDirector::fn_8034C1AC(u32 state, int p3) {
    if (p3 == 2) {
        fn_8031641C(objectManager, 1.0f);
    }

    if (state == 1 && p3 == 3) {
        fn_803165D8(objectManager);
    }

    if (state == 3 && p3 == 3) {
        cameraController->DebugPrintCameraInfo();
    }
}
