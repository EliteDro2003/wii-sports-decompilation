#include <Pack/RPSports/RPBowScene/bowling.h>

#include <egg/gfxe/eggFrustum.h>

// Tuning data whose float at 0x14 sets the alley bumper position
extern "C" BowlingPhysicsData lbl_804BCE80;

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, f32 rate);
extern "C" void fn_80316B08(RPBowSceneObjectManager* pMgr, int arg, u8 value);
extern "C" void fn_8031FDC4(RPBowLaneDataHolder* pData, int alternate, u8 flag);
extern "C" void fn_8031663C(RPBowSceneObjectManager* pMgr, CameraProjection* pProj,
                            RPBowCameraTransform* pCam);
extern "C" void fn_8033A558(LaneContext* pLane);

namespace {

// The lane data holder's virtual at 0x10
class RPBowLaneDataView {
public:
    virtual ~RPBowLaneDataView();  // at 0x8
    virtual void VF_0x0C();        // at 0xC
    virtual void VF_0x10(int arg); // at 0x10
};

// Fills a matrix from twelve values (arguments are evaluated last to first)
inline void SetPinMtx(nw4r::math::MTX34& m, f32 _00, f32 _01, f32 _02, f32 _03,
                      f32 _10, f32 _11, f32 _12, f32 _13, f32 _20, f32 _21,
                      f32 _22, f32 _23) {
    m._00 = _00;
    m._01 = _01;
    m._02 = _02;
    m._03 = _03;
    m._10 = _10;
    m._11 = _11;
    m._12 = _12;
    m._13 = _13;
    m._20 = _20;
    m._21 = _21;
    m._22 = _22;
    m._23 = _23;
}

} // namespace

RPBowSceneDirector::~RPBowSceneDirector() {}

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
    objectManager->SetAlternateMode(1);
}

void RPBowSceneDirector::fn_8034C6AC() {}

/**
 * @brief Per-frame update: moves the camera along its animation, sets the
 * alley mode from the rack size, and places the Power Throws pins
 *
 * TODO: Near-miss. The original keeps the pin array offset in r30 and the
 * matrix pointer in r31; here they are swapped. Moving the declarations
 * and using accessor helpers did not change it.
 */
int RPBowSceneDirector::fn_8034C230() {
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34* pMtx;

    laneData->mSubData.mOffsetZ = gBowlingPhysicsData.field_1C;

    cameraController->UpdateCameraAnimation();

    CameraState& rState = cameraController->state;
    cameraTransform->SetCameraType(static_cast<RPGrpCamera::ECameraType>(rState.projType));
    cameraTransform->SetPosition(rState.pos);
    cameraTransform->SetTarget(rState.target);
    cameraTransform->SetUp(rState.up);
    reinterpret_cast<EGG::Frustum*>(cameraProjection)->SetFovy(rState.fov);
    cameraTransform->CalcMatrix();

    fn_8031663C(objectManager, cameraProjection, cameraTransform);

    int pinTotal = 0;
    if (frame != 0) {
        for (int row = 1; row <= frame + 3; row++) {
            pinTotal += row;
        }
    }

    if (pinTotal == 0) {
        objectManager->entities.alleyModels->mSceneFlags = 5;
    } else {
        RPBowAlleyModelManager* pAlley = objectManager->entities.alleyModels;
        pAlley->mSceneFlags = 2;
        pAlley->mBumperPosition = 0.5f * lbl_804BCE80.field_14;
    }

    fn_8033A558(laneContext);

    RPBowPowerThrowsPinManager* pPins =
        static_cast<RPBowPowerThrowsPinManager*>(
            objectManager->entities.primaryProp);

    int count = 0;
    for (int i = 0; i < 91; i++) {
        LaneContext* pLane = laneContext;
        int limit = pLane->pinCount;
        bool active;

        if (i >= limit) {
            active = false;
        } else {
            active = pLane->pPinManager->pPinBodies[i]->isActive;
        }

        if (active && i < pinTotal) {

            if (i >= limit) {
                nw4r::math::MTX34 identity;
                PSMTXIdentity(identity);
                mtx = identity;
                pMtx = &mtx;
            } else {
                const PhysicsBodyState& rState =
                    pLane->pPinManager->pPinBodies[i]->state;
                pMtx = &mtx;
                SetPinMtx(mtx, rState.basisX.x, rState.basisY.x, rState.basisZ.x,
                          rState.position.x, rState.basisX.y, rState.basisY.y,
                          rState.basisZ.y, rState.position.y, rState.basisX.z,
                          rState.basisY.z, rState.basisZ.z, rState.position.z);
            }

            pPins->TransformMatrix(count, pMtx, laneContext->VF_0x14());
            count++;
        }
    }

    pPins->ClearMatrices(count);
    reinterpret_cast<RPBowLaneDataView*>(laneData)->VF_0x10(0);
    return 0;
}

/**
 * @brief Runs debug actions for the scene
 */
void RPBowSceneDirector::fn_8034C1AC(u32 state, int p3) {
    if (p3 == 2) {
        fn_8031641C(objectManager, 1.0f);
    }

    if (state == 1 && p3 == 3) {
        objectManager->UpdateAllEntities();
    }

    if (state == 3 && p3 == 3) {
        cameraController->DebugPrintCameraInfo();
    }
}
