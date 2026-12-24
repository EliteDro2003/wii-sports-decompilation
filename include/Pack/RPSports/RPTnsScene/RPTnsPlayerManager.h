#ifndef RP_SPORTS_TNS_PLAYER_MANAGER_H
#define RP_SPORTS_TNS_PLAYER_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysKokeshiIcon;
class RPTnsAvatarBase;
class RPTnsBall;
class RPTnsCtrl;
class RPTnsCtrlCpuTrainer;
class RPTnsMiiManager;
class RPTnsPlayer;
class RPTnsPlayerData;
class RPTnsPlayerMoveBase;
class RPTnsPlayerMoveSelect;
class RPTnsPlayerMoveTraining;
class RPTnsSwing;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the four players and of the parts that they use
 *
 * @details RPTnsMain has one. Each player has its own controls, movements and
 * swing. Setup and the Set functions choose which of them the player uses, and
 * which avatar and data it gets from RPTnsMiiManager.
 *
 * A player that is not active is not updated or drawn. The training games turn
 * off the ones that they do not need.
 */
class RPTnsPlayerManager : public RP_DEBUG_STUB_2 {
public:
    enum { cPlayerNum = 4, cDataNum = 18 };

    /**
     * @brief Index of an avatar, its data and its icons
     *
     * @details The CPUs are the ones of RPTnsMiiManager.
     */
    enum EData {
        EData_None,         //!< Shade: no human chose this place
        EData_Player,       //!< Players 1 to 4
        EData_Cpu0 = 5,     //!< CPUs 0 to 3
        EData_NextCpu0 = 9, //!< RPTnsMiiManager::GetNextCpu of CPUs 0 to 3
        EData_Cpu4 = 13,    //!< CPUs 4 to 7
        EData_Trainer = 17, //!< RPTnsMiiManager::cTrainer
    };

    enum ECtrl {
        ECtrl_Cpu,
        ECtrl_Player,
        ECtrl_CpuTrainer,

        ECtrl_Max
    };

    enum EMove {
        EMove_Normal,
        EMove_Training,
        EMove_Fixed,
        EMove_Kabeuchi, //!< Wall practice
        EMove_Select,   //!< Position select
        EMove_GameSet,  //!< End of a match

        EMove_Max
    };

public:
    RPTnsPlayerManager();
    virtual ~RPTnsPlayerManager(); // at 0x8

    void LoadResource();
    void Reset();
    void SaveSelect();

    void PreCalc();
    void SubCalc();
    void Calc();
    void CalcModel();
    void DrawShadow();
    void StartPoint();

    void Setup(int player, int data, int ctrl, int move);
    void SetPlayerData(int player, int data);
    void SetCtrl(int player, int ctrl);
    void SetMove(int player, int move);
    void SetActive(int player, BOOL active);

    // These work on every active player
    void SetMoveMode(int mode);
    void AddBall(RPTnsBall* pBall);
    void RemoveBall(RPTnsBall* pBall, BOOL isKeep);
    void SetFlag(u32 flag);
    void ClearFlag(u32 flag);

    RPSysKokeshiIcon* GetIcon(int player) const;
    RPSysKokeshiIcon* GetColorIcon(int player) const;

    RPTnsPlayer* GetPlayer(int player) const {
        return mpPlayers[player];
    }

public:
    RPTnsPlayer* mpPlayers[cPlayerNum];                     // at 0x4
    RPTnsMiiManager* mpMiiManager;                          // at 0x14
    RPTnsAvatarBase* mpAvatars[cPlayerNum][cDataNum];       // at 0x18
    RPTnsCtrl* mpCtrls[cPlayerNum][ECtrl_Max];              // at 0x138
    RPTnsPlayerMoveBase* mpMoves[cPlayerNum][EMove_Max];    // at 0x168
    RPTnsSwing* mpSwings[cPlayerNum];                       // at 0x1C8
    RPTnsCtrlCpuTrainer* mpCtrlCpuTrainers[cPlayerNum];     // at 0x1D8
    RPTnsPlayerMoveSelect* mpMoveSelects[cPlayerNum];       // at 0x1E8
    RPTnsPlayerMoveTraining* mpMoveTrainings[cPlayerNum];   // at 0x1F8
    RPSysKokeshiIcon* mpIcons[cDataNum];                    // at 0x208
    RPSysKokeshiIcon* mpColorIcons[cDataNum];               // at 0x250
    RPTnsPlayerData* mpDatas[cDataNum];                     // at 0x298
    char unk2E0[0x304 - 0x2E0];                             // nothing uses this
};

//! @}

#endif
