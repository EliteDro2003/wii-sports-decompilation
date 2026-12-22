#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>

#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>

// TODO: Move these classes to their own headers

class RPTnsPole : public RPTnsObjBase {
public:
    RPTnsPole();

private:
    char unk8[0x3C - 0x8];
};

class RPTnsAudience : public RPTnsObjBase {
public:
    RPTnsAudience();

private:
    char unk8[0x10 - 0x8];
};

class RPTnsWall : public RPTnsObjBase {
public:
    RPTnsWall();

private:
    char unk8[0x1C - 0x8];
};

class RPTnsNet : public RPTnsObjBase {
public:
    RPTnsNet(int index);

private:
    char unk8[0x14 - 0x8];
};

class RPTnsTarget : public RPTnsObjBase {
public:
    RPTnsTarget();

private:
    char unk8[0x1C - 0x8];
};

class RPTnsDemoCameraCtrl : public RPTnsObjBase {
public:
    RPTnsDemoCameraCtrl();

private:
    char unk8[0x2C - 0x8];
};

RPTnsObjManager::~RPTnsObjManager() {}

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

void RPTnsObjManager::LoadResource() {
    int i = EObj_Max - 1;
    do {
        if (mpObjs[i] != NULL) {
            mpObjs[i]->LoadResource();
        }
    } while (--i >= 0);
}

void RPTnsObjManager::Reset() {
    int i = EObj_Max - 1;
    do {
        if (mpObjs[i] != NULL) {
            mpObjs[i]->SetEnable(FALSE);
            mpObjs[i]->Reset();
        }
    } while (--i >= 0);
}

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

void RPTnsObjManager::PreCalc() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->PreCalc();
    }
}

void RPTnsObjManager::SubCalc() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->SubCalc();
    }
}

void RPTnsObjManager::Calc() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->Calc();
    }
}

void RPTnsObjManager::CalcView() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CalcView();
    }
}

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

void RPTnsObjManager::Draw() {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->Draw();
    }
}

void RPTnsObjManager::CollideBall(RPTnsBall* pBall, int arg1) {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CollideBall(pBall, arg1);
    }
}

void RPTnsObjManager::CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                                    const nw4r::math::VEC3* pPos, int part,
                                    void* pArg, f32 radius) {
    RPTnsObjBase* pObj;

    mpEnableList->Rewind();
    while ((pObj = mpEnableList->Next()) != NULL) {
        pObj->CollidePlayer(pMove, pPos, part, pArg, radius);
    }
}
