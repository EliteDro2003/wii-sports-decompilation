#ifndef RP_UTILITY_LOAD_SAVE_DATA_SCENE_H
#define RP_UTILITY_LOAD_SAVE_DATA_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

// Forward declarations
class RPSysSaveDataMgr;
class RPSysSystemWinMgr;

/**
 * @brief Base class for scenes which need to load the save file
 * @note No official symbols exist for this class's members. Virtual
 * functions are named after their vtable offsets.
 */
class RPUtlLoadSaveDataScene : public RPSysScene {
public:
    virtual void UserDraw(); // at 0x5C

    // Enter a state. Each one sets mState and opens a window or starts a
    // NAND task.
    virtual void VF_0x60(); // at 0x60
    virtual void VF_0x64(); // at 0x64
    virtual void VF_0x68(); // at 0x68
    virtual void VF_0x6C(); // at 0x6C
    virtual void VF_0x70(); // at 0x70
    virtual void VF_0x74(); // at 0x74
    virtual void VF_0x78(); // at 0x78
    virtual void VF_0x7C(); // at 0x7C
    virtual void VF_0x80(); // at 0x80
    virtual void VF_0x84(); // at 0x84
    virtual void VF_0x88(); // at 0x88
    virtual void VF_0x8C(); // at 0x8C
    virtual void VF_0x90(); // at 0x90
    virtual void VF_0x94(); // at 0x94
    virtual void VF_0x98(); // at 0x98
    virtual void VF_0x9C(); // at 0x9C
    virtual void VF_0xA0(); // at 0xA0

    // Update a state. Called through UpdateState for the current mState.
    virtual void VF_0xA4(); // at 0xA4
    virtual void VF_0xA8(); // at 0xA8
    virtual void VF_0xAC(); // at 0xAC
    virtual void VF_0xB0(); // at 0xB0
    virtual void VF_0xB4() = 0; // at 0xB4
    virtual void VF_0xB8(); // at 0xB8
    virtual void VF_0xBC(); // at 0xBC
    virtual void VF_0xC0(); // at 0xC0
    virtual void VF_0xC4(); // at 0xC4
    virtual void VF_0xC8(); // at 0xC8
    virtual void VF_0xCC(); // at 0xCC
    virtual void VF_0xD0(); // at 0xD0
    virtual void VF_0xD4(); // at 0xD4
    virtual void VF_0xD8(); // at 0xD8
    virtual void VF_0xDC(); // at 0xDC
    virtual void VF_0xE0(); // at 0xE0
    virtual void VF_0xE4(); // at 0xE4

    void InitLoadSaveData();
    void fn_801CCB44();
    void fn_801CCB48();
    void UpdateState();
    void fn_801CCA04();
    void fn_801CCA08();
    void StartState();

protected:
    u32 mState;                        // at 0x44
    u32 unk48;                         // at 0x48
    RPSysSaveDataMgr* mpSaveDataMgr;   // at 0x4C
    RPSysSystemWinMgr* mpSystemWinMgr; // at 0x50
};

#endif
