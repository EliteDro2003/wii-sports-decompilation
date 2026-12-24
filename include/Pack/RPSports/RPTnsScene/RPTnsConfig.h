#ifndef RP_SPORTS_TNS_CONFIG_H
#define RP_SPORTS_TNS_CONFIG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Settings of the current game
 *
 * @details RPTnsMain creates it with the scene. The mode and the event of
 * RPSportsBaseScene decide which game is played.
 */
class RPTnsConfig {
public:
    enum EGameMode {
        EGameMode_Vs,        //!< Match
        EGameMode_Renzoku,   //!< "Returning Balls"
        EGameMode_Neraiuchi, //!< "Timing Your Swing"
        EGameMode_Kabeuchi,  //!< "Target Practice"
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
        return mSetNum;
    }
    int GetPlayerNum() const {
        return mPlayerNum;
    }

private:
    RPTnsConfig();
    virtual ~RPTnsConfig(); // at 0x8

public:
    int unk4;            // at 0x4, set to 4 and never read
    int mGameMode;       // at 0x8, see EGameMode
    int mSetNum;         // at 0xC, sets in a match, always 1
    BOOL mIsSwingAssist; // at 0x10, never set (see RPTnsCtrlPlayer)
    int unk14;           // at 0x14, set to 0 and never read
    int mRule;           // at 0x18, see ERule
    BOOL mIsPhysical;    // at 0x1C, fitness test. Also TRUE in a match
    int mFieldType;      // at 0x20, see EFieldType
    int mPlayerNum;      // at 0x24, human players
    int unk28;           // at 0x28, set to 0 and never read

private:
    static RPTnsConfig* spInstance;

public:
    // Player that controls each of the four characters (0 for a CPU, else 1-4),
    // then the number of games chosen on the position select screen (0 is the
    // first button, see RPTnsLytPosSelect). Characters 0 and 2 are one team, 1
    // and 3 the other one. This is kept when a game is played again.
    static int sPlayerSelect[cSelectNum];
};

//! @}

#endif
