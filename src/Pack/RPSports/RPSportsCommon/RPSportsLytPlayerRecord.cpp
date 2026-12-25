#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerRecord.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>

#include <nw4r/lyt.h>

#include <cstdio>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

//! Sport of the layouts that Golf and Bowling share: 0 is Bowling, 1 is Golf
extern "C" s32 gLayoutSport;

//! Message groups in sports_message.bmg
static const int MSG_NAME = 23111;  //!< Name of the player
static const int MSG_BEST = 23112;  //!< "Best"
static const int MSG_SKILL = 23114; //!< "Skill Level"
static const int MSG_SCORE = 23116; //!< "Score"

//! Length of the number strings
static const int TEXT_LEN = 32;

//! Best score of a golf course without a record
static const int GOL_BEST_NONE = 99;

/**
 * @brief Loads the layout and finds its panes
 *
 * @param pAccessor Accessor of playerIntroduction.arc
 * @param pMessage Messages of the sports (sports_message.bmg)
 */
void RPSportsLytPlayerRecord::Init(RPSysLytResAccessor* pAccessor,
                                   RPSysMessage* pMessage) {
    mpMessage = pMessage;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "pIRecord_00.brlyt");
    mpAnmIn =
        mpLayout->createAnmObj(NULL, pAccessor, "pIRecord_00_in_00.brlan");
    mpAnmOut =
        mpLayout->createAnmObj(NULL, pAccessor, "pIRecord_00_out_00.brlan");

    for (int i = 0; i < PLAYER_MAX; i++) {
        char name[64];

        std::sprintf(name, "N_p%dBg_00", i + 1);
        mRows[i].pBg = mpLayout->findPane(name);
        std::sprintf(name, "P_p%dBgL_00", i + 1);
        mRows[i].pBgL = mpLayout->findPane(name);
        std::sprintf(name, "P_p%dBgS_00", i + 1);
        mRows[i].pBgS = mpLayout->findPane(name);
        std::sprintf(name, "P_p%dTLineL_00", i + 1);
        mRows[i].pTLineL = mpLayout->findPane(name);
        std::sprintf(name, "P_p%dTLineS_00", i + 1);
        mRows[i].pTLineS = mpLayout->findPane(name);
        std::sprintf(name, "N_p%d_00", i + 1);
        mRows[i].pRoot = mpLayout->findPane(name);
        std::sprintf(name, "T_p%dName_00", i + 1);
        mRows[i].pName = mpLayout->findTextBox(name);
        std::sprintf(name, "T_p%dNBest_00", i + 1);
        mRows[i].pNumBest = mpLayout->findTextBox(name);
        std::sprintf(name, "T_p%dNSkill_00", i + 1);
        mRows[i].pNumSkill = mpLayout->findTextBox(name);
        std::sprintf(name, "P_p%dBaseL_00", i + 1);
        mRows[i].pBaseL = mpLayout->findPicture(name);
        std::sprintf(name, "P_p%dBaseS_00", i + 1);
        mRows[i].pBaseS = mpLayout->findPicture(name);
        std::sprintf(name, "T_p%dSkill_00", i + 1);
        mRows[i].pSkill = mpLayout->findTextBox(name);
        std::sprintf(name, "T_p%dBest_00", i + 1);
        mRows[i].pBest = mpLayout->findTextBox(name);
    }

    mpBLineL = mpLayout->findPane("P_bLineL_00");
    mpBLineS = mpLayout->findPane("P_bLineS_00");
}

/**
 * @brief Goes back to the closed state and unbinds the animations
 */
void RPSportsLytPlayerRecord::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Opens or closes the table as requested and fills it in again
 *
 * @param pArg State of the game
 */
void RPSportsLytPlayerRecord::Calc(const RPSportsLayoutArg* pArg) {
    // Start the in or the out animation when the request changes
    if ((mState == EState_Closed || mState == EState_Out) && mIsOpen) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpAnmIn);

        RPSysLytAnmObj* pAnm = mpAnmIn;
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        mState = EState_In;
    }

    if ((mState == EState_In || mState == EState_Wait) && !mIsOpen) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpAnmOut);

        RPSysLytAnmObj* pAnm = mpAnmOut;
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        mState = EState_Out;
    }

    if (mState == EState_In && mpAnmIn->isFinished()) {
        mState = EState_Wait;
    }

    if (mState == EState_Out && mpAnmOut->isFinished()) {
        mState = EState_Closed;
    }

    // Hide all rows and backgrounds, the ones in use are shown below
    for (int i = 0; i < PLAYER_MAX; i++) {
        mRows[i].pBg->SetVisible(false);
        mRows[i].pRoot->SetVisible(false);
    }

    // Choose between the ranking and the table of the best scores
    bool ranked;
    if (gLayoutSport == 0 || pArg->noRanking) {
        ranked = false;
    } else {
        ranked = true;
    }

    s32 order[PLAYER_MAX] = {0, 1, 2, 3};

    // Sort the players by score to par, the lowest first (bubble sort). Players
    // with the same score stay in order. Four players take four passes at most.
    if (ranked) {
        for (int n = 0; n < 256; n++) {
            bool swapped = false;

            for (int j = 0; j < pArg->playerNum - 1; j++) {
                if (gLayoutSport == 1 &&
                    pArg->scores[order[j]] > pArg->scores[order[j + 1]]) {
                    s32 tmp = order[j];
                    order[j] = order[j + 1];
                    swapped = true;
                    order[j + 1] = tmp;
                }
            }

            if (!swapped) {
                break;
            }
        }
    }

    // Fill in the rows. The rows count from the bottom, so the first player of
    // the order is at the top.
    for (int i = 0; i < pArg->playerNum; i++) {
        s32 player = order[i];
        int row = pArg->playerNum - i - 1;
        RPSportsPlayer* pPlayer =
            RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

        wchar_t best[TEXT_LEN];
        wchar_t skill[TEXT_LEN];

        if (gLayoutSport == 0) {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetBowStandardBest(), best, TEXT_LEN, false);
            RPSysStringUtility::GetStringHalfSizeNumber(
                (s32)pPlayer->GetSkillLevel(0), skill, TEXT_LEN, false);
        } else if (ranked) {
            RPSysStringUtility::GetStringHalfSizeNumber(pArg->scores[player],
                                                        best, TEXT_LEN, true);
            // The narrow form has no skill column
            RPSysStringUtility::GetStringHalfSizeNumber(0, skill, TEXT_LEN,
                                                        false);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetGolStandardBest(
                    static_cast<RPSportsPlayerData::ECourse>(
                        RPSportsStaticMem::instance()->GetGolCourse())),
                best, TEXT_LEN, true);
            RPSysStringUtility::GetStringHalfSizeNumber(
                (s32)pPlayer->GetSkillLevel(0), skill, TEXT_LEN, false);
        }

        bool noRecord = false;
        if (gLayoutSport == 0 && pPlayer->GetStandardPlayCount() == 0) {
            noRecord = true;
        }
        if (gLayoutSport == 1 &&
            pPlayer->GetGolStandardBest(
                static_cast<RPSportsPlayerData::ECourse>(
                    RPSportsStaticMem::instance()->GetGolCourse())) ==
                GOL_BEST_NONE) {
            noRecord = true;
        }

        mRows[row].pRoot->SetVisible(true);

        if (noRecord && !ranked) {
            mRows[row].pNumBest->setText(L"---", 0);
        } else {
            mRows[row].pNumBest->setText(best, 0);
        }

        mRows[row].pNumSkill->setText(skill, 0);
        mRows[row].pBaseL->applyPlayerColor(player);
        mRows[row].pBaseS->applyPlayerColor(player);
        mRows[row].pName->setMessage(mpMessage, MSG_NAME, 0, 1,
                                     pPlayer->GetName());

        // Switch the row between the wide and the narrow form
        if (!ranked) {
            mRows[row].pSkill->setMessage(mpMessage, MSG_SKILL, 0, 0);
            mRows[row].pBest->setMessage(mpMessage, MSG_BEST, 0, 0);
            mRows[row].pNumSkill->SetVisible(true);
            mRows[row].pSkill->SetVisible(true);
            mRows[row].pBaseL->SetVisible(true);
            mRows[row].pBaseS->SetVisible(false);
            mRows[row].pBgL->SetVisible(true);
            mRows[row].pBgS->SetVisible(false);
            mRows[row].pTLineL->SetVisible(true);
            mRows[row].pTLineS->SetVisible(false);
            mpBLineL->SetVisible(true);
            mpBLineS->SetVisible(false);
        } else {
            mRows[row].pBest->setMessage(mpMessage, MSG_SCORE, 0, 0);
            mRows[row].pNumSkill->SetVisible(false);
            mRows[row].pSkill->SetVisible(false);
            mRows[row].pBaseL->SetVisible(false);
            mRows[row].pBaseS->SetVisible(true);
            mRows[row].pBgL->SetVisible(false);
            mRows[row].pBgS->SetVisible(true);
            mRows[row].pTLineL->SetVisible(false);
            mRows[row].pTLineS->SetVisible(true);
            mpBLineL->SetVisible(false);
            mpBLineS->SetVisible(true);
        }
    }

    // Show the background for this number of players
    int last = pArg->playerNum - 1;
    mRows[last].pBg->SetVisible(true);
    mpLayout->calc();
}

void RPSportsLytPlayerRecord::Draw() {
    mpLayout->draw();
}

bool RPSportsLytPlayerRecord::IsClosed() {
    return mState == EState_Closed;
}
