#ifndef RP_SPORTS_TNS_CONFIG_H
#define RP_SPORTS_TNS_CONFIG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Settings of the current game
 */
class RPTnsConfig {
public:
    enum EGameMode {
        EGameMode_Vs,
        EGameMode_Renzoku,
        EGameMode_Neraiuchi,
        EGameMode_Kabeuchi,
    };

    /**
     * @brief Index of a rule in RPTnsSequenceManager
     */
    enum ERule {
        ERule_Vs = 0,
        ERule_Renzoku = 2,
        ERule_Neraiuchi,
        ERule_Kabeuchi,
    };

    enum EFieldType {
        EFieldType_Stadium,
        EFieldType_Training,
    };

    enum { cSelectNum = 5 };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPTnsConfig* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Resets the rule for the game mode
     */
    void Reset();

    int GetGameMode() const {
        return mGameMode;
    }
    int GetRule() const {
        return mRule;
    }
    int GetFieldType() const {
        return mFieldType;
    }
    int GetSetNum() const {
        return unkC;
    }
    int GetPlayerNum() const {
        return mPlayerNum;
    }

private:
    RPTnsConfig();
    virtual ~RPTnsConfig(); // at 0x8

public:
    int unk4;       // at 0x4
    int mGameMode;  // at 0x8
    int unkC;       // at 0xC, sets in a match
    int unk10;      // at 0x10
    int unk14;      // at 0x14
    int mRule;      // at 0x18
    int unk1C;      // at 0x1C
    int mFieldType; // at 0x20
    int mPlayerNum; // at 0x24
    int unk28;      // at 0x28

private:
    static RPTnsConfig* spInstance;

public:
    // Player that controls each court position (0 for a CPU, else 1-4), then
    // the button chosen on the position select screen (see RPTnsLytPosSelect).
    // This is kept when a game is played again.
    static int sPlayerSelect[cSelectNum];
};

//! @}

#endif
