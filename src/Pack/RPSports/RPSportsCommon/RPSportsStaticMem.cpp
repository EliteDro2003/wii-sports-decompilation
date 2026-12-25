#include <Pack/RPSystem.h>
#include <RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>

RPSportsStaticMem* RPSportsStaticMem::spInstance;

void RPSportsStaticMem::CreateInstance() {
    spInstance = new RPSportsStaticMem();
}

/**
 * @brief Sets the strokes of a player for a hole in Golf
 *
 * @param score Strokes
 * @param hole Hole index, 0 to 8
 * @param player Player index
 */
void RPSportsStaticMem::SetGolScore(u32 score, int hole, int player) {
    mGolScores[hole][player] = score;
}

/**
 * @brief Gets the strokes of a player for a hole in Golf
 *
 * @param hole Hole index, 0 to 8
 * @param player Player index
 */
u32 RPSportsStaticMem::GetGolScore(int hole, int player) const {
    return mGolScores[hole][player];
}

/**
 * @brief Sets the score of the fitness test event that was just played
 *
 * @param score Score
 */
void RPSportsStaticMem::SetCurrentPhysicalScore(u16 score) {
    mPhysicalScore[mPhysicalNo - 1] = score;
}

/**
 * @brief Changes to the preview of the next fitness test event, or to the
 * result after the last one
 */
void RPSportsStaticMem::ChangePhysicalScene() {
    if (mPhysicalNo < PHYSICAL_EVENT_NUM) {
        RPSysSceneCreator::GetInstance()->changeSceneAfterFade(
            RPSysSceneCreator::ESceneID_RPSportsPhysicalPreviewScene);
    } else {
        RPSysSceneCreator::GetInstance()->changeSceneAfterFade(
            RPSysSceneCreator::ESceneID_RPSportsPhysicalResultScene);
    }
}

/**
 * @brief Sets the sport and the training game of every fitness test event
 *
 * @param pSports Sports
 * @param pGames Training games of the sports, 0 to 2
 */
void RPSportsStaticMem::SetPhysicalEvents(s32* pSports, s32* pGames) {
    for (int i = 0; i < PHYSICAL_EVENT_NUM; i++) {
        mPhysicalSport[i] = pSports[i];
        mPhysicalGame[i] = pGames[i];
    }
}

/**
 * @brief Gets the number of a training game among those of all sports
 *
 * @param sport Sport
 * @param game Training game of the sport, 0 to 2
 */
u8 RPSportsStaticMem::GetPhysicalEventIndex(int sport, int game) const {
    return sport * 3 + game;
}

/**
 * @brief Sets the score of a fitness test event
 *
 * @param score Score
 * @param idx Event index
 */
void RPSportsStaticMem::SetPhysicalScore(u16 score, int idx) {
    mPhysicalScore[idx] = score;
}

/**
 * @brief Gets the score of a fitness test event
 *
 * @param idx Event index
 */
u16 RPSportsStaticMem::GetPhysicalScore(int idx) const {
    return mPhysicalScore[idx];
}

/**
 * @brief Gets the sport and the training game of a fitness test event
 *
 * @param[out] pSport Sport
 * @param[out] pGame Training game of the sport, 0 to 2
 * @param idx Event index
 */
void RPSportsStaticMem::GetPhysicalEvent(s32* pSport, s32* pGame, int idx) {
    *pSport = mPhysicalSport[idx];
    *pGame = mPhysicalGame[idx];
}

void RPSportsStaticMem::SetFlagCC() {
    mFlagCC = true;
}

/**
 * @brief Goes back to the start state
 * @details The mode becomes a normal game.
 */
void RPSportsStaticMem::Reset() {
    mSport = 0;
    mMode = RPSportsBaseScene::EMode_Normal;
    mGame = 0;
    mNextHole = 0;

    for (int i = 0; i < GOL_HOLE_NUM; i++) {
        for (int j = 0; j < GOL_PLAYER_NUM; j++) {
            mGolScores[i][j] = 0;
        }
    }

    mGolCourse = 0;
    mPhysicalNo = 0;

    for (int i = 0; i < PHYSICAL_EVENT_NUM; i++) {
        mPhysicalScore[i] = 0;
        mPhysicalSport[i] = i;
        mPhysicalGame[i] = 0;
    }

    mFlagCC = false;
}

RPSportsStaticMem::~RPSportsStaticMem() {}
