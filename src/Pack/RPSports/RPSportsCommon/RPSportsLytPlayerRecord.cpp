#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerRecord.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>

#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

extern "C" s32 lbl_804BF6E8;
extern "C" void* lbl_804BF740;

extern "C" void* fn_801F9390(void* pMgr, s32 player);
extern "C" u16 fn_801F7E54(void* pRecord);
extern "C" s8 fn_801F7DE4(void* pRecord, u32 x);
extern "C" f32 fn_801F8360(void* pRecord, int x);
extern "C" u16 fn_801F8118(void* pRecord);
extern "C" s32 fn_801F8534(void* pRecord);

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

void RPSportsLytPlayerRecord::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = 0;
}

void RPSportsLytPlayerRecord::Calc(const RPSportsLayoutArg* pArg) {
    if ((mState == 0 || mState == 3) && mIsOpen) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpAnmIn);

        RPSysLytAnmObj* pAnm = mpAnmIn;
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        mState = 1;
    }

    if ((mState == 1 || mState == 2) && !mIsOpen) {
        mpLayout->unbindAllAnmObj();
        mpLayout->bindAnmObj(mpAnmOut);

        RPSysLytAnmObj* pAnm = mpAnmOut;
        pAnm->setFrame(pAnm->getStartFrame());
        pAnm->setFlags(0);
        pAnm->setEnabled(true);

        mState = 3;
    }

    if (mState == 1 && mpAnmIn->isFinished()) {
        mState = 2;
    }

    if (mState == 3 && mpAnmOut->isFinished()) {
        mState = 0;
    }

    for (int i = 0; i < PLAYER_MAX; i++) {
        mRows[i].pBg->SetVisible(false);
        mRows[i].pRoot->SetVisible(false);
    }

    bool ranked;
    if (lbl_804BF6E8 == 0 || pArg->noRanking) {
        ranked = false;
    } else {
        ranked = true;
    }

    s32 order[PLAYER_MAX] = {0, 1, 2, 3};

    if (ranked) {
        for (int n = 0; n < 256; n++) {
            bool swapped = false;

            for (int j = 0; j < pArg->playerNum - 1; j++) {
                if (lbl_804BF6E8 == 1 &&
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

    for (int i = 0; i < pArg->playerNum; i++) {
        s32 player = order[i];
        int row = pArg->playerNum - i - 1;
        void* pRecord = fn_801F9390(lbl_804BF740, player);

        wchar_t best[32];
        wchar_t skill[32];

        if (lbl_804BF6E8 == 0) {
            RPSysStringUtility::GetStringHalfSizeNumber(fn_801F7E54(pRecord),
                                                        best, 32, false);
            RPSysStringUtility::GetStringHalfSizeNumber(
                (s32)fn_801F8360(pRecord, 0), skill, 32, false);
        } else if (ranked) {
            RPSysStringUtility::GetStringHalfSizeNumber(pArg->scores[player],
                                                        best, 32, true);
            RPSysStringUtility::GetStringHalfSizeNumber(0, skill, 32, false);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(
                fn_801F7DE4(pRecord,
                            RPSportsStaticMem::instance()->GetUnkAC()),
                best, 32, true);
            RPSysStringUtility::GetStringHalfSizeNumber(
                (s32)fn_801F8360(pRecord, 0), skill, 32, false);
        }

        bool noRecord = false;
        if (lbl_804BF6E8 == 0 && fn_801F8118(pRecord) == 0) {
            noRecord = true;
        }
        if (lbl_804BF6E8 == 1 &&
            fn_801F7DE4(pRecord, RPSportsStaticMem::instance()->GetUnkAC()) ==
                99) {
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
        mRows[row].pName->setMessage(mpMessage, 0x5A47, 0, 1,
                                     fn_801F8534(pRecord));

        if (!ranked) {
            mRows[row].pSkill->setMessage(mpMessage, 0x5A4A, 0, 0);
            mRows[row].pBest->setMessage(mpMessage, 0x5A48, 0, 0);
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
            mRows[row].pBest->setMessage(mpMessage, 0x5A4C, 0, 0);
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

    int last = pArg->playerNum - 1;
    mRows[last].pBg->SetVisible(true);
    mpLayout->calc();
}

void RPSportsLytPlayerRecord::Draw() {
    mpLayout->draw();
}

bool RPSportsLytPlayerRecord::IsClosed() {
    return mState == 0;
}
