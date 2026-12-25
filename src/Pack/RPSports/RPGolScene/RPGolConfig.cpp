#include <Pack/RPSports/RPGolScene/RPGolConfig.h>

#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cstring>

//! RPSportsStaticMem keeps the next hole with this added, or zero at the start
//! of a game
#define NEXT_HOLE_BASE 4

/**
 * @brief Surroundings of a hole
 */
enum EFieldType {
    EFieldType_None,
    EFieldType_River, //!< Sound of a river
    EFieldType_Sea,   //!< Sound of the sea
    EFieldType_Sky2,  //!< Second model of the sky
};

/**
 * @brief One hole of the game (guessed names)
 */
struct RPGolHole {
    const char* pName;   // at 0x0, name of the course archive
    int par;             // at 0x4
    int fieldType;       // at 0x8, see EFieldType
    f32 mapX;            // at 0xC, moves the end of the map at the tee
    f32 mapZ;            // at 0x10
    f32 mapScale;        // at 0x14, added to the scale of the map
    RPGolVec3 mapTarget; // at 0x18, other end of the map, zero to use the pin
};

enum { COURSE_NUM = 15 };

/**
 * @brief All holes
 * @details The nine holes of the game come first, in their order. "fc11" is
 * only for the training. Nothing selects the four after it, and the last entry
 * is empty.
 */
static RPGolHole sHoles[COURSE_NUM] = {
    {"fc1", 4, 0, -136.0f, -216.0f, -2.9f,
     RPGolVec3(93.0f, 140.3f, -1522.8f)},
    {"fc3", 3, 3, 198.0f, -520.0f, 2.1f,
     RPGolVec3(160.5f, -6.6f, -374.2f)},
    {"fc8", 5, 3, 958.0f, -246.0f, -4.3f,
     RPGolVec3(-489.7f, -42.5f, -2095.6f)},
    {"fc14", 3, 2, 64.0f, -380.0f, 2.4f,
     RPGolVec3(-79.4f, 3.9f, -710.0f)},
    {"fc5", 5, 2, -1354.0f, -96.0f, -3.0f,
     RPGolVec3(409.2f, 2.2f, -1959.8f)},
    {"fc16", 4, 1, -980.0f, -451.0f, -1.3f,
     RPGolVec3(199.8f, 110.5f, -1720.0f)},
    {"fc12", 4, 0, -331.0f, -940.0f, 2.4f,
     RPGolVec3(554.0f, 107.8f, -316.6f)},
    {"fc9", 3, 2, -397.0f, -205.0f, 0.4f,
     RPGolVec3(335.0f, 195.1f, -861.0f)},
    {"fc13", 5, 2, 1044.0f, -287.0f, -4.5f,
     RPGolVec3(-257.2f, -61.8f, -1466.4f)},
    {"fc11", 3, 3, 0.0f, -205.0f, -0.8f,
     RPGolVec3(0.0f, -24.0f, -910.0f)},
    {"E3", 4, 0, 0.0f, 0.0f, 0.0f, RPGolUtlVec::ZERO},
    {"survey", 5, 0, 0.0f, 0.0f, 0.0f, RPGolUtlVec::ZERO},
    {"angle", 5, 0, 0.0f, 0.0f, 0.0f, RPGolUtlVec::ZERO},
    {"fc18", 5, 0, 0.0f, 0.0f, 0.0f, RPGolUtlVec::ZERO},
};

//! Courses of the training and fitness modes
static const char* sOnepatCourse = "fc11";
static const char* sNearpinCourse = "fc3";
static const char* sTargetCourse = "fc11";

//! Wind of each hole. Static, since each hole has a new RPGolConfig
static int sWindDirs[RPGolConfig::HOLE_NUM];
static int sWindSpeeds[RPGolConfig::HOLE_NUM];

enum { WIND_DIR_NUM = 8, WIND_SPEED_NUM = 16 };

bool RPGolConfig::sIsHideInfo;
RPGolConfig* RPGolConfig::spInstance;

/**
 * @brief Gets the hole with a course archive
 *
 * @param pName Name of the archive
 */
int RPGolConfig::FindHole(const char* pName) {
    for (int i = 0; i < COURSE_NUM; i++) {
        if (std::strcmp(pName, sHoles[i].pName) == 0) {
            return i;
        }
    }
    return FindHole("fc1");
}

/**
 * @brief Fills an array with the numbers below its size in random order
 */
static void Shuffle(int num, int* pOut) {
    // An entry is negative until its index is in use as a number
    for (int i = 0; i < num; i++) {
        pOut[i] = -num;
    }

    int used = 0;
    for (int i = 0; i < num; i++) {
        int rest = RPUtlRandom::getU32(num - used);
        for (int j = 0; j < num; j++) {
            if (pOut[j] < 0) {
                if (--rest < 0) {
                    used++;
                    pOut[j] += num;
                    pOut[i] += j;
                    break;
                }
            }
        }
    }
}

/**
 * @brief Chooses the wind of the holes
 * @details Each hole gets another speed, and each hole with wind another
 * direction. There are only eight directions. If nine holes have wind, the last
 * one takes the direction of an earlier hole, which then has no wind.
 *
 * @param first First hole
 * @param last Last hole
 * @param min Lowest wind speed
 * @param max Highest wind speed
 */
static void MakeWind(int first, int last, int min, int max) {
    int dirs[WIND_DIR_NUM];
    int speeds[WIND_SPEED_NUM];
    Shuffle(WIND_DIR_NUM, dirs);
    Shuffle(WIND_SPEED_NUM, speeds);

    int dirIdx = 0;
    int speedIdx = 0;
    for (int i = 0; i < RPGolConfig::HOLE_NUM; i++) {
        // Not part of the game
        if (i < first || i > last) {
            sWindDirs[i] = WIND_DIR_NUM;
            sWindSpeeds[i] = WIND_SPEED_NUM;
            continue;
        }

        // Next random speed inside the limits
        int speed;
        do {
            speed = speeds[speedIdx++];
        } while (speed < min || max < speed);
        sWindSpeeds[i] = speed;

        if (dirIdx >= WIND_DIR_NUM) {
            if (speed == 0) {
                sWindDirs[i] = 0;
            } else {
                // Take the direction of another hole
                int other = first + RPUtlRandom::getU32(last - first);
                int dir = sWindDirs[other];
                sWindSpeeds[other] = 0;
                sWindDirs[i] = dir;
            }
        } else {
            sWindDirs[i] = dirs[dirIdx];
            if (speed > 0) {
                dirIdx++;
            }
        }
    }
}

void RPGolConfig::CreateInstance() {
    spInstance = new RPGolConfig();
}

void RPGolConfig::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Chooses the mode and the hole, and empties the tables of pins and tees
 */
RPGolConfig::RPGolConfig() : mHole(HOLE_NONE) {
    Setup();
    unk9C = true;
    unk9D = false;
    unkA0 = 0;
    unkA4 = 0;
    unkA8 = 2;
    for (int i = 0; i < 4; i++) {
        unkAC[i] = 0;
    }

    mPinIndex = 0;
    mTeeIndex = 0;
    for (int i = 0; i < PIN_NUM; i++) {
        mPins[i] = -1;
        mTeeNum[i] = 0;
        for (int j = 0; j < TEE_NUM; j++) {
            mTees[i][j] = -1;
        }
    }

    mCommonTee = -1;
    for (int i = 0; i < LEVEL_NUM; i++) {
        mLevelTeeNum[i] = 0;
        for (int j = 0; j < TEE_NUM; j++) {
            mLevelPins[i][j] = -1;
            mLevelTees[i][j] = -1;
        }
    }
}

RPGolConfig::~RPGolConfig() {}

void RPGolConfig::Reset() {
    unkA4 = 0;
}

const char* RPGolConfig::GetCourseName() {
    return sHoles[spInstance->mHole].pName;
}

/**
 * @brief Tests whether the game projects textures on the course
 * @details Always true. The field manager tests it before it makes or draws the
 * shadows, the hole and the grid.
 */
BOOL RPGolConfig::IsTexProjectionEnabled() {
    return TRUE;
}

/**
 * @brief Registers a pin
 *
 * @param idx Pin index
 * @param pin Number of the pin in the course data
 */
void RPGolConfig::SetPin(int idx, int pin) {
    mPins[idx] = pin;
}

/**
 * @brief Registers a tee
 * @details All pins must be registered before a tee for every pin.
 *
 * @param idx Pin index
 * @param tee Number of the tee in the course data
 * @param level Level of the training. With zero the tee is for every pin
 * @param single Whether to use the tee for this pin only, even with level zero
 */
void RPGolConfig::AddTee(int idx, int tee, int level, BOOL single) {
    if (!single && level == 0) {
        mCommonTee = tee;
        for (int i = 0; i < PIN_NUM; i++) {
            if (mPins[i] != -1) {
                AddTee(i, tee, 0, TRUE);
            }
        }
    } else {
        int num = mTeeNum[idx]++;
        mTees[idx][num] = tee;
        mTeeLevels[idx][num] = level;

        num = mLevelTeeNum[level]++;
        mLevelPins[level][num] = mPins[idx];
        mLevelTees[level][num] = tee;
    }
}

/**
 * @brief Chooses the mode and the hole from the menu selection
 */
void RPGolConfig::Setup() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    mMode = EMode_Debug;

    switch (pStaticMem->mMode) {
    case 0:
        sIsHideInfo = false;
        SetupTraining();
        break;
    case 1:
        sIsHideInfo = false;
        SetupPhysical();
        break;
    case 2:
        SetupStroke();
        break;
    default:
        sIsHideInfo = false;
        break;
    }
}

/**
 * @brief Chooses the mode and the course of a training
 */
void RPGolConfig::SetupTraining() {
    switch (RPSportsStaticMem::instance()->mGame) {
    case 0:
        mHole = FindHole(sOnepatCourse);
        mMode = EMode_TrainingOnepat;
        break;
    case 1:
        mHole = FindHole(sNearpinCourse);
        mMode = EMode_TrainingNearpin;
        break;
    case 2:
        mHole = FindHole(sTargetCourse);
        mMode = EMode_TrainingTarget;
        break;
    }
}

/**
 * @brief Chooses the mode and the course of a fitness test
 */
void RPGolConfig::SetupPhysical() {
    switch (RPSportsStaticMem::instance()->mGame) {
    case 0:
        mHole = FindHole(sOnepatCourse);
        mMode = EMode_PhysicalOnepat;
        break;
    case 1:
        mHole = FindHole(sNearpinCourse);
        mMode = EMode_PhysicalNearpin;
        break;
    case 2:
        mHole = FindHole(sTargetCourse);
        mMode = EMode_PhysicalTarget;
        break;
    }
}

/**
 * @brief Loads the strokes of the earlier holes
 */
inline void RPGolConfig::LoadScore(const RPSportsStaticMem* pStaticMem) {
    for (u32 i = 0; i < HOLE_NUM; i++) {
        for (int j = 0; j < PLAYER_NUM; j++) {
            mScores[i][j] = pStaticMem->GetGolScore(i, j);
        }
    }
}

/**
 * @brief Chooses the course and the hole of a normal game
 * @details At the start of a game, holding button 2 hides the displays (see
 * IsHideInfo). The scores are then zero, and the holes get new wind.
 */
void RPGolConfig::SetupStroke() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    mHole = pStaticMem->mNextHole - NEXT_HOLE_BASE;

    // Course: nine holes, beginner, intermediate or expert
    switch (static_cast<int>(pStaticMem->GetGolCourse())) {
    case 0:
        if (RPSportsStaticMem::instance()->mNextHole == 0) {
            sIsHideInfo = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 0;
        }
        mMode = EMode_NineHoles;
        break;
    case 1:
        if (RPSportsStaticMem::instance()->mNextHole == 0) {
            sIsHideInfo = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 0;
        }
        mMode = EMode_Beginner;
        break;
    case 2:
        if (RPSportsStaticMem::instance()->mNextHole == 0) {
            sIsHideInfo = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 3;
        }
        mMode = EMode_Intermediate;
        break;
    case 3:
        if (RPSportsStaticMem::instance()->mNextHole == 0) {
            sIsHideInfo = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 6;
        }
        mMode = EMode_Expert;
        break;
    default:
        sIsHideInfo = false;
        break;
    }

    pStaticMem = RPSportsStaticMem::instance();
    if (pStaticMem->mNextHole == 0) {
        for (int i = 0; i < HOLE_NUM; i++) {
            for (int j = 0; j < PLAYER_NUM; j++) {
                mScores[i][j] = 0;
            }
        }
        SetupWind();
    } else {
        LoadScore(pStaticMem);
    }
}

BOOL RPGolConfig::IsRiverField() {
    return sHoles[spInstance->mHole].fieldType == EFieldType_River;
}

BOOL RPGolConfig::IsSeaField() {
    return sHoles[spInstance->mHole].fieldType == EFieldType_Sea;
}

BOOL RPGolConfig::IsSky2Field() {
    return sHoles[spInstance->mHole].fieldType == EFieldType_Sky2;
}

/**
 * @brief Tests whether the mode is a training or a fitness test
 */
BOOL RPGolConfig::IsTraining() {
    return spInstance->IsOnepat() || spInstance->IsNearpin() ||
           spInstance->IsTarget();
}

/**
 * @brief Gets a random tee of a level, and its pin
 *
 * @param level Level of the training
 * @param[out] pPin Number of the pin in the course data
 * @param[out] pTee Number of the tee in the course data
 */
void RPGolConfig::GetRandomPinTee(int level, int* pPin, int* pTee) {
    int idx = RPUtlRandom::getU32(mLevelTeeNum[level]);
    *pPin = mLevelPins[level][idx];
    *pTee = mLevelTees[level][idx];
}

/**
 * @brief Selects a pin and a tee by their numbers in the course data
 */
void RPGolConfig::SelectPinTee(int pin, int tee) {
    for (mPinIndex = 0; mPinIndex < PIN_NUM; mPinIndex++) {
        if (pin == mPins[mPinIndex]) {
            break;
        }
    }

    for (mTeeIndex = 0; mTeeIndex < mTeeNum[mPinIndex]; mTeeIndex++) {
        if (tee == mTees[mPinIndex][mTeeIndex]) {
            break;
        }
    }
}

/**
 * @brief Selects a random pin of the first three
 */
void RPGolConfig::SelectRandomPin() {
    mPinIndex = -1;

    int num = 0;
    for (int i = 0; i < 3; i++) {
        if (mPins[i] != -1) {
            num++;
        }
    }

    int rest = RPUtlRandom::getU32(num);
    for (int i = 0; i < 3; i++) {
        if (mPins[i] != -1 && rest-- == 0) {
            mPinIndex = i;
            break;
        }
    }
}

int RPGolConfig::GetCurrentPar() {
    return sHoles[spInstance->mHole].par;
}

int RPGolConfig::GetPar(int hole) {
    return sHoles[hole].par;
}

int RPGolConfig::GetHoleNo() {
    return spInstance->mHole + 1;
}

/**
 * @brief Saves the scores, and goes to the next hole
 * @details The next hole starts when the scene loads again. A second call for
 * the same hole only saves the scores.
 *
 * @return Whether there is a next hole
 */
BOOL RPGolConfig::NextHole() {
    SaveScore();

    // Already done
    if (mHole + 1 ==
        RPSportsStaticMem::instance()->mNextHole - NEXT_HOLE_BASE) {
        return TRUE;
    }

    switch (mMode) {
    case EMode_NineHoles:
        if (mHole >= 8) {
            return FALSE;
        }
        break;
    case EMode_Beginner:
        if (mHole >= 2) {
            return FALSE;
        }
        break;
    case EMode_Intermediate:
        if (mHole >= 5) {
            return FALSE;
        }
        break;
    case EMode_Expert:
        if (mHole >= 8) {
            return FALSE;
        }
        break;
    }

    RPSportsStaticMem::instance()->mNextHole = mHole + 1 + NEXT_HOLE_BASE;
    return TRUE;
}

/**
 * @brief Saves the strokes of all holes for the next RPGolConfig
 */
void RPGolConfig::SaveScore() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    for (int i = 0; i < PLAYER_NUM; i++) {
        mScores[mHole][i] = RPGolPlayerManager::GetInstance()->GetScore(i);
    }

    for (u32 i = 0; i < HOLE_NUM; i++) {
        for (int j = 0; j < PLAYER_NUM; j++) {
            pStaticMem->SetGolScore(mScores[i][j], i, j);
        }
    }
}

/**
 * @brief Chooses the wind of the holes, stronger on the harder courses
 */
void RPGolConfig::SetupWind() {
    switch (mMode) {
    case EMode_NineHoles:
    default:
        MakeWind(0, 8, 0, 15);
        break;
    case EMode_Beginner:
        MakeWind(0, 2, 0, 5);
        break;
    case EMode_Intermediate:
        MakeWind(3, 5, 5, 10);
        break;
    case EMode_Expert:
        MakeWind(6, 8, 10, 15);
        break;
    }
}

/**
 * @brief Gets the wind of the current hole
 *
 * @param[out] pDir Direction (0-7, or 8 for a hole outside of the game)
 * @param[out] pSpeed Speed (0-15, or 16 for a hole outside of the game)
 */
void RPGolConfig::GetWind(int* pDir, int* pSpeed) {
    *pDir = sWindDirs[mHole];
    *pSpeed = sWindSpeeds[mHole];
}

int RPGolConfig::GetHoleNum() {
    int num = 3;
    if (spInstance->mMode == EMode_NineHoles) {
        num = 9;
    }
    return num;
}

/**
 * @brief Gets the first hole of the mode
 * @details The result has no value in the other modes.
 */
inline int RPGolConfig::GetFirstHole() {
    int hole;
    switch (spInstance->mMode) {
    case EMode_NineHoles:
        hole = 0;
        break;
    case EMode_Beginner:
        hole = 0;
        break;
    case EMode_Intermediate:
        hole = 3;
        break;
    case EMode_Expert:
        hole = 6;
        break;
    }
    return hole;
}

/**
 * @brief Gets the hole at an index in the mode
 */
int RPGolConfig::GetHole(int idx) {
    int hole = GetFirstHole();
    return hole + idx;
}

/**
 * @brief Gets the strokes of a player so far, relative to par
 *
 * @param player Player index
 * @param current Whether to add the current hole
 */
int RPGolConfig::GetTotalParScore(int player, BOOL current) {
    int num = GetHoleIndex();
    int score = 0;
    if (current) {
        num++;
    }

    for (int i = 0; i < num; i++) {
        int par = GetPar(GetHole(i));
        score += GetScore(i, player) - par;
    }
    return score;
}

/**
 * @brief Gets the strokes of a player on a hole
 *
 * @param idx Index of the hole in the mode
 * @param player Player index
 */
int RPGolConfig::GetScore(int idx, int player) {
    return spInstance->mScores[GetHole(idx)][player];
}

/**
 * @brief Gets the strokes of a player on a hole, relative to par
 *
 * @param idx Index of the hole in the mode
 * @param player Player index
 */
int RPGolConfig::GetParScore(int idx, int player) {
    int hole = GetHole(idx);
    return spInstance->mScores[hole][player] - sHoles[hole].par;
}

bool RPGolConfig::IsFirstHole() {
    return GetHoleIndex() == 0;
}

/**
 * @brief Gets the index of the current hole in the mode
 */
int RPGolConfig::GetHoleIndex() {
    return spInstance->mHole - GetFirstHole();
}

/**
 * @brief Tests whether the game hides its displays
 * @details These are the map, the shot information, the power gauge and the
 * explanation of the controls. The grid still works, but it only has a sound on
 * the green. Holding button 2 while the first hole of a game loads turns this
 * on.
 */
bool RPGolConfig::IsHideInfo() {
    return sIsHideInfo;
}

/**
 * @brief Moves the end of the map at the tee, by the offset of the current hole
 */
void RPGolConfig::OffsetMapPos(RPGolVec3* pPos) {
    const RPGolHole& rHole = sHoles[spInstance->mHole];
    pPos->x += rHole.mapX;
    pPos->z += rHole.mapZ;
}

/**
 * @brief Changes the scale of the map by the offset of the current hole
 */
void RPGolConfig::OffsetMapScale(f32* pScale) {
    *pScale += sHoles[spInstance->mHole].mapScale;
}

void RPGolConfig::LoadResource() {}

static inline bool IsZero(const RPGolVec3& rVec) {
    return 0.0f == rVec.x && 0.0f == rVec.y && 0.0f == rVec.z;
}

/**
 * @brief Gets the end of the map at the green
 * @details This is the pin, if the hole has no position of its own.
 */
const RPGolVec3& RPGolConfig::GetMapTarget() {
    const RPGolVec3& rTarget = sHoles[spInstance->mHole].mapTarget;
    if (IsZero(rTarget)) {
        return RPGolFieldManager::GetInstance()->GetPinPos();
    }
    return rTarget;
}
