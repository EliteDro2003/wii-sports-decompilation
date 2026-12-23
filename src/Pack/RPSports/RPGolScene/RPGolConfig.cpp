#include <Pack/RPSports/RPGolScene/RPGolConfig.h>

#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cstring>

/**
 * @brief One hole of the game (guessed names)
 */
struct RPGolHole {
    const char* pName;   // at 0x0, name of the course archive
    int par;             // at 0x4
    int fieldType;       // at 0x8
    f32 mapX;            // at 0xC, offset of the map
    f32 mapZ;            // at 0x10
    f32 mapAngle;        // at 0x14
    RPGolVec3 mapTarget; // at 0x18, zero to use the pin
};

enum { COURSE_NUM = 15 };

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

//! Wind of each hole
static int sWindDirs[RPGolConfig::HOLE_NUM];
static int sWindSpeeds[RPGolConfig::HOLE_NUM];

enum { WIND_DIR_NUM = 8, WIND_SPEED_NUM = 16 };

bool RPGolConfig::sDebugMode;
RPGolConfig* RPGolConfig::spInstance;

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
        if (i < first || i > last) {
            sWindDirs[i] = WIND_DIR_NUM;
            sWindSpeeds[i] = WIND_SPEED_NUM;
            continue;
        }

        int speed;
        do {
            speed = speeds[speedIdx++];
        } while (speed < min || max < speed);
        sWindSpeeds[i] = speed;

        if (dirIdx >= WIND_DIR_NUM) {
            if (speed == 0) {
                sWindDirs[i] = 0;
            } else {
                int hole = first + RPUtlRandom::getU32(last - first);
                int dir = sWindDirs[hole];
                sWindSpeeds[hole] = 0;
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

BOOL RPGolConfig::fn_8029D970() {
    return TRUE;
}

void RPGolConfig::SetPin(int idx, int pin) {
    mPins[idx] = pin;
}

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

void RPGolConfig::Setup() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    mMode = EMode_2;

    switch (pStaticMem->mMode) {
    case 0:
        sDebugMode = false;
        SetupTraining();
        break;
    case 1:
        sDebugMode = false;
        SetupPhysical();
        break;
    case 2:
        SetupStroke();
        break;
    default:
        sDebugMode = false;
        break;
    }
}

void RPGolConfig::SetupTraining() {
    switch (RPSportsStaticMem::instance()->mUnkC) {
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

void RPGolConfig::SetupPhysical() {
    switch (RPSportsStaticMem::instance()->mUnkC) {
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

inline void RPGolConfig::LoadScore(const RPSportsStaticMem* pStaticMem) {
    for (u32 i = 0; i < HOLE_NUM; i++) {
        for (int j = 0; j < PLAYER_NUM; j++) {
            mScores[i][j] = pStaticMem->GetUnk14(i, j);
        }
    }
}

void RPGolConfig::SetupStroke() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    mHole = pStaticMem->mUnk10 - 4;

    switch (static_cast<int>(pStaticMem->GetUnkAC())) {
    case 0:
        if (RPSportsStaticMem::instance()->mUnk10 == 0) {
            sDebugMode = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 0;
        }
        mMode = EMode_NineHoles;
        break;
    case 1:
        if (RPSportsStaticMem::instance()->mUnk10 == 0) {
            sDebugMode = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 0;
        }
        mMode = EMode_Beginner;
        break;
    case 2:
        if (RPSportsStaticMem::instance()->mUnk10 == 0) {
            sDebugMode = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 3;
        }
        mMode = EMode_Intermediate;
        break;
    case 3:
        if (RPSportsStaticMem::instance()->mUnk10 == 0) {
            sDebugMode = RPSysCoreController::getActiveController()->down(
                EGG::cCORE_BUTTON_2);
            mHole = 6;
        }
        mMode = EMode_Expert;
        break;
    default:
        sDebugMode = false;
        break;
    }

    pStaticMem = RPSportsStaticMem::instance();
    if (pStaticMem->mUnk10 == 0) {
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

BOOL RPGolConfig::IsFieldType1() {
    return sHoles[spInstance->mHole].fieldType == 1;
}

BOOL RPGolConfig::IsFieldType2() {
    return sHoles[spInstance->mHole].fieldType == 2;
}

BOOL RPGolConfig::IsFieldType3() {
    return sHoles[spInstance->mHole].fieldType == 3;
}

BOOL RPGolConfig::IsTraining() {
    return spInstance->IsOnepat() || spInstance->IsNearpin() ||
           spInstance->IsTarget();
}

void RPGolConfig::GetRandomPinTee(int level, int* pPin, int* pTee) {
    int idx = RPUtlRandom::getU32(mLevelTeeNum[level]);
    *pPin = mLevelPins[level][idx];
    *pTee = mLevelTees[level][idx];
}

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

BOOL RPGolConfig::NextHole() {
    SaveScore();

    if (mHole + 1 == RPSportsStaticMem::instance()->mUnk10 - 4) {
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

    RPSportsStaticMem::instance()->mUnk10 = mHole + 5;
    return TRUE;
}

void RPGolConfig::SaveScore() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    for (int i = 0; i < PLAYER_NUM; i++) {
        mScores[mHole][i] = RPGolPlayerManager::GetInstance()->GetScore(i);
    }

    for (u32 i = 0; i < HOLE_NUM; i++) {
        for (int j = 0; j < PLAYER_NUM; j++) {
            pStaticMem->SetUnk14(mScores[i][j], i, j);
        }
    }
}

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

int RPGolConfig::GetHole(int idx) {
    int hole = GetFirstHole();
    return hole + idx;
}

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

int RPGolConfig::GetScore(int idx, int player) {
    return spInstance->mScores[GetHole(idx)][player];
}

int RPGolConfig::GetParScore(int idx, int player) {
    int hole = GetHole(idx);
    return spInstance->mScores[hole][player] - sHoles[hole].par;
}

BOOL RPGolConfig::IsFirstHole() {
    return GetHoleIndex() == 0;
}

int RPGolConfig::GetHoleIndex() {
    return spInstance->mHole - GetFirstHole();
}

bool RPGolConfig::IsDebugMode() {
    return sDebugMode;
}

void RPGolConfig::OffsetMapPos(RPGolVec3* pPos) {
    const RPGolHole& rHole = sHoles[spInstance->mHole];
    pPos->x += rHole.mapX;
    pPos->z += rHole.mapZ;
}

void RPGolConfig::OffsetMapAngle(f32* pAngle) {
    *pAngle += sHoles[spInstance->mHole].mapAngle;
}

void RPGolConfig::LoadResource() {}

static inline bool IsZero(const RPGolVec3& rVec) {
    return 0.0f == rVec.x && 0.0f == rVec.y && 0.0f == rVec.z;
}

const RPGolVec3& RPGolConfig::GetMapTarget() {
    const RPGolVec3& rTarget = sHoles[spInstance->mHole].mapTarget;
    if (IsZero(rTarget)) {
        return RPGolFieldManager::GetInstance()->GetPinPos();
    }
    return rTarget;
}
