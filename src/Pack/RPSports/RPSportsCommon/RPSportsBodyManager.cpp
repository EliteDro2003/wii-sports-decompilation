#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <RPSports/RPSportsCommon/RPSportsBodyManager.h>

#include <egg/math.h>

//! Clothes archive
static const char* sClothesFileName = "G3D/clothes.brres";

/**
 * @brief Clothes texture names, by clothes type and sex
 * @details 0 to 3: players 1 to 4. 4: clothes in the favorite color. 5: golf.
 * 6 and 7: baseball teams. 8: boxers. 9: boxing trainer. No use of 10 and 11 is
 * known. 12 and up: picked at random for friends.
 *
 * Female boxers use the body model of the trainer (bodyC1), and so they use the
 * textures of type 9 too.
 */
static const char* sClothesNames[24][RFLSex_All][2] = {
    {{"body_tex00_a", "body_tex00_b"}, {"body_tex00_a", "body_tex00_b"}},
    {{"body_tex01_a", "body_tex01_b"}, {"body_tex01_a", "body_tex01_b"}},
    {{"body_tex02_a", "body_tex02_b"}, {"body_tex02_a", "body_tex02_b"}},
    {{"body_tex03_a", "body_tex03_b"}, {"body_tex03_a", "body_tex03_b"}},
    {{"body_tex04_a", "body_tex04_b"}, {"body_tex04_a", "body_tex04_b"}},
    {{"body_tex05_a", "body_tex05_b"}, {"body_tex05_a", "body_tex05_b"}},
    {{"body_tex06_a", "body_tex06_b"}, {"body_tex06_a", "body_tex06_b"}},
    {{"body_tex07_a", "body_tex07_b"}, {"body_tex07_a", "body_tex07_b"}},
    {{"body_tex08_a", "body_tex08_b"}, {"body_tex09_a", "body_tex09_b"}},
    {{"body_tex09_a", "body_tex09_b"}, {"body_tex09_a", "body_tex09_b"}},
    {{"body_tex10_a", "body_tex10_b"}, {"body_tex10_a", "body_tex10_b"}},
    {{"body_tex11_a", "body_tex11_b"}, {"body_tex11_a", "body_tex11_b"}},
    {{"body_tex50_a", "body_tex50_b"}, {"body_tex50_a", "body_tex50_b"}},
    {{"body_tex51_a", "body_tex51_b"}, {"body_tex51_a", "body_tex51_b"}},
    {{"body_tex52_a", "body_tex52_b"}, {"body_tex52_a", "body_tex52_b"}},
    {{"body_tex53_a", "body_tex53_b"}, {"body_tex53_a", "body_tex53_b"}},
    {{"body_tex54_a", "body_tex54_b"}, {"body_tex54_a", "body_tex54_b"}},
    {{"body_tex55_a", "body_tex55_b"}, {"body_tex55_a", "body_tex55_b"}},
    {{"body_tex56_a", "body_tex56_b"}, {"body_tex56_a", "body_tex56_b"}},
    {{"body_tex57_a", "body_tex57_b"}, {"body_tex57_a", "body_tex57_b"}},
    {{"body_tex58_a", "body_tex58_b"}, {"body_tex58_a", "body_tex58_b"}},
    {{"body_tex59_a", "body_tex59_b"}, {"body_tex59_a", "body_tex59_b"}},
    {{"body_tex60_a", "body_tex60_b"}, {"body_tex60_a", "body_tex60_b"}},
    {{"body_tex61_a", "body_tex61_b"}, {"body_tex61_a", "body_tex61_b"}},
};

/**
 * @brief Body model archives, by body type and sex
 * @details 0: the default, also for audiences. 1: baseball fielders. 2: players
 * in tennis, golf and bowling. 3: baseball batter and pitcher. 7: boxers.
 * 8: boxing trainer. 9: heads of the player select screen. No use of 4 to 6 is
 * known.
 */
static const char* sBodyFileNames[10][RFLSex_All] = {
    {"G3D/ava_bodyA0.brres", "G3D/ava_bodyB0.brres"},
    {"G3D/ava_bodyA0.brres", "G3D/ava_bodyA0.brres"},
    {"G3D/ava_bodyA1.brres", "G3D/ava_bodyB1.brres"},
    {"G3D/ava_bodyA1.brres", "G3D/ava_bodyA1.brres"},
    {"G3D/ava_bodyA2.brres", "G3D/ava_bodyB2.brres"},
    {"G3D/ava_bodyA2.brres", "G3D/ava_bodyA2.brres"},
    {"G3D/ava_bodyA3.brres", "G3D/ava_bodyB3.brres"},
    {"G3D/ava_bodyC0.brres", "G3D/ava_bodyC1.brres"},
    {"G3D/ava_bodyC1.brres", "G3D/ava_bodyC1.brres"},
    {"G3D/ava_bodyE0.brres", "G3D/ava_bodyE0.brres"},
};

const char* RPSportsBodyManager::GetClothesFileName() {
    return sClothesFileName;
}

u16 RPSportsBodyManager::GetBodyModelIndex(u16 /* bodyType */,
                                           RFLSex /* sex */, u32 /* height */,
                                           u32 /* build */) {
    return 0;
}

u16 RPSportsBodyManager::GetFriendClothesIndexRange() {
    return 24 - FRIEND_CLOTHES_START;
}

u16 RPSportsBodyManager::GetFriendClothesStartIndex() {
    return FRIEND_CLOTHES_START;
}

RPSportsBodyManager::RPSportsBodyManager() {}

RPSportsBodyManager::~RPSportsBodyManager() {}

const char* RPSportsBodyManager::GetBodyFileName(u16 bodyType, RFLSex sex) {
    return sBodyFileNames[bodyType][sex];
}

/**
 * @brief Gets the names of the two textures of the clothes
 *
 * @param clothesType Clothes type
 * @param sex Sex of the Mii
 * @param[out] ppNameA First texture name
 * @param[out] ppNameB Second texture name
 */
void RPSportsBodyManager::GetClothesName(u16 clothesType, RFLSex sex,
                                         const char** ppNameA,
                                         const char** ppNameB) {
    *ppNameA = sClothesNames[clothesType][sex][0];
    *ppNameB = sClothesNames[clothesType][sex][1];
}

/**
 * @brief Gets the world matrix of the joint that holds the head
 *
 * @param pBodyModel Body model
 * @param[out] pMtx World matrix, without the scale of the model
 */
void RPSportsBodyManager::GetHeadJointMtx(u16 /* bodyType */,
                                          RPGrpModel* pBodyModel,
                                          EGG::Matrix34f* pMtx) {
    RPSysKokeshiManager* pManager = RPSysKokeshiManager::GetInstance();

    u16 joint = pBodyModel->GetJointIndex("head_set");
    pBodyModel->GetWorldMtx(joint, pMtx);
    pManager->GetModelBaseScaleInvalidatedMtx(pMtx, pBodyModel, pMtx);
}

/**
 * @brief Gets the world matrix of the joint that holds the left hand
 * @details The joint has another name in the models of body types 0 and 1.
 *
 * @param bodyType Body type
 * @param pBodyModel Body model
 * @param[out] pMtx World matrix, without the scale of the model
 */
void RPSportsBodyManager::GetLeftHandJointMtx(u16 bodyType,
                                              RPGrpModel* pBodyModel,
                                              EGG::Matrix34f* pMtx) {
    RPSysKokeshiManager* pManager = RPSysKokeshiManager::GetInstance();
    u16 joint;

    switch (bodyType) {
    case 0:
    case 1: {
        joint = pBodyModel->GetJointIndex("hand_l");
        break;
    }
    default: {
        joint = pBodyModel->GetJointIndex("wrist_l");
        break;
    }
    }

    pBodyModel->GetWorldMtx(joint, pMtx);
    pManager->GetModelBaseScaleInvalidatedMtx(pMtx, pBodyModel, pMtx);
}

/**
 * @brief Gets the world matrix of the joint that holds the right hand
 * @details The joint has another name in the models of body types 0 and 1.
 *
 * @param bodyType Body type
 * @param pBodyModel Body model
 * @param[out] pMtx World matrix, without the scale of the model
 */
void RPSportsBodyManager::GetRightHandJointMtx(u16 bodyType,
                                              RPGrpModel* pBodyModel,
                                              EGG::Matrix34f* pMtx) {
    RPSysKokeshiManager* pManager = RPSysKokeshiManager::GetInstance();
    u16 joint;

    switch (bodyType) {
    case 0:
    case 1: {
        joint = pBodyModel->GetJointIndex("hand_r");
        break;
    }
    default: {
        joint = pBodyModel->GetJointIndex("wrist_r");
        break;
    }
    }

    pBodyModel->GetWorldMtx(joint, pMtx);
    pManager->GetModelBaseScaleInvalidatedMtx(pMtx, pBodyModel, pMtx);
}

const u16 RPSportsBodyManager::FRIEND_CLOTHES_START = 12;
