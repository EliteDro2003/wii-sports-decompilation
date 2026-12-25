#ifndef RP_UTILITY_LOAD_SAVE_DATA_SCENE_H
#define RP_UTILITY_LOAD_SAVE_DATA_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

// Forward declarations
class RPSysSaveDataMgr;
class RPSysSystemWinMgr;

/**
 * @brief Base class for scenes which need to load the save file
 * @details StartState starts a sequence of states that loads the save file or
 * creates one. It asks the player when something is wrong. Without problems it
 * ends in ELoadState_Ready. The derived class then changes the scene.
 * @note No official symbols exist for this class's members. Names are guesses.
 */
class RPUtlLoadSaveDataScene : public RPSysScene {
protected:
    /**
     * @brief State of the sequence. The derived class can add its own states
     * after these.
     */
    enum ELoadState {
        ELoadState_CheckKokeshi, //!< Checking the result of the Mii data load
        ELoadState_CheckFile,    //!< Looking for the save file
        ELoadState_LoadFile,     //!< Loading the save file
        ELoadState_CheckData,    //!< Checking the loaded data
        ELoadState_Ready,        //!< Done. The derived class continues.
        ELoadState_CheckMemory,  //!< Looking for free system memory
        ELoadState_AskCreate,    //!< Asking whether to create a save file
        ELoadState_CreateFile,   //!< Creating the save file
        ELoadState_Created,      //!< Telling that the save file is created
        ELoadState_MiiError,     //!< Telling that the Mii data did not load
        ELoadState_MemoryError,  //!< Telling that the memory is corrupted
        ELoadState_NoBlocks,     //!< Telling that there are not enough blocks
        ELoadState_NoFiles,      //!< Telling that there are too many files
        ELoadState_AskNoSave,    //!< Asking whether to go on without saving
        ELoadState_AskFormat,    //!< Asking whether to format a corrupted file
        ELoadState_BusyError,    //!< Telling that the data cannot be loaded now
        ELoadState_ReturnToMenu, //!< Returning to the Wii Menu
    };

public:
    virtual void UserDraw(); // at 0x5C

    // Enter a state. Some also open a window or start a NAND task.
    virtual void EnterCheckKokeshi(); // at 0x60
    virtual void EnterCheckFile();    // at 0x64
    virtual void EnterLoadFile();     // at 0x68
    virtual void EnterCheckData();    // at 0x6C
    virtual void EnterReady();        // at 0x70
    virtual void EnterCheckMemory();  // at 0x74
    virtual void EnterAskCreate();    // at 0x78
    virtual void EnterCreateFile();   // at 0x7C
    virtual void EnterCreated();      // at 0x80
    virtual void EnterMiiError();     // at 0x84
    virtual void EnterMemoryError();  // at 0x88
    virtual void EnterNoBlocks();     // at 0x8C
    virtual void EnterNoFiles();      // at 0x90
    virtual void EnterAskNoSave();    // at 0x94
    virtual void EnterAskFormat();    // at 0x98
    virtual void EnterBusyError();    // at 0x9C
    virtual void EnterReturnToMenu(); // at 0xA0

    // Update a state. UpdateState calls the one of the current state.
    virtual void CalcCheckKokeshi(); // at 0xA4
    virtual void CalcCheckFile();    // at 0xA8
    virtual void CalcLoadFile();     // at 0xAC
    virtual void CalcCheckData();    // at 0xB0
    virtual void CalcReady() = 0;    // at 0xB4
    virtual void CalcCheckMemory();  // at 0xB8
    virtual void CalcAskCreate();    // at 0xBC
    virtual void CalcCreateFile();   // at 0xC0
    virtual void CalcCreated();      // at 0xC4
    virtual void CalcMiiError();     // at 0xC8
    virtual void CalcMemoryError();  // at 0xCC
    virtual void CalcNoBlocks();     // at 0xD0
    virtual void CalcNoFiles();      // at 0xD4
    virtual void CalcAskNoSave();    // at 0xD8
    virtual void CalcAskFormat();    // at 0xDC
    virtual void CalcBusyError();    // at 0xE0
    virtual void CalcReturnToMenu(); // at 0xE4

    void InitLoadSaveData();
    void fn_801CCB44(); // Empty. The title scene calls it from Reset.
    void fn_801CCB48(); // Empty. The title scene calls it from LoadResource.
    void UpdateState();
    void fn_801CCA04(); // Empty. The title scene calls it from Exit.
    void fn_801CCA08(); // Empty. The title scene calls it from UserDraw.
    void StartState();

protected:
    u32 mState;    // at 0x44, ELoadState or a state of the derived class
    u32 mGameName; // at 0x48, pointer to the wide string in the question of
                   // EnterAskCreate
    RPSysSaveDataMgr* mpSaveDataMgr;   // at 0x4C
    RPSysSystemWinMgr* mpSystemWinMgr; // at 0x50
};

#endif
