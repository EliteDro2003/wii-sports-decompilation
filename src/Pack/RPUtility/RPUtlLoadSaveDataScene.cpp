#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Prepares the sequence and turns saving on
 */
void RPUtlLoadSaveDataScene::InitLoadSaveData() {
    mpSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);
    mpSystemWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);
    mGameName = 0;
    mpSaveDataMgr->setSaveDisable(false);
}

/**
 * @brief Does nothing. The title scene calls it first in LoadResource
 */
void RPUtlLoadSaveDataScene::fn_801CCB48() {}

/**
 * @brief Does nothing. The title scene calls it first in Reset
 */
void RPUtlLoadSaveDataScene::fn_801CCB44() {}

/**
 * @brief Updates the current state
 */
void RPUtlLoadSaveDataScene::UpdateState() {
    // The states of the derived class have no case here
    switch (mState) {
    case ELoadState_CheckKokeshi: {
        CalcCheckKokeshi();
        break;
    }
    case ELoadState_CheckFile: {
        CalcCheckFile();
        break;
    }
    case ELoadState_LoadFile: {
        CalcLoadFile();
        break;
    }
    case ELoadState_CheckData: {
        CalcCheckData();
        break;
    }
    case ELoadState_Ready: {
        CalcReady();
        break;
    }
    case ELoadState_CheckMemory: {
        CalcCheckMemory();
        break;
    }
    case ELoadState_AskCreate: {
        CalcAskCreate();
        break;
    }
    case ELoadState_CreateFile: {
        CalcCreateFile();
        break;
    }
    case ELoadState_Created: {
        CalcCreated();
        break;
    }
    case ELoadState_MiiError: {
        CalcMiiError();
        break;
    }
    case ELoadState_MemoryError: {
        CalcMemoryError();
        break;
    }
    case ELoadState_NoBlocks: {
        CalcNoBlocks();
        break;
    }
    case ELoadState_NoFiles: {
        CalcNoFiles();
        break;
    }
    case ELoadState_AskNoSave: {
        CalcAskNoSave();
        break;
    }
    case ELoadState_AskFormat: {
        CalcAskFormat();
        break;
    }
    case ELoadState_BusyError: {
        CalcBusyError();
        break;
    }
    case ELoadState_ReturnToMenu: {
        CalcReturnToMenu();
        break;
    }
    }
}

/**
 * @brief Does nothing. The title scene calls it first in UserDraw
 */
void RPUtlLoadSaveDataScene::fn_801CCA08() {}

/**
 * @brief Does nothing. The title scene calls it last in Exit
 */
void RPUtlLoadSaveDataScene::fn_801CCA04() {}

/**
 * @brief Starts the sequence
 */
void RPUtlLoadSaveDataScene::StartState() {
    EnterCheckKokeshi();
}

/**
 * @brief Starts to check the result of the Mii data load
 */
void RPUtlLoadSaveDataScene::EnterCheckKokeshi() {
    mState = ELoadState_CheckKokeshi;
}

/**
 * @brief Starts to look for the save file
 */
void RPUtlLoadSaveDataScene::EnterCheckFile() {
    mState = ELoadState_CheckFile;
    mpSaveDataMgr->existPackFileAsync();
}

/**
 * @brief Starts to load the save file
 */
void RPUtlLoadSaveDataScene::EnterLoadFile() {
    mState = ELoadState_LoadFile;
    mpSaveDataMgr->loadAsync();
}

/**
 * @brief Starts to check the loaded data
 */
void RPUtlLoadSaveDataScene::EnterCheckData() {
    mState = ELoadState_CheckData;
}

/**
 * @brief Ends the sequence. The derived class continues.
 */
void RPUtlLoadSaveDataScene::EnterReady() {
    mState = ELoadState_Ready;
}

/**
 * @brief Starts to look for enough free system memory for a save file
 */
void RPUtlLoadSaveDataScene::EnterCheckMemory() {
    mState = ELoadState_CheckMemory;
    mpSaveDataMgr->existNandMemoryAsync();
}

/**
 * @brief Asks whether to create a save file
 */
void RPUtlLoadSaveDataScene::EnterAskCreate() {
    mState = ELoadState_AskCreate;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0x69,
                                    NULL, 1, mGameName);
}

/**
 * @brief Deletes any old save file and starts to create a new one
 */
void RPUtlLoadSaveDataScene::EnterCreateFile() {
    mState = ELoadState_CreateFile;

    if (mpSaveDataMgr->existPackFileSync() &&
        mpSaveDataMgr->isPackFileExist()) {
        mpSaveDataMgr->deletePackFileSync();
    }

    mpSaveDataMgr->createPackFileAsync();
}

/**
 * @brief Tells that the save file has been created
 */
void RPUtlLoadSaveDataScene::EnterCreated() {
    mState = ELoadState_Created;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0x6B,
                                    NULL, 0);
}

/**
 * @brief Tells that the Mii data could not be loaded
 */
void RPUtlLoadSaveDataScene::EnterMiiError() {
    mState = ELoadState_MiiError;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0xA0, NULL, 0);
}

/**
 * @brief Tells that the system memory is corrupted and asks whether to continue
 * without saving
 */
void RPUtlLoadSaveDataScene::EnterMemoryError() {
    mState = ELoadState_MemoryError;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x35, NULL, 0);
}

/**
 * @brief Tells that the system memory does not have enough free blocks and asks
 * whether to open the data management screen
 */
void RPUtlLoadSaveDataScene::EnterNoBlocks() {
    wchar_t buffer[16];

    mState = ELoadState_NoBlocks;
    RPSysStringUtility::GetStringHalfSizeNumber(
        mpSaveDataMgr->getUserBlockSize(), buffer, 16, false);
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x68, NULL, 1, buffer);
}

/**
 * @brief Tells that the system memory has too many files and asks whether to
 * open the data management screen
 */
void RPUtlLoadSaveDataScene::EnterNoFiles() {
    wchar_t buffer[16];

    mState = ELoadState_NoFiles;
    RPSysStringUtility::GetStringHalfSizeNumber(
        mpSaveDataMgr->getSaveFileNum(), buffer, 16, false);
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x6E, NULL, 1, buffer);
}

/**
 * @brief Asks whether to continue without saving
 */
void RPUtlLoadSaveDataScene::EnterAskNoSave() {
    mState = ELoadState_AskNoSave;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x65, NULL, 0);
}

/**
 * @brief Tells that the save file is corrupted and asks whether to format it
 */
void RPUtlLoadSaveDataScene::EnterAskFormat() {
    mState = ELoadState_AskFormat;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0x64, NULL, 0);
}

/**
 * @brief Tells that the saved data could not be loaded
 */
void RPUtlLoadSaveDataScene::EnterBusyError() {
    mState = ELoadState_BusyError;
    mpSystemWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR,
                                    0xAA, NULL, 0);
}

/**
 * @brief Starts to return to the Wii Menu
 */
void RPUtlLoadSaveDataScene::EnterReturnToMenu() {
    mState = ELoadState_ReturnToMenu;
}

/**
 * @brief Continues if the Mii data is loaded, or tells that something failed
 */
void RPUtlLoadSaveDataScene::CalcCheckKokeshi() {
    switch (RP_GET_INSTANCE(RPSysKokeshiManager)->GetLoadResult()) {
    case RPSysKokeshiManager::cLoadResult_Success: {
        EnterCheckFile();
        break;
    }
    case RPSysKokeshiManager::cLoadResult_Fail: {
        EnterMiiError();
        break;
    }
    case RPSysKokeshiManager::cLoadResult_Busy: {
        EnterBusyError();
        break;
    }
    }
}

/**
 * @brief Loads the save file, or checks the memory if there is no file
 */
void RPUtlLoadSaveDataScene::CalcCheckFile() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isPackFileExist()) {
        EnterLoadFile();
    } else if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            EnterBusyError();
        } else if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_CORRUPT) {
            EnterMemoryError();
        } else {
            EnterAskFormat();
        }
    } else {
        EnterCheckMemory();
    }
}

/**
 * @brief Continues once the save file is loaded
 */
void RPUtlLoadSaveDataScene::CalcLoadFile() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            EnterBusyError();
        } else if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_CORRUPT) {
            EnterMemoryError();
        } else {
            EnterAskFormat();
        }
    } else {
        EnterCheckData();
    }
}

/**
 * @brief Offers to format the save file if its data is broken
 */
void RPUtlLoadSaveDataScene::CalcCheckData() {
    if (mpSaveDataMgr->isSaveFileBroken()) {
        EnterAskFormat();
    } else {
        EnterReady();
    }
}

/**
 * @brief Offers to create a save file if there is enough memory
 */
void RPUtlLoadSaveDataScene::CalcCheckMemory() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isNandMemoryExist()) {
        EnterAskCreate();
    } else if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            EnterBusyError();
        } else {
            EnterMemoryError();
        }
    } else if ((mpSaveDataMgr->getNandCheckAnswer() &
                NAND_CHECK_TOO_MANY_APP_BLOCKS) ||
               (mpSaveDataMgr->getNandCheckAnswer() &
                NAND_CHECK_TOO_MANY_USER_BLOCKS)) {
        EnterNoBlocks();
    } else {
        EnterNoFiles();
    }
}

/**
 * @brief Creates the save file if the answer is yes
 */
void RPUtlLoadSaveDataScene::CalcAskCreate() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        EnterCreateFile();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        EnterAskNoSave();
        break;
    }
    }
}

/**
 * @brief Continues once the save file is created
 */
void RPUtlLoadSaveDataScene::CalcCreateFile() {
    if (!mpSaveDataMgr->isNandAccessFinish()) {
        return;
    }

    if (mpSaveDataMgr->isPackFileExist()) {
        EnterCreated();
    } else if (mpSaveDataMgr->isErrorOccured()) {
        if (mpSaveDataMgr->getErrorCode() == NAND_RESULT_BUSY) {
            EnterBusyError();
        } else {
            EnterMemoryError();
        }
    } else {
        EnterMemoryError();
    }
}

/**
 * @brief Ends the sequence once the window is closed
 */
void RPUtlLoadSaveDataScene::CalcCreated() {
    if (mpSystemWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
        EnterReady();
    }
}

/**
 * @brief Returns to the Wii Menu once the window is closed
 */
void RPUtlLoadSaveDataScene::CalcMiiError() {
    if (mpSystemWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
        EnterReturnToMenu();
    }
}

/**
 * @brief Turns saving off if the answer is yes, or returns to the Wii Menu
 */
void RPUtlLoadSaveDataScene::CalcMemoryError() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        mpSaveDataMgr->setSaveDisable(true);
        EnterReady();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        EnterReturnToMenu();
        break;
    }
    }
}

/**
 * @brief Returns to the Wii Menu, or asks whether to continue without saving
 */
void RPUtlLoadSaveDataScene::CalcNoBlocks() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        EnterReturnToMenu();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        EnterAskNoSave();
        break;
    }
    }
}

/**
 * @brief Returns to the Wii Menu, or asks whether to continue without saving
 */
void RPUtlLoadSaveDataScene::CalcNoFiles() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        EnterReturnToMenu();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        EnterAskNoSave();
        break;
    }
    }
}

/**
 * @brief Turns saving off if the answer is yes, or returns to the Wii Menu
 */
void RPUtlLoadSaveDataScene::CalcAskNoSave() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        mpSaveDataMgr->setSaveDisable(true);
        EnterReady();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        EnterReturnToMenu();
        break;
    }
    }
}

/**
 * @brief Creates a new save file if the answer is yes
 */
void RPUtlLoadSaveDataScene::CalcAskFormat() {
    switch (mpSystemWinMgr->getResult()) {
    case RPSysSystemWinMgr::RESULT_YES: {
        EnterCreateFile();
        break;
    }
    case RPSysSystemWinMgr::RESULT_NO: {
        EnterAskNoSave();
        break;
    }
    }
}

/**
 * @brief Returns to the Wii Menu once the window is closed
 */
void RPUtlLoadSaveDataScene::CalcBusyError() {
    if (mpSystemWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
        EnterReturnToMenu();
    }
}

/**
 * @brief Returns to the Wii Menu
 */
void RPUtlLoadSaveDataScene::CalcReturnToMenu() {
    RP_GET_INSTANCE(RPSysSceneMgr)->returnToMenu(false);
}
