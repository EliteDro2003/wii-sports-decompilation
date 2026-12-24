#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>

#include <Pack/RPSports/RPTnsScene/RPTnsAvatar.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlCpu.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlCpuTrainer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMiiManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveFixed.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveGameSet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveKabeuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveNormal.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveTraining.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSwing.h>
#include <egg/gfxe/eggShadowTexture.h>

#include <revolution/GX.h>

/**
 * @brief Destructor
 */
RPTnsPlayerManager::~RPTnsPlayerManager() {}

/**
 * @brief Creates the players and everything that they use
 */
RPTnsPlayerManager::RPTnsPlayerManager() {
    int i = cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer = new RPTnsPlayer(i);
        mpPlayers[i] = pPlayer;

        mpCtrls[i][ECtrl_Cpu] = new RPTnsCtrlCpu();
        mpCtrls[i][ECtrl_Cpu]->mpPlayer = pPlayer;

        mpCtrls[i][ECtrl_Player] = new RPTnsCtrlPlayer();
        mpCtrls[i][ECtrl_Player]->mpPlayer = pPlayer;

        mpCtrlCpuTrainers[i] = new RPTnsCtrlCpuTrainer();
        mpCtrls[i][ECtrl_CpuTrainer] = mpCtrlCpuTrainers[i];
        mpCtrls[i][ECtrl_CpuTrainer]->mpPlayer = pPlayer;

        mpMoves[i][EMove_Normal] = new RPTnsPlayerMoveNormal();
        mpMoves[i][EMove_Normal]->mpPlayer = pPlayer;

        mpMoveTrainings[i] = new RPTnsPlayerMoveTraining();
        mpMoves[i][EMove_Training] = mpMoveTrainings[i];
        mpMoves[i][EMove_Training]->mpPlayer = pPlayer;

        mpMoves[i][EMove_Fixed] = new RPTnsPlayerMoveFixed();
        mpMoves[i][EMove_Fixed]->mpPlayer = pPlayer;

        mpMoves[i][EMove_Kabeuchi] = new RPTnsPlayerMoveKabeuchi();
        mpMoves[i][EMove_Kabeuchi]->mpPlayer = pPlayer;

        mpMoveSelects[i] = new RPTnsPlayerMoveSelect();
        mpMoves[i][EMove_Select] = mpMoveSelects[i];
        mpMoves[i][EMove_Select]->mpPlayer = pPlayer;

        mpMoves[i][EMove_GameSet] = new RPTnsPlayerMoveGameSet();
        mpMoves[i][EMove_GameSet]->mpPlayer = pPlayer;

        mpSwings[i] = new RPTnsSwing();
        mpSwings[i]->mpPlayer = pPlayer;
    } while (--i >= 0);

    mpMiiManager = new RPTnsMiiManager();
}

/**
 * @brief Loads the players and fills the tables of the avatars, the data and
 * the icons
 *
 * @details EData lists the entries of the tables. A CPU can be in a table more
 * than once.
 */
void RPTnsPlayerManager::LoadResource() {
    int i = cPlayerNum - 1;
    do {
        mpPlayers[i]->LoadResource();
    } while (--i >= 0);

    mpMiiManager->LoadResource();

    i = cPlayerNum - 1;
    do {
        RPTnsAvatarBase** ppAvatars = mpAvatars[i];
        ppAvatars[0] = mpMiiManager->GetPlayerAvatar(4, i);
        ppAvatars[1] = mpMiiManager->GetPlayerAvatar(0, i);
        ppAvatars[2] = mpMiiManager->GetPlayerAvatar(1, i);
        ppAvatars[3] = mpMiiManager->GetPlayerAvatar(2, i);
        ppAvatars[4] = mpMiiManager->GetPlayerAvatar(3, i);
        ppAvatars[5] = mpMiiManager->GetCpuAvatar(0);
        ppAvatars[6] = mpMiiManager->GetCpuAvatar(1);
        ppAvatars[7] = mpMiiManager->GetCpuAvatar(2);
        ppAvatars[8] = mpMiiManager->GetCpuAvatar(3);

        RPTnsMiiManager::CpuSet avatar0;
        mpMiiManager->GetNextCpu(&avatar0, 0);
        ppAvatars[9] = avatar0.pAvatar;
        RPTnsMiiManager::CpuSet avatar1;
        mpMiiManager->GetNextCpu(&avatar1, 1);
        ppAvatars[10] = avatar1.pAvatar;
        RPTnsMiiManager::CpuSet avatar2;
        mpMiiManager->GetNextCpu(&avatar2, 2);
        ppAvatars[11] = avatar2.pAvatar;
        RPTnsMiiManager::CpuSet avatar3;
        mpMiiManager->GetNextCpu(&avatar3, 3);
        ppAvatars[12] = avatar3.pAvatar;

        ppAvatars[13] = mpMiiManager->GetCpuAvatar(4);
        ppAvatars[14] = mpMiiManager->GetCpuAvatar(5);
        ppAvatars[15] = mpMiiManager->GetCpuAvatar(6);
        ppAvatars[16] = mpMiiManager->GetCpuAvatar(7);
        ppAvatars[17] = mpMiiManager->GetCpuAvatar(8);
    } while (--i >= 0);

    mpDatas[0] = mpMiiManager->GetPlayerData(4);
    mpDatas[1] = mpMiiManager->GetPlayerData(0);
    mpDatas[2] = mpMiiManager->GetPlayerData(1);
    mpDatas[3] = mpMiiManager->GetPlayerData(2);
    mpDatas[4] = mpMiiManager->GetPlayerData(3);
    mpDatas[5] = mpMiiManager->GetCpuData(0);
    mpDatas[6] = mpMiiManager->GetCpuData(1);
    mpDatas[7] = mpMiiManager->GetCpuData(2);
    mpDatas[8] = mpMiiManager->GetCpuData(3);

    RPTnsMiiManager::CpuSet data0;
    mpMiiManager->GetNextCpu(&data0, 0);
    mpDatas[9] = data0.pData;
    RPTnsMiiManager::CpuSet data1;
    mpMiiManager->GetNextCpu(&data1, 1);
    mpDatas[10] = data1.pData;
    RPTnsMiiManager::CpuSet data2;
    mpMiiManager->GetNextCpu(&data2, 2);
    mpDatas[11] = data2.pData;
    RPTnsMiiManager::CpuSet data3;
    mpMiiManager->GetNextCpu(&data3, 3);
    mpDatas[12] = data3.pData;

    mpDatas[13] = mpMiiManager->GetCpuData(4);
    mpDatas[14] = mpMiiManager->GetCpuData(5);
    mpDatas[15] = mpMiiManager->GetCpuData(6);
    mpDatas[16] = mpMiiManager->GetCpuData(7);
    mpDatas[17] = mpMiiManager->GetCpuData(8);

    // MATCH: The original has an empty loop here
    i = 0;
    do {
    } while (++i <= cDataNum - 1);

    mpIcons[0] = mpMiiManager->GetPlayerIcon(4);
    mpIcons[1] = mpMiiManager->GetPlayerIcon(0);
    mpIcons[2] = mpMiiManager->GetPlayerIcon(1);
    mpIcons[3] = mpMiiManager->GetPlayerIcon(2);
    mpIcons[4] = mpMiiManager->GetPlayerIcon(3);
    mpIcons[5] = mpMiiManager->GetCpuIcon(0);
    mpIcons[6] = mpMiiManager->GetCpuIcon(1);
    mpIcons[7] = mpMiiManager->GetCpuIcon(2);
    mpIcons[8] = mpMiiManager->GetCpuIcon(3);

    RPTnsMiiManager::CpuSet icon0;
    mpMiiManager->GetNextCpu(&icon0, 0);
    mpIcons[9] = icon0.pIcon;
    RPTnsMiiManager::CpuSet icon1;
    mpMiiManager->GetNextCpu(&icon1, 1);
    mpIcons[10] = icon1.pIcon;
    RPTnsMiiManager::CpuSet icon2;
    mpMiiManager->GetNextCpu(&icon2, 2);
    mpIcons[11] = icon2.pIcon;
    RPTnsMiiManager::CpuSet icon3;
    mpMiiManager->GetNextCpu(&icon3, 3);
    mpIcons[12] = icon3.pIcon;

    mpIcons[13] = mpMiiManager->GetCpuIcon(4);
    mpIcons[14] = mpMiiManager->GetCpuIcon(5);
    mpIcons[15] = mpMiiManager->GetCpuIcon(6);
    mpIcons[16] = mpMiiManager->GetCpuIcon(7);
    mpIcons[17] = mpMiiManager->GetCpuIcon(8);

    mpColorIcons[0] = mpMiiManager->GetPlayerColorIcon(4);
    mpColorIcons[1] = mpMiiManager->GetPlayerColorIcon(0);
    mpColorIcons[2] = mpMiiManager->GetPlayerColorIcon(1);
    mpColorIcons[3] = mpMiiManager->GetPlayerColorIcon(2);
    mpColorIcons[4] = mpMiiManager->GetPlayerColorIcon(3);
    mpColorIcons[5] = mpMiiManager->GetCpuColorIcon(0);
    mpColorIcons[6] = mpMiiManager->GetCpuColorIcon(1);
    mpColorIcons[7] = mpMiiManager->GetCpuColorIcon(2);
    mpColorIcons[8] = mpMiiManager->GetCpuColorIcon(3);

    RPTnsMiiManager::CpuSet colorIcon0;
    mpMiiManager->GetNextCpu(&colorIcon0, 0);
    mpColorIcons[9] = colorIcon0.pColorIcon;
    RPTnsMiiManager::CpuSet colorIcon1;
    mpMiiManager->GetNextCpu(&colorIcon1, 1);
    mpColorIcons[10] = colorIcon1.pColorIcon;
    RPTnsMiiManager::CpuSet colorIcon2;
    mpMiiManager->GetNextCpu(&colorIcon2, 2);
    mpColorIcons[11] = colorIcon2.pColorIcon;
    RPTnsMiiManager::CpuSet colorIcon3;
    mpMiiManager->GetNextCpu(&colorIcon3, 3);
    mpColorIcons[12] = colorIcon3.pColorIcon;

    mpColorIcons[13] = mpMiiManager->GetCpuColorIcon(4);
    mpColorIcons[14] = mpMiiManager->GetCpuColorIcon(5);
    mpColorIcons[15] = mpMiiManager->GetCpuColorIcon(6);
    mpColorIcons[16] = mpMiiManager->GetCpuColorIcon(7);
    mpColorIcons[17] = mpMiiManager->GetCpuColorIcon(8);
}

/**
 * @brief Resets all players and their parts, and makes every player a shade
 * with the CPU control
 */
void RPTnsPlayerManager::Reset() {
    int i = cPlayerNum - 1;
    do {
        int j = ECtrl_Max - 1;
        do {
            mpCtrls[i][j]->Reset();
        } while (--j >= 0);
    } while (--i >= 0);

    i = cPlayerNum - 1;
    do {
        mpSwings[i]->Reset();
    } while (--i >= 0);

    i = cPlayerNum - 1;
    do {
        int j = EMove_Max - 1;
        do {
            mpMoves[i][j]->Reset();
        } while (--j >= 0);
    } while (--i >= 0);

    i = cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer = mpPlayers[i];
        // MATCH: SetKinds does not match here
        pPlayer->mDataIndex = 0;
        pPlayer->mCtrlKind = ECtrl_Cpu;
        pPlayer->mMoveKind = EMove_Normal;
        pPlayer->SetMove(mpMoves[i][EMove_Normal]);
        pPlayer->Reset();
    } while (--i >= 0);

    mpMiiManager->Reset();

    i = cPlayerNum - 1;
    do {
        RPTnsPlayer* pPlayer = mpPlayers[i];
        pPlayer->SetAvatar(mpAvatars[i][0]);
        pPlayer->SetCtrl(mpCtrls[i][ECtrl_Cpu]);
        pPlayer->SetSwing(mpSwings[i]);
    } while (--i >= 0);
}

/**
 * @brief Remembers which human controls each player, for the next match
 */
void RPTnsPlayerManager::SaveSelect() {
    int i = cPlayerNum - 1;
    do {
        int data = mpPlayers[i]->mDataIndex;
        // Everything that is not a human counts as nobody
        if (data < 1 || data > 4) {
            data = 0;
        }
        RPTnsConfig::sPlayerSelect[i] = data;
    } while (--i >= 0);
}

/**
 * @brief Updates the active players once per frame, before the ball steps
 */
void RPTnsPlayerManager::PreCalc() {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->PreCalc();
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Updates the active players for one ball step
 */
void RPTnsPlayerManager::SubCalc() {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->SubCalc();
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Updates the active players once per frame, after the ball steps
 */
void RPTnsPlayerManager::Calc() {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->Calc();
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Adds the models of the active players to the scene
 */
void RPTnsPlayerManager::CalcModel() {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->CalcModel();
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Draws the shadows of the active players on the ground
 */
void RPTnsPlayerManager::DrawShadow() {
    EGG::ShadowTexture::BeginDrawQuad(EGG::ShadowTexture::Blend_0);
    GXSetAlphaUpdate(GX_FALSE);

    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->DrawShadow();
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Prepares the active players for a new point
 */
void RPTnsPlayerManager::StartPoint() {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->StartPoint();
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Sets the data, control and movement of a player and resets it
 *
 * @details The player is active afterwards.
 *
 * @param player Player (0-3)
 * @param data EData
 * @param ctrl ECtrl
 * @param move EMove
 */
void RPTnsPlayerManager::Setup(int player, int data, int ctrl, int move) {
    RPTnsPlayer* pPlayer = mpPlayers[player];
    RPTnsPlayer::Kinds kinds = {data, ctrl, move};
    pPlayer->SetKinds(kinds);
    pPlayer->SetAvatar(mpAvatars[player][data]);
    pPlayer->mpData = mpDatas[data];
    pPlayer->SetCtrl(mpCtrls[player][ctrl]);
    pPlayer->SetMove(mpMoves[player][move]);
    pPlayer->Reset();
}

void RPTnsPlayerManager::SetPlayerData(int player, int data) {
    RPTnsPlayer* pPlayer = mpPlayers[player];
    int ctrl = pPlayer->mCtrlKind;
    int move = pPlayer->mMoveKind;
    RPTnsPlayer::Kinds kinds = {data, ctrl, move};
    pPlayer->SetKinds(kinds);
    pPlayer->SetAvatar(mpAvatars[player][data]);
    pPlayer->mpData = mpDatas[data];
}

void RPTnsPlayerManager::SetCtrl(int player, int ctrl) {
    RPTnsPlayer* pPlayer = mpPlayers[player];
    RPTnsPlayer::Kinds kinds = {pPlayer->mDataIndex, ctrl, pPlayer->mMoveKind};
    pPlayer->SetKinds(kinds);
    pPlayer->SetCtrl(mpCtrls[player][ctrl]);
}

void RPTnsPlayerManager::SetMove(int player, int move) {
    RPTnsPlayer* pPlayer = mpPlayers[player];
    RPTnsPlayer::Kinds kinds = {pPlayer->mDataIndex, pPlayer->mCtrlKind, move};
    pPlayer->SetKinds(kinds);
    pPlayer->SetMove(mpMoves[player][move]);
}

void RPTnsPlayerManager::SetActive(int player, BOOL active) {
    mpPlayers[player]->mIsActive = active;
}

/**
 * @brief Tells the movements of the active players that a point or a game ended
 *
 * @param event RPTnsPlayerMoveBase::EEvent
 */
void RPTnsPlayerManager::NotifyMoveEvent(int event) {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->NotifyMoveEvent(event);
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Adds a ball to the balls to hit of every active player
 */
void RPTnsPlayerManager::AddBall(RPTnsBall* pBall) {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->AddBall(pBall);
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Takes a ball off the balls to hit of every active player
 *
 * @param isKeep Whether the players go on looking at it
 */
void RPTnsPlayerManager::RemoveBall(RPTnsBall* pBall, BOOL isKeep) {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->RemoveBall(pBall, isKeep);
        }
    } while (--ppPlayer >= mpPlayers);
}

void RPTnsPlayerManager::SetFlag(u32 flag) {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->mFlags |= flag;
        }
    } while (--ppPlayer >= mpPlayers);
}

void RPTnsPlayerManager::ClearFlag(u32 flag) {
    RPTnsPlayer** ppPlayer = &mpPlayers[cPlayerNum - 1];
    do {
        if ((*ppPlayer)->mIsActive) {
            (*ppPlayer)->mFlags &= ~flag;
        }
    } while (--ppPlayer >= mpPlayers);
}

/**
 * @brief Gets the icon with the face of a player. A shade has none and gets the
 * one of player 1
 */
RPSysKokeshiIcon* RPTnsPlayerManager::GetIcon(int player) const {
    int data = mpPlayers[player]->mDataIndex;
    if (data == EData_None) {
        return mpIcons[EData_Player];
    }
    return mpIcons[data];
}

/**
 * @brief Gets the icon of a player with an edge in the player's color. A shade
 * has none and gets the one of player 1
 */
RPSysKokeshiIcon* RPTnsPlayerManager::GetColorIcon(int player) const {
    int data = mpPlayers[player]->mDataIndex;
    if (data == EData_None) {
        return mpColorIcons[EData_Player];
    }
    return mpColorIcons[data];
}
