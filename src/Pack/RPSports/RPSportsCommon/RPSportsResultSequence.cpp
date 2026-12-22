#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsLytTrainingRanking.h>
#include <RPSports/RPSportsCommon/RPSportsLytTrainingResult.h>
#include <RPSports/RPSportsCommon/RPSportsMailMgr.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <RPSports/RPSportsCommon/RPSportsResultSequence.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <RPSports/RPSportsCommon/RPSportsTrainingMenuScene/RPSportsTrainingMenuScene.h>

// The functions are written in reverse address order (-inline deferred).

// TODO Partial layout. This class has no header yet.
class RPSportsLytSkillGraph {
public:
    u8 _00[0x10];
    s32 selection; // at 0x10
};

extern "C" void fn_801EFA3C(RPSportsLytSkillGraph* pLyt); // Open

RPSportsResultSequence::RPSportsResultSequence() {
    switch (RPSportsBaseScene::GetInstance()->GetMode()) {
    case 0:
        mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();
        mPlayer = 0;
        mNextPlayer = 0;
        break;
    case 1:
    case 2:
        break;
    }
}

void RPSportsResultSequence::Reset() {
    switch (RPSportsBaseScene::GetInstance()->GetMode()) {
    case 2:
        SetSequence(&RPSportsResultSequence::SequencePlay, EType_Play);
        break;
    case 0:
        mPlayer = mNextPlayer;
        RPSportsPlayerMgr::GetInstance()->SetCurrentPlayer(mPlayer);
        SetSequence(&RPSportsResultSequence::SequencePlay, EType_Play);
        break;
    case 1:
        SetSequence(&RPSportsResultSequence::SequencePlay, EType_Play);
        break;
    }
}

void RPSportsResultSequence::Calc() {
    if (mIsStart) {
        mIsStart = FALSE;
        mpStepTop = mSteps;
    }

    (this->*mpFunc)();
}

void RPSportsResultSequence::Draw() {}

void RPSportsResultSequence::SequencePlay() {
    RPSportsBaseScene* pScene = RPSportsBaseScene::GetInstance();

    if (IsFirst(467)) {
        pScene->SetBlur(FALSE);
    }
}

void RPSportsResultSequence::SequenceNormal() {
    RPSportsBaseScene* pScene = RPSportsBaseScene::GetInstance();
    RPSportsLytSkillGraph* pLyt = pScene->GetLytSkillGraph();

    if (IsFirst(488)) {
        pScene->SetPauseEnable(FALSE);

        int i = RPSportsPlayerMgr::GetInstance()->GetPlayerNum() - 1;
        do {
            RPSportsMailMgr::GetInstance()->PostResult(
                RPSportsPlayerMgr::GetInstance()->GetPlayer(i));
        } while (--i >= 0);

        RPSportsPlayerMgr::GetInstance()->Save();
    }

    // Wait for the save file
    if (IsWait(507)) {
        BOOL isWaiting = !RPSportsPlayerMgr::GetInstance()->IsSaveFinish();
        if (isWaiting) {
            return;
        }
        SetWait(507, isWaiting);
    }

    if (IsFirst(509)) {
        fn_801EFA3C(pLyt);
        RPSysCursorDrawMgr::GetInstance()->startDpdCheck();
        RPSysCursorDrawMgr::GetInstance()->createActiveCursor();
    }

    // Fade out a stream that has played for too long
    if (IsWait(521)) {
        BOOL isWaiting = !pScene->StopLongStream();
        if (!isWaiting) {
            SetWait(521, FALSE);
        }
    }

    // Wait for a button
    if (IsWait(524)) {
        BOOL isWaiting = pLyt->selection < 0;
        if (isWaiting) {
            return;
        }
        SetWait(524, isWaiting);
    }

    if (IsFirst(526)) {
        switch (pLyt->selection) {
        case 0:
            if (RPSysSceneCreator::GetInstance()->getSportID() ==
                RPSysSceneCreator::ESportID_Gol) {
                RPSysSceneCreator::GetInstance()->changeSceneAfterFade(14);
            } else {
                RPSysSceneCreator::GetInstance()->changeSceneAfterFade(-1,
                                                                       true);
            }
            break;
        case 1:
            RPSysSceneCreator::GetInstance()->changeSceneAfterFade(9);
            break;
        }
    }
}

void RPSportsResultSequence::SequenceTraining() {
    RPSportsBaseScene* pScene = RPSportsBaseScene::GetInstance();
    RPSportsLytTrainingResult* pLyt = pScene->GetLytTrainingResult();

    if (IsFirst(556)) {
        pScene->SetPauseEnable(FALSE);
        pScene->SetBlur(TRUE);
        pLyt->PlayBgm();
    }

    // Wait for the blur
    if (IsWait(570)) {
        BOOL isWaiting = !pScene->IsBlurFull();
        if (isWaiting) {
            return;
        }
        SetWait(570, isWaiting);
    }

    if (IsFirst(572)) {
        RPSportsPlayerMgr::GetInstance()->IncTrainingPlayCount();
        RPSportsStaticMem::instance()->SetFlagCC();
        RPSportsTrainingMenuScene::UnlockNextGame(false);
        RPSportsMailMgr::GetInstance()->PostResult(
            RPSportsPlayerMgr::GetInstance()->GetPlayer(-1));
        RPSportsPlayerMgr::GetInstance()->Save();
    }

    // Wait for the save file
    if (IsWait(594)) {
        BOOL isWaiting = !RPSportsPlayerMgr::GetInstance()->IsSaveFinish();
        if (isWaiting) {
            return;
        }
        SetWait(594, isWaiting);
    }

    if (IsFirst(596)) {
        pLyt->Start();

        if (RPSportsPlayerMgr::GetInstance()->GetPlayerNum() == 1) {
            RPSysCursorDrawMgr::GetInstance()->startDpdCheck();
            RPSysCursorDrawMgr::GetInstance()->createActiveCursor();
        }
    }

    // Fade out a stream that has played for too long
    if (IsWait(610)) {
        BOOL isWaiting = !pScene->StopLongStream();
        if (!isWaiting) {
            SetWait(610, FALSE);
        }
    }

    // Wait for the layout
    if (IsWait(614)) {
        BOOL isWaiting = !pLyt->IsFinished();
        if (isWaiting) {
            return;
        }
        SetWait(614, isWaiting);
    }

    if (IsFirst(616)) {
        switch (pLyt->GetSelect()) {
        case 0:
            RPSysSceneCreator::GetInstance()->changeSceneAfterFade(-1, true);
            break;
        case 1:
            RPSysSceneCreator::GetInstance()->changeSceneAfterFade(10);
            break;
        case 2:
            if (mPlayer + 1 == mPlayerNum) {
                SetSequence(&RPSportsResultSequence::SequenceRanking,
                            EType_Ranking);
            } else {
                RPSndAudioMgr::GetInstance()->setAutoFadeOnRetry();
                mNextPlayer = mPlayer + 1;

                RPSysSceneCreator* pCreator = RPSysSceneCreator::GetInstance();
                pCreator->changeSceneAfterFade(pCreator->getSceneID(
                    static_cast<RPSysSceneCreator::ESportID>(
                        RPSportsBaseScene::GetInstance()->GetSport())));
            }
            break;
        }
    }
}

void RPSportsResultSequence::SequenceRanking() {
    RPSportsBaseScene* pScene = RPSportsBaseScene::GetInstance();
    RPSportsLytTrainingRanking* pLyt = pScene->GetLytTrainingRanking();

    if (IsFirst(675)) {
        pLyt->Open();
        RPSysCursorDrawMgr::GetInstance()->startDpdCheck();
        RPSysCursorDrawMgr::GetInstance()->createActiveCursor();
    }

    // Fade out a stream that has played for too long
    if (IsWait(687)) {
        BOOL isWaiting = !pScene->StopLongStream();
        if (!isWaiting) {
            SetWait(687, FALSE);
        }
    }

    // Wait for a button
    if (IsWait(690)) {
        BOOL isWaiting = pLyt->GetDecidedID() < 0;
        if (isWaiting) {
            return;
        }
        SetWait(690, isWaiting);
    }

    if (IsFirst(692)) {
        switch (pLyt->GetDecidedID()) {
        case 0:
            RPSysSceneCreator::GetInstance()->changeSceneAfterFade(-1, true);
            break;
        case 1:
            RPSysSceneCreator::GetInstance()->changeSceneAfterFade(10);
            break;
        }
    }
}

void RPSportsResultSequence::StartNormal() {
    if (mType == EType_Play) {
        SetSequence(&RPSportsResultSequence::SequenceNormal, EType_Normal);
    }
}

void RPSportsResultSequence::StartTraining() {
    if (mType == EType_Play) {
        SetSequence(&RPSportsResultSequence::SequenceTraining, EType_Training);
    }
}
