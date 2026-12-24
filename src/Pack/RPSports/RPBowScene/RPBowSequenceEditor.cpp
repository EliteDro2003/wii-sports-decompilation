#include <Pack/RPSports/RPBowScene/RPBowSequenceEditor.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinModelNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>

#include <egg/gfxe/eggFrustum.h>

// Power Throws tuning data
extern "C" BowlingPhysicsData gBowlingPhysicsDataNagitaoshi;

extern "C" void RPBowLaneNagitaoshiUpdate(RPBowLane* pLane);

namespace {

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

RPBowSequenceEditor::~RPBowSequenceEditor() {}

/**
 * @brief Gives the editor the parts of the scene
 */
void RPBowSequenceEditor::Init(RPBowObjManager* pObjMgr,
                               RPBowCameraData* pCameraData,
                               RPBowCamera* pCamera,
                               CameraProjection* pProjection,
                               RPBowPlayer* pPlayer, RPBowLane* pLane) {
    this->pObjMgr = pObjMgr;
    this->pCameraData = pCameraData;
    this->pCamera = pCamera;
    this->pProjection = pProjection;
    this->pPlayer = pPlayer;
    this->pLane = pLane;
    this->rackSize = 1;
}

/**
 * @brief Sets up the player and the pins of a Power Throws stage
 * @details The lane gets one row more than the pin status counts, and all of
 * its pins stand. Update draws only the pins that rackSize asks for.
 *
 * @param stage Stage from 0 to 9. Other values mean the last one
 */
void RPBowSequenceEditor::StartGame(int, u8, u8* pIsRightHanded, u8, int stage,
                                    int, bool) {
    if (stage < 0) {
        stage = 9;
    }
    if (stage >= 10) {
        stage = 9;
    }

    pPlayer->reset(0, 1);
    pObjMgr->setLaneGroupVisibility(0, *pIsRightHanded);
    pPlayer->mCurrentGroup = 0;

    PinStatus status;

    int pinCount = 0;
    for (int row = 1; row <= stage + 3; row++) {
        pinCount += row;
    }

    status.pinCount = pinCount;
    status.pinBits[3] = -1;
    status.pinBits[2] = -1;
    status.pinBits[1] = -1;
    status.pinBits[0] = -1;

    static_cast<RPBowLaneNagitaoshi*>(pLane)->lastRow = stage + 3;
    pLane->SetPins(&status);
    pLane->resetPinSetterState(0);
    pObjMgr->setAlternateMode(1);
}

void RPBowSequenceEditor::EndGame() {}

// Tests whether pin i is in use. Pins past the count of the lane never are
static inline bool IsPinActive(RPBowLane* pLane, int i) {
    if (i >= pLane->pinCount) {
        return false;
    }
    return pLane->pPinManager->pPinBodies[i]->isActive;
}

// Gets a pin's pose in pOut, or the identity if the pin does not exist
static inline nw4r::math::MTX34* GetPinMtx(RPBowLane* pLane, int i,
                                          nw4r::math::MTX34* pOut) {
    if (i >= pLane->pinCount) {
        nw4r::math::MTX34 identity;
        PSMTXIdentity(identity);
        *pOut = identity;
        return pOut;
    }
    const PhysicsBodyState& rState = pLane->pPinManager->pPinBodies[i]->state;
    SetPinMtx(*pOut, rState.basisX.x, rState.basisY.x, rState.basisZ.x,
              rState.position.x, rState.basisX.y, rState.basisY.y,
              rState.basisZ.y, rState.position.y, rState.basisX.z,
              rState.basisY.z, rState.basisZ.z, rState.position.z);
    return pOut;
}

/**
 * @brief Moves the camera along its animation, and draws the alley or the pins
 *
 * @return Whether the editor has ended, which it never does
 */
BOOL RPBowSequenceEditor::Update() {
    nw4r::math::MTX34 mtx;

    pPlayer->mSubData.mOffsetZ = gBowlingPhysicsData.field_1C;

    pCameraData->updateCameraAnimation();

    CameraState& rState = pCameraData->state;
    pCamera->SetCameraType(
        static_cast<RPGrpCamera::ECameraType>(rState.projType));
    pCamera->SetPosition(rState.pos);
    pCamera->SetTarget(rState.target);
    pCamera->SetUp(rState.up);
    reinterpret_cast<EGG::Frustum*>(pProjection)->SetFovy(rState.fov);
    pCamera->CalcMatrix();

    pObjMgr->renderEntities(pProjection, pCamera);

    int pinTotal = 0;
    if (rackSize != 0) {
        for (int row = 1; row <= rackSize + 3; row++) {
            pinTotal += row;
        }
    }

    if (pinTotal == 0) {
        pObjMgr->entities.alleyModels->mSceneFlags =
            RPBowField::ESceneFlag_Lanes | RPBowField::ESceneFlag_StaticPins;
    } else {
        RPBowField* pAlley = pObjMgr->entities.alleyModels;
        pAlley->mSceneFlags = RPBowField::ESceneFlag_PowerThrows;
        pAlley->mBumperPosition = 0.5f * gBowlingPhysicsDataNagitaoshi.field_14;
    }

    RPBowLaneNagitaoshiUpdate(pLane);

    RPBowPinModelNagitaoshi* pPins =
        static_cast<RPBowPinModelNagitaoshi*>(pObjMgr->entities.primaryProp);

    int count = 0;
    for (int i = 0; i < 91; i++) {
        if (IsPinActive(pLane, i) && i < pinTotal) {
            const nw4r::math::MTX34* pMtx = GetPinMtx(pLane, i, &mtx);
            pPins->transformMatrix(count, pMtx, pLane->GetPinCenterHeight());
            count++;
        }
    }

    pPins->clearMatrices(count);
    pPlayer->Draw(NULL);
    return 0;
}

/**
 * @brief Does the work of one drawing pass (see IRPBowSequence::DebugAction)
 *
 * @param state View that is drawn: 1 for the scene, 3 for the values of the
 * camera
 * @param action Drawing pass, an RPGrpRenderer::RenderPassState
 */
void RPBowSequenceEditor::DebugAction(u32 state, int action) {
    if (action == RPGrpRenderer::RENDERPASS_DRAWBEFORE) {
        pObjMgr->updateRenderModeAlpha(state, 1.0f);
    }

    if (state == 1 && action == RPGrpRenderer::RENDERPASS_DRAW) {
        pObjMgr->updateAllEntities();
    }

    if (state == 3 && action == RPGrpRenderer::RENDERPASS_DRAW) {
        pCameraData->debugPrintCameraInfo();
    }
}
