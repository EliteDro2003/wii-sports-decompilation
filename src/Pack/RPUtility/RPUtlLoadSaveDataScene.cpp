#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

void RPUtlLoadSaveDataScene::InitLoadSaveData() {
    mpSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);
    mpSystemWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);
    unk48 = 0;
    mpSaveDataMgr->setSaveDisable(false);
}

void RPUtlLoadSaveDataScene::fn_801CCB48() {}

void RPUtlLoadSaveDataScene::fn_801CCB44() {}

void RPUtlLoadSaveDataScene::UpdateState() {
    switch (mState) {
    case 0: {
        VF_0xA4();
        break;
    }
    case 1: {
        VF_0xA8();
        break;
    }
    case 2: {
        VF_0xAC();
        break;
    }
    case 3: {
        VF_0xB0();
        break;
    }
    case 4: {
        VF_0xB4();
        break;
    }
    case 5: {
        VF_0xB8();
        break;
    }
    case 6: {
        VF_0xBC();
        break;
    }
    case 7: {
        VF_0xC0();
        break;
    }
    case 8: {
        VF_0xC4();
        break;
    }
    case 9: {
        VF_0xC8();
        break;
    }
    case 10: {
        VF_0xCC();
        break;
    }
    case 11: {
        VF_0xD0();
        break;
    }
    case 12: {
        VF_0xD4();
        break;
    }
    case 13: {
        VF_0xD8();
        break;
    }
    case 14: {
        VF_0xDC();
        break;
    }
    case 15: {
        VF_0xE0();
        break;
    }
    case 16: {
        VF_0xE4();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::fn_801CCA08() {}

void RPUtlLoadSaveDataScene::fn_801CCA04() {}

void RPUtlLoadSaveDataScene::StartState() {
    VF_0x60();
}

void RPUtlLoadSaveDataScene::VF_0x60() {
    mState = 0;
}

void RPUtlLoadSaveDataScene::VF_0x64() {
    mState = 1;
    mpSaveDataMgr->existPackFileAsync();
}

void RPUtlLoadSaveDataScene::VF_0x68() {
    mState = 2;
    mpSaveDataMgr->loadAsync();
}

void RPUtlLoadSaveDataScene::VF_0x6C() {
    mState = 3;
}

void RPUtlLoadSaveDataScene::VF_0x70() {
    mState = 4;
}

void RPUtlLoadSaveDataScene::VF_0x74() {
    mState = 5;
    mpSaveDataMgr->existNandMemoryAsync();
}

void RPUtlLoadSaveDataScene::VF_0x78() {
    mState = 6;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0x69,
                                    NULL, 1, unk48);
}

void RPUtlLoadSaveDataScene::VF_0x7C() {
    mState = 7;

    if (mpSaveDataMgr->existPackFileSync() &&
        mpSaveDataMgr->isPackFileExist()) {
        mpSaveDataMgr->deletePackFileSync();
    }

    mpSaveDataMgr->createPackFileAsync();
}

void RPUtlLoadSaveDataScene::VF_0x80() {
    mState = 8;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0x6B,
                                    NULL, 0);
}

void RPUtlLoadSaveDataScene::VF_0x84() {
    mState = 9;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0xA0, NULL, 0);
}

void RPUtlLoadSaveDataScene::VF_0x88() {
    mState = 10;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x35, NULL, 0);
}

void RPUtlLoadSaveDataScene::VF_0x8C() {
    wchar_t buffer[16];

    mState = 11;
    RPSysStringUtility::GetStringHalfSizeNumber(
        mpSaveDataMgr->getUserBlockSize(), buffer, 16, false);
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x68, NULL, 1, buffer);
}

void RPUtlLoadSaveDataScene::VF_0x90() {
    wchar_t buffer[16];

    mState = 12;
    RPSysStringUtility::GetStringHalfSizeNumber(
        mpSaveDataMgr->getSaveFileNum(), buffer, 16, false);
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x6E, NULL, 1, buffer);
}

void RPUtlLoadSaveDataScene::VF_0x94() {
    mState = 13;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x65, NULL, 0);
}

void RPUtlLoadSaveDataScene::VF_0x98() {
    mState = 14;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x64, NULL, 0);
}

void RPUtlLoadSaveDataScene::VF_0x9C() {
    mState = 15;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0xAA, NULL, 0);
}

void RPUtlLoadSaveDataScene::VF_0xA0() {
    mState = 16;
}

void RPUtlLoadSaveDataScene::VF_0xA4() {
    switch (RP_GET_INSTANCE(RPSysKokeshiManager)->GetLoadResult()) {
    case 0: {
        VF_0x64();
        break;
    }
    case 1: {
        VF_0x84();
        break;
    }
    case 2: {
        VF_0x9C();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xA8() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isPackFileExist()) {
        VF_0x68();
    } else if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            VF_0x9C();
        } else if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_CORRUPT) {
            VF_0x88();
        } else {
            VF_0x98();
        }
    } else {
        VF_0x74();
    }
}

void RPUtlLoadSaveDataScene::VF_0xAC() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            VF_0x9C();
        } else if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_CORRUPT) {
            VF_0x88();
        } else {
            VF_0x98();
        }
    } else {
        VF_0x6C();
    }
}

void RPUtlLoadSaveDataScene::VF_0xB0() {
    if (mpSaveDataMgr->isSaveFileBroken()) {
        VF_0x98();
    } else {
        VF_0x70();
    }
}

void RPUtlLoadSaveDataScene::VF_0xB8() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isNandMemoryExist()) {
        VF_0x78();
    } else if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            VF_0x9C();
        } else {
            VF_0x88();
        }
    } else if ((mpSaveDataMgr->getNandCheckAnswer() & 1) ||
               (mpSaveDataMgr->getNandCheckAnswer() & 4)) {
        VF_0x8C();
    } else {
        VF_0x90();
    }
}

void RPUtlLoadSaveDataScene::VF_0xBC() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        VF_0x7C();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        VF_0x94();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xC0() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isPackFileExist()) {
        VF_0x80();
    } else if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            VF_0x9C();
        } else {
            VF_0x88();
        }
    } else {
        VF_0x88();
    }
}

void RPUtlLoadSaveDataScene::VF_0xC4() {
    if (mpSystemWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
        VF_0x70();
    }
}

void RPUtlLoadSaveDataScene::VF_0xC8() {
    if (mpSystemWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
        VF_0xA0();
    }
}

void RPUtlLoadSaveDataScene::VF_0xCC() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        mpSaveDataMgr->setSaveDisable(true);
        VF_0x70();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        VF_0xA0();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xD0() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        VF_0xA0();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        VF_0x94();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xD4() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        VF_0xA0();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        VF_0x94();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xD8() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        mpSaveDataMgr->setSaveDisable(true);
        VF_0x70();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        VF_0xA0();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xDC() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        VF_0x7C();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        VF_0x94();
        break;
    }
    }
}

void RPUtlLoadSaveDataScene::VF_0xE0() {
    if (mpSystemWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
        VF_0xA0();
    }
}

void RPUtlLoadSaveDataScene::VF_0xE4() {
    RP_GET_INSTANCE(RPSysSceneMgr)->returnToMenu(false);
}
