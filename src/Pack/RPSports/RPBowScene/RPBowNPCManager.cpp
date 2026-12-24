#include <Pack/RPSports/RPBowScene/RPBowLaneManager.h>
#include <Pack/RPSports/RPBowScene/RPBowNPC.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCManager.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPUtility/RPUtlRandom.h>

/**
 * @brief Lanes for a random choice. A lane that is in the list more often is
 * more likely.
 */
struct WeightedLanes {
    u8 data[15];
};

extern const WeightedLanes sTargetLaneWeights;

/**
 * @brief Creates the six lanes
 */
void RPBowNPCManager::initialize() {
    for (int i = 0; i < LANE_NUM; i++) {
        mpLanes[i] = new RPBowNPC();
        mpLanes[i]->initAudioActors(i);
    }
    mIsDebugPrint = 0;
}

/**
 * @brief Gets the ball return of a lane. Lanes 0 and 2 share one, and lanes 3
 * and 5.
 */
static inline RPBowNPCBall* GetBallReturn(RPBowObjManager* pObjManager, int i) {
    const int BALL_RETURN[] = {0, 1, 0, 3, 2, 3};
    return pObjManager->entities.ballReturns[BALL_RETURN[i]];
}

/**
 * @brief Gives each lane its players, its ball return and its ball
 *
 * @param pLaneManager Lanes
 * @param pObjManager Objects of the scene
 */
void RPBowNPCManager::linkNpcLanes(RPBowLaneManager* pLaneManager,
                                   RPBowObjManager* pObjManager) {
    for (int i = 0; i < LANE_NUM; i++) {
        mpLanes[i]->setup(pLaneManager->pLanes[i + 1],
                          pObjManager->entities.npcs[i * 3 + 0],
                          pObjManager->entities.npcs[i * 3 + 1],
                          pObjManager->entities.npcs[i * 3 + 2], i,
                          GetBallReturn(pObjManager, i),
                          pObjManager->entities.balls[i + 1]);
    }
}

/**
 * @brief Turns the sounds for the result of a throw off or on, on all six lanes
 *
 * @param disabled Whether the lanes are silent
 */
void RPBowNPCManager::setResultSfxDisabled(u8 disabled) {
    for (int i = 0; i < LANE_NUM; i++) {
        mpLanes[i]->setResultSfxDisabled(disabled);
    }
}

/**
 * @brief Updates the six lanes, and sometimes starts a turn on one of them
 *
 * While less than two lanes are busy, there is a 1 in 180 chance in each frame
 * to choose a lane, and the near lanes are more likely. Nothing starts if the
 * chosen lane is busy.
 */
void RPBowNPCManager::updateNpcs() {
    int activeCount = 0;

    for (int i = 0; i < LANE_NUM; i++) {
        mpLanes[i]->update();

        if (mpLanes[i]->isLaneIdle() == 0) {
            activeCount++;
        }
    }

    if (activeCount >= 2) {
        return;
    }

    int targetLane = -1;

    if ((RPUtlRandom::getU32() % 180) == 0) {
        WeightedLanes weightedLanes = sTargetLaneWeights;
        u32 idx = (u32)(RPUtlRandom::getF32() * 15.0f);
        targetLane = weightedLanes.data[idx];
    }

    if (targetLane != -1) {
        if (mpLanes[targetLane]->isLaneIdle() != 0) {
            mpLanes[targetLane]->activateNpcTurn();
        }
    }
}

/**
 * @brief Prints the state of every lane on the screen
 */
void RPBowNPCManager::debugPrintStates() {
    if (mIsDebugPrint != 0) {
        for (int i = 0; i < LANE_NUM; i++) {
            mpLanes[i]->debugPrintNpcState();
        }
    }
}

//! Lanes for a new turn. The first ones are the nearest.
extern const WeightedLanes sTargetLaneWeights = {{
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x01, 0x01, 0x01, 0x02,
    0x02, 0x03, 0x03, 0x04, 0x05
}};
