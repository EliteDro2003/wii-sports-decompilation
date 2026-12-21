#include <Pack/RPSystem.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>

RPSportsStaticMem* RPSportsStaticMem::spInstance;

/**
 * @brief Creates the singleton instance
 */
void RPSportsStaticMem::CreateInstance() {
    spInstance = new RPSportsStaticMem();
}

void RPSportsStaticMem::SetUnk14(u32 value, int i, int j) {
    mUnk14[i][j] = value;
}

u32 RPSportsStaticMem::GetUnk14(int i, int j) const {
    return mUnk14[i][j];
}

/**
 * @brief Sets the score of the event that was just played
 *
 * @param score Score
 */
void RPSportsStaticMem::SetCurrentPhysicalScore(u16 score) {
    mPhysicalScore[mPhysicalNo - 1] = score;
}

/**
 * @brief Moves on to the next event's preview, or to the results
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
 * @brief Sets the sport and level of every fitness test event
 *
 * @param pSports Sports
 * @param pLevels Levels
 */
void RPSportsStaticMem::SetPhysicalEvents(s32* pSports,
                                          s32* pLevels) {
    for (int i = 0; i < PHYSICAL_EVENT_NUM; i++) {
        mPhysicalSport[i] = pSports[i];
        mPhysicalLevel[i] = pLevels[i];
    }
}

/**
 * @brief Converts a sport and level to a flat event index
 *
 * @param sport Sport
 * @param level Level
 */
u8 RPSportsStaticMem::GetPhysicalEventIndex(int sport, int level) const {
    return sport * 3 + level;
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
 * @brief Gets the sport and level of a fitness test event
 *
 * @param[out] pSport Sport
 * @param[out] pLevel Level
 * @param idx Event index
 */
void RPSportsStaticMem::GetPhysicalEvent(s32* pSport, s32* pLevel,
                                         int idx) {
    *pSport = mPhysicalSport[idx];
    *pLevel = mPhysicalLevel[idx];
}

void RPSportsStaticMem::SetFlagCC() {
    mFlagCC = true;
}

/**
 * @brief Clears all state
 */
void RPSportsStaticMem::Reset() {
    mUnk4 = 0;
    mMode = 2;
    mUnkC = 0;
    mUnk10 = 0;

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 4; j++) {
            mUnk14[i][j] = 0;
        }
    }

    mUnkAC = 0;
    mPhysicalNo = 0;

    for (int i = 0; i < PHYSICAL_EVENT_NUM; i++) {
        mPhysicalScore[i] = 0;
        mPhysicalSport[i] = i;
        mPhysicalLevel[i] = 0;
    }

    mFlagCC = false;
}

/**
 * @brief Destructor
 */
RPSportsStaticMem::~RPSportsStaticMem() {}
