#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneManager.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinModel.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

//! X of the middle of each lane. The last entry is not used
float gLaneXOffsets[8] = {
    0,
    -16.1,
    17.6,
    -33.75,
    33.6,
    -49.85,
    51.15,
    0
};

/**
 * @brief Fills a matrix from twelve values
 */
// MATCH: the arguments are evaluated last to first
static inline void SetPinMtx(nw4r::math::MTX34& m, f32 _00, f32 _01, f32 _02,
                             f32 _03, f32 _10, f32 _11, f32 _12, f32 _13,
                             f32 _20, f32 _21, f32 _22, f32 _23) {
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

/**
 * @brief Gets the pose of a pin
 *
 * @param pLane Lane
 * @param j Pin index
 * @param limit Number of pins of the lane. Past it, the pose is the identity
 * @param[out] pOut Pose
 * @return pOut
 */
static inline nw4r::math::MTX34* GetPinMtx(RPBowLane* pLane, int j, int limit,
                                           nw4r::math::MTX34* pOut) {
    if (j >= limit) {
        nw4r::math::MTX34 mtxTemp;
        MTX34Identity(&mtxTemp);
        *pOut = mtxTemp;
        return pOut;
    } else {
        const PhysicsBodyState& rState =
            pLane->pPinManager->pPinBodies[j]->state;
        SetPinMtx(*pOut, rState.basisX.x, rState.basisY.x, rState.basisZ.x,
                  rState.position.x, rState.basisX.y, rState.basisY.y,
                  rState.basisZ.y, rState.position.y, rState.basisX.z,
                  rState.basisY.z, rState.basisZ.z, rState.position.z);
        return pOut;
    }
}

// RPBowCollisionLane.cpp: loads the collision meshes of a lane
void RPBowKColManagerInit(LaneBvhData* pBvhData, void* pArg1, void* pArg2);

//! Number of pins on a lane
static const int PIN_NUM = 10;

/**
 * @brief This function creates the lanes and links them to their pinsetters
 *
 * @param pObjectManager Owner of the pinsetters
 */
void RPBowLaneManager::createLanes(RPBowObjManager* pObjectManager) {
    for (int i = 0; i < LANE_NUM; i++) {
        RPBowLane* pLane = new RPBowLane();
        pLanes[i] = pLane;
        pLane->Init(RPBowLane::EType_Standard, PIN_NUM, gLaneXOffsets[i],
                    pObjectManager->entities.setters[i]);
    }
}

/**
 * @brief Tests whether a ball is over one of the seven lanes
 *
 * @param pBallXPos X of the ball
 * @param radius Greatest distance from the middle of a lane
 */
bool CheckBallLaneIntersection(float* pBallXPos, float radius) {
    for (int i = 0; i < RPBowLaneManager::LANE_NUM; i++) {
        if (*pBallXPos > gLaneXOffsets[i] - radius &&
            *pBallXPos < radius + gLaneXOffsets[i]) {
            return true;
        }
    }
    return false;
}

/**
 * @brief This function resets the throw, the replays and the pins of all lanes
 */
void RPBowLaneManager::resetLanes() {
    for (int i = 0; i < LANE_NUM; i++) {
        pLanes[i]->Reset();
    }
}

/**
 * @brief This function loads the collision meshes of all lanes
 *
 * @param pFieldCol bwg_field_col.kcl
 * @param pField91Col bwg_field_91_col.kcl
 */
void RPBowLaneManager::loadCollision(void* pFieldCol, void* pField91Col) {
    for (int i = 0; i < LANE_NUM; i++) {
        RPBowKColManagerInit(pLanes[i]->pLaneBvhData, pFieldCol, pField91Col);
    }
    isInitialized = 1;
}

/**
 * @brief This function sets up all ten pins on all lanes and resets the
 * pinsetters
 */
void RPBowLaneManager::resetLanePinsAndAnimations() {
    for (int i = 0; i < LANE_NUM; i++) {
        RPBowLane* pLane = pLanes[i];
        // A new status has all pins standing
        PinStatus status;

        pLane->SetPins(&status);
        pLanes[i]->resetPinSetterState(0);
    }
    isPlayerLaneStopped = 0;
}

/**
 * @brief This function sets which Wii Remotes play the sounds of the lanes
 */
void RPBowLaneManager::setRemoteFlag(int value) {
    for (int i = 0; i < LANE_NUM; i++) {
        pLanes[i]->remoteFlag = value;
    }
}

/**
 * @brief This function steps the physics of the lanes for one frame
 */
void RPBowLaneManager::updateLanes() {
    for (int i = 0; i < LANE_NUM; i++) {
        pLanes[i]->laneXOffset = gLaneXOffsets[i];
        if (i != 0 || isPlayerLaneStopped == 0) {
            pLanes[i]->Update();
        }
    }
}

void RPBowLaneManager::debugDrawLanes() {
    for (int i = 0; i < LANE_NUM; i++) {
        pLanes[i]->DebugDraw();
    }
}

/**
 * @brief This function copies the poses of the pins to the pin models
 *
 * @param pCamera Camera
 * @param pProjection Projection of the camera
 * @param pObjectManager Owner of the models
 * @param isPlayerCamera The player bowls, or the camera shows a replay. The
 * reflections of the pins on lane 0 then follow the pins exactly. In all other
 * cases, the model keeps a reflection from coming up through the floor
 */
void RPBowLaneManager::updatePinModels(RPBowCamera* pCamera,
                                       CameraProjection* pProjection,
                                       RPBowObjManager* pObjectManager,
                                       bool isPlayerCamera) {
    if (isInitialized == 0) return;

    nw4r::math::MTX34* pMtx;
    nw4r::math::MTX34* pResultMtx =
        pObjectManager->processCamera(pProjection, pCamera);

    for (int i = 0; i < LANE_NUM; i++) {
        RPBowPinModel* pPinModel = pObjectManager->entities.pinManagers[i];
        int validCount = 0;

        // The model gets only the active pins, without gaps
        for (int j = 0; j < PIN_NUM; j++) {
            RPBowLane* pLane = pLanes[i];
            int limit = pLane->pinCount;
            u8 isValid;

            if (j >= limit) {
                isValid = 0;
            } else {
                PinPhysicsBody* pBody = pLane->pPinManager->pPinBodies[j];
                isValid = pBody->isActive;
            }

            if (isValid != 0) {
                nw4r::math::MTX34 mtx;

                pMtx = GetPinMtx(pLane, j, limit, &mtx);

                u32 flag = 0;
                if (i == 0 && isPlayerCamera != 0) {
                    flag = 1;
                }

                // The model only tests the last argument for NULL
                pPinModel->calculatePinTransforms(
                    validCount, pLanes[i]->GetPinCenterHeight(), pResultMtx,
                    pMtx, (nw4r::math::MTX34*)flag);
                validCount++;
            }
        }
        pPinModel->hideExcessPins(validCount);
    }
}

/**
 * @brief This function copies the poses of the balls to the ball models
 *
 * @param pObjectManager Owner of the models
 */
void RPBowLaneManager::updateBallsMdl(RPBowObjManager* pObjectManager) {
    for (int i = 0; i < LANE_NUM; i++) {
        RPBowLane* pLane = pLanes[i];
        RPBowBallModel* pBall = pObjectManager->entities.balls[i];

        nw4r::math::MTX34 mtx = pLane->throwContext.ballMtx;
        // Hide a ball that is far behind the pins
        if (mtx._23 < -210.0f) {
            mtx._23 = 9999.0f;
        }

        float radius = gBowlingPhysicsData.field_110;
        pBall->mtx = mtx;
        pBall->radius = radius;
    }
}
