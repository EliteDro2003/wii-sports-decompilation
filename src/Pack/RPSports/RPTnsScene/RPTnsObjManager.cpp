#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>

#include <Pack/RPSports/RPTnsScene/RPTnsAudience.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDemoCameraCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsNet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPole.h>
#include <Pack/RPSports/RPTnsScene/RPTnsTarget.h>
#include <Pack/RPSports/RPTnsScene/RPTnsWall.h>

RPTnsObjManager::~RPTnsObjManager() {}

/**
 * @brief Creates the objects of the game mode
 */
RPTnsObjManager::RPTnsObjManager() {
    // This also clears mpPole, because the loop runs once too often
    int i = EObj_Max;
    do {
        mpObjs[i] = NULL;
    } while (--i >= 0);

    mpField = NULL;
    mpNets[0] = NULL;
    mpNets[1] = NULL;
    mpNets[2] = NULL;
    mpPole = NULL;
    mpWall = NULL;
    mpTarget = NULL;
    mpAudience = NULL;
    mpDemoCameraCtrl = NULL;

    mpEnableList = new RPTnsList<RPTnsObjBase*>(EObj_Max);

    mpObjs[EObj_Field] = mpField = new RPTnsField();

    switch (RPTnsConfig::GetInstance()->GetGameMode()) {
    case RPTnsConfig::EGameMode_Vs: {
        mpObjs[EObj_Audience] = mpAudience = new RPTnsAudience();
        mpObjs[EObj_DemoCameraCtrl] = mpDemoCameraCtrl =
            new RPTnsDemoCameraCtrl();
        mpObjs[EObj_Net0] = mpNets[0] = new RPTnsNet(0);
        if (RPTnsConfig::GetInstance()->GetFieldType() ==
            RPTnsConfig::EFieldType_Training) {
            mpObjs[EObj_Net1] = mpNets[1] = new RPTnsNet(1);
            mpObjs[EObj_Net2] = mpNets[2] = new RPTnsNet(2);
        }
        break;
    }

    case RPTnsConfig::EGameMode_Renzoku: {
        mpObjs[EObj_Net0] = mpNets[0] = new RPTnsNet(0);
        mpObjs[EObj_Net1] = mpNets[1] = new RPTnsNet(1);
        mpObjs[EObj_Net2] = mpNets[2] = new RPTnsNet(2);
        break;
    }

    case RPTnsConfig::EGameMode_Neraiuchi: {
        mpObjs[EObj_Pole] = mpPole = new RPTnsPole();
        mpObjs[EObj_Net0] = mpNets[0] = new RPTnsNet(0);
        mpObjs[EObj_Net1] = mpNets[1] = new RPTnsNet(1);
        mpObjs[EObj_Net2] = mpNets[2] = new RPTnsNet(2);
        break;
    }

    case RPTnsConfig::EGameMode_Kabeuchi: {
        mpObjs[EObj_Wall] = mpWall = new RPTnsWall();
        mpObjs[EObj_Target] = mpTarget = new RPTnsTarget();
        break;
    }
    }
}

/**
 * @brief Loads the resources of every object
 */
void RPTnsObjManager::LoadResource() {
    int i = EObj_Max - 1;
    do {
        if (mpObjs[i] != NULL) {
            mpObjs[i]->LoadResource();
        }
    } while (--i >= 0);
}

/**
 * @brief Resets every object and marks it as disabled
 *
 * @details The list keeps its objects, and OnDisable is not called.
 * RPTnsSequenceManager clears the list and enables the objects again.
 */
void RPTnsObjManager::Reset() {
    int i = EObj_Max - 1;
    do {
        if (mpObjs[i] != NULL) {
            mpObjs[i]->SetEnable(FALSE);
            mpObjs[i]->Reset();
        }
    } while (--i >= 0);
}

/**
 * @brief Forgets the enabled objects without a call of OnDisable
 */
void RPTnsObjManager::ClearList() {
    mpEnableList->Clear();
}

void RPTnsObjManager::Enable(int obj) {
    if (!mpObjs[obj]->IsEnable() && mpEnableList->PushFront(mpObjs[obj])) {
        mpObjs[obj]->Enable();
    }
}

void RPTnsObjManager::Disable(int obj) {
    if (mpEnableList->Remove(mpObjs[obj])) {
        mpObjs[obj]->Disable();
    }
}

BOOL RPTnsObjManager::IsEnable(int obj) const {
    if (mpObjs[obj] != NULL) {
        return mpObjs[obj]->IsEnable();
    }

    return FALSE;
}

/**
 * @brief Updates the enabled objects once per frame, before the ball steps
 */
void RPTnsObjManager::PreCalc() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->PreCalc();
    }
}

/**
 * @brief Updates the enabled objects for one ball step
 */
void RPTnsObjManager::SubCalc() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->SubCalc();
    }
}

/**
 * @brief Updates the enabled objects once per frame, after the ball steps
 */
void RPTnsObjManager::Calc() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->Calc();
    }
}

/**
 * @brief Updates the enabled objects after the cameras
 */
void RPTnsObjManager::CalcView() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CalcView();
    }
}

/**
 * @brief Updates the models of the enabled objects
 */
void RPTnsObjManager::CalcModel() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CalcModel();
    }
}

void RPTnsObjManager::DrawAfterBall() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->DrawAfterBall();
    }
}

void RPTnsObjManager::DrawLayout() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->DrawLayout();
    }
}

/**
 * @brief Draws the enabled objects, before the balls
 */
void RPTnsObjManager::Draw() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->Draw();
    }
}

/**
 * @brief Collides a ball with every enabled object
 *
 * @param isReal FALSE when the path of the ball is only simulated
 */
void RPTnsObjManager::CollideBall(RPTnsBall* pBall, int isReal) {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CollideBall(pBall, isReal);
    }
}

/**
 * @brief Collides a part of a player with every enabled object
 *
 * @param pMove Movement of the player
 * @param pPos Position on the court of the center of the part
 * @param part RPTnsPlayerMoveWalkBase sends 0 for its mWalkPos, which the
 * player follows, and 1 for the body
 * @param pArg Not NULL when the step is real, NULL when it is only simulated
 * @param radius Radius of the part
 */
void RPTnsObjManager::CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                                    const nw4r::math::VEC3* pPos, int part,
                                    void* pArg, f32 radius) {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CollidePlayer(pMove, pPos, part, pArg, radius);
    }
}
