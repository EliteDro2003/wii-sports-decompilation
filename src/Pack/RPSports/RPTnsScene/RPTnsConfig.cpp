#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>

#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core/eggController.h>

#include <revolution/WPAD.h>

/**
 * @brief Tests whether a controller holds the button that picks the training
 * court for a match
 */
static inline bool IsDown(int chan) {
    return EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
        WPAD_BUTTON_2);
}

RPTnsConfig* RPTnsConfig::spInstance;
int RPTnsConfig::sPlayerSelect[cSelectNum];

void RPTnsConfig::CreateInstance() {
    spInstance = new RPTnsConfig();
}

void RPTnsConfig::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Picks the game, the court and who controls the characters
 */
RPTnsConfig::RPTnsConfig()
    : unk4(4),
      mGameMode(EGameMode_Vs),
      mSetNum(1),
      mIsSwingAssist(FALSE),
      unk14(0),
      mRule(ERule_Vs),
      mIsPhysical(TRUE),
      mPlayerNum(4),
      unk28(0) {
    // Game mode. A training event and a fitness test event share it
    if (RPSportsBaseScene::GetInstance()->GetMode() ==
        RPSportsBaseScene::EMode_Normal) {
        mGameMode = EGameMode_Vs;
    } else {
        switch (RPSportsBaseScene::GetInstance()->GetMode()) {
        case RPSportsBaseScene::EMode_Training: {
            mIsPhysical = FALSE;
            break;
        }

        case RPSportsBaseScene::EMode_Physical: {
            mIsPhysical = TRUE;
            break;
        }
        }

        switch (RPSportsBaseScene::GetInstance()->GetLevel()) {
        case RPSportsBaseScene::ELevel_0: {
            mGameMode = EGameMode_Renzoku;
            break;
        }

        case RPSportsBaseScene::ELevel_1: {
            mGameMode = EGameMode_Neraiuchi;
            break;
        }

        case RPSportsBaseScene::ELevel_2: {
            mGameMode = EGameMode_Kabeuchi;
            break;
        }
        }
    }

    // Court. A match takes the stadium, unless someone holds the 2 Button
    switch (mGameMode) {
    case EGameMode_Renzoku:
    case EGameMode_Neraiuchi:
    case EGameMode_Kabeuchi: {
        mFieldType = EFieldType_Training;
        break;
    }

    case EGameMode_Vs: {
        if (IsDown(0) | IsDown(1) | IsDown(2) | IsDown(3)) {
            mFieldType = EFieldType_Training;
        } else {
            mFieldType = EFieldType_Stadium;
        }
        break;
    }
    }

    mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();

    // First choice for the position select. When Tennis starts Tennis again,
    // the last choice stays
    if (RPSportsBaseScene::GetInstance()->getCreatorSceneID() !=
        RPSysSceneCreator::ESceneID_RPTnsScene) {
        sPlayerSelect[0] = 0;
        sPlayerSelect[1] = 0;
        sPlayerSelect[2] = 0;
        sPlayerSelect[3] = 0;
        sPlayerSelect[4] = 0;

        switch (mPlayerNum) {
        case 1: {
            sPlayerSelect[0] = 1;
            sPlayerSelect[2] = 1;
            break;
        }

        case 2: {
            sPlayerSelect[0] = 1;
            sPlayerSelect[1] = 2;
            sPlayerSelect[2] = 1;
            sPlayerSelect[3] = 2;
            break;
        }

        case 3: {
            sPlayerSelect[0] = 1;
            sPlayerSelect[1] = 2;
            sPlayerSelect[2] = 1;
            sPlayerSelect[3] = 3;
            break;
        }

        case 4: {
            sPlayerSelect[0] = 1;
            sPlayerSelect[1] = 2;
            sPlayerSelect[2] = 4;
            sPlayerSelect[3] = 3;
            break;
        }
        }
    }
}

RPTnsConfig::~RPTnsConfig() {}

/**
 * @brief Picks the rule for the game mode
 */
void RPTnsConfig::Reset() {
    switch (mGameMode) {
    case EGameMode_Vs: {
        mRule = ERule_Vs;
        break;
    }

    case EGameMode_Renzoku: {
        mRule = ERule_Renzoku;
        break;
    }

    case EGameMode_Neraiuchi: {
        mRule = ERule_Neraiuchi;
        break;
    }

    case EGameMode_Kabeuchi: {
        mRule = ERule_Kabeuchi;
        break;
    }
    }
}
