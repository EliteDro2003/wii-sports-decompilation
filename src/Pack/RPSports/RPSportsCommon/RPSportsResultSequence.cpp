#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <RPSports/RPSportsCommon/RPSportsMailMgr.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <RPSports/RPSportsCommon/RPSportsResultSequence.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>

// The functions are written in reverse address order (-inline deferred).

// TODO: Stand-ins for the training ranking, training result and skill graph
// layouts, which have no class yet.
struct UnkRankingLyt {
    u8 _00[0x10];
    s32 selection; // at 0x10
};
struct UnkTrainingResultLyt {
    u8 _00[0x250];
    s32 selection; // at 0x250
};
struct UnkSkillGraphLyt {
    u8 _00[0x10];
    s32 selection; // at 0x10
};

extern "C" void fn_801FFEC0(UnkRankingLyt* pLyt);              // Open
extern "C" void fn_802016CC(UnkTrainingResultLyt* pLyt);       // PlayBgm
extern "C" bool fn_80202BA8(const UnkTrainingResultLyt* pLyt); // IsFinished
extern "C" void fn_80202C00(UnkTrainingResultLyt* pLyt);       // Start
extern "C" void fn_801EFA3C(UnkSkillGraphLyt* pLyt);           // Open

// TODO: Stand-in for RPSportsBaseScene, whose members are not in its header
// yet.
struct UnkSceneObj {
    u8 _00[0x44];
    s32 mode;      // at 0x44
    s32 level;     // at 0x48
    BOOL isBlur;   // at 0x4C
    f32 blurRatio; // at 0x50
    s32 sport;     // at 0x54
    u8 _58[0x68 - 0x58];
    UnkSkillGraphLyt* pLytSkillGraph; // at 0x68
    u8 _6C[0x80 - 0x6C];
    UnkTrainingResultLyt* pLytTrainingResult; // at 0x80
    UnkRankingLyt* pLytTrainingRanking;       // at 0x84

    static inline UnkSceneObj* GetInstance();

    UnkSkillGraphLyt* GetLytSkillGraph() const {
        return pLytSkillGraph;
    }
    UnkTrainingResultLyt* GetLytTrainingResult() const {
        return pLytTrainingResult;
    }
    UnkRankingLyt* GetLytTrainingRanking() const {
        return pLytTrainingRanking;
    }
};

extern "C" UnkSceneObj* lbl_804BF730;

inline UnkSceneObj* UnkSceneObj::GetInstance() {
    return lbl_804BF730;
}

extern "C" bool fn_801EE354(UnkSceneObj* pScene);              // StopLongStream
extern "C" void fn_801EE518(UnkSceneObj* pScene, BOOL enable); // SetPauseEnable

// TODO: RPSportsPhysicalMgr's or the medal unit's function; not decompiled.
extern "C" void fn_801ECA7C(int arg);

RPSportsResultSequence::RPSportsResultSequence() {
    switch (UnkSceneObj::GetInstance()->mode) {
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
    switch (UnkSceneObj::GetInstance()->mode) {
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
    UnkSceneObj* pScene = UnkSceneObj::GetInstance();

    if (IsFirst(467)) {
        pScene->isBlur = FALSE;
    }
}

void RPSportsResultSequence::SequenceNormal() {
    UnkSceneObj* pScene = UnkSceneObj::GetInstance();
    UnkSkillGraphLyt* pLyt = pScene->GetLytSkillGraph();

    if (IsFirst(488)) {
        fn_801EE518(pScene, FALSE);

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
        BOOL isWaiting = !fn_801EE354(pScene);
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
    UnkSceneObj* pScene = UnkSceneObj::GetInstance();
    UnkTrainingResultLyt* pLyt = pScene->GetLytTrainingResult();

    if (IsFirst(556)) {
        fn_801EE518(pScene, FALSE);
        pScene->isBlur = TRUE;
        fn_802016CC(pLyt);
    }

    // Wait for the blur
    if (IsWait(570)) {
        BOOL isWaiting = !(1.0f == pScene->blurRatio);
        if (isWaiting) {
            return;
        }
        SetWait(570, isWaiting);
    }

    if (IsFirst(572)) {
        RPSportsPlayerMgr::GetInstance()->IncTrainingPlayCount();
        RPSportsStaticMem::instance()->SetFlagCC();
        fn_801ECA7C(0);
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
        fn_80202C00(pLyt);

        if (RPSportsPlayerMgr::GetInstance()->GetPlayerNum() == 1) {
            RPSysCursorDrawMgr::GetInstance()->startDpdCheck();
            RPSysCursorDrawMgr::GetInstance()->createActiveCursor();
        }
    }

    // Fade out a stream that has played for too long
    if (IsWait(610)) {
        BOOL isWaiting = !fn_801EE354(pScene);
        if (!isWaiting) {
            SetWait(610, FALSE);
        }
    }

    // Wait for the layout
    if (IsWait(614)) {
        BOOL isWaiting = !fn_80202BA8(pLyt);
        if (isWaiting) {
            return;
        }
        SetWait(614, isWaiting);
    }

    if (IsFirst(616)) {
        switch (pLyt->selection) {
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
                        UnkSceneObj::GetInstance()->sport)));
            }
            break;
        }
    }
}

void RPSportsResultSequence::SequenceRanking() {
    UnkSceneObj* pScene = UnkSceneObj::GetInstance();
    UnkRankingLyt* pLyt = pScene->GetLytTrainingRanking();

    if (IsFirst(675)) {
        fn_801FFEC0(pLyt);
        RPSysCursorDrawMgr::GetInstance()->startDpdCheck();
        RPSysCursorDrawMgr::GetInstance()->createActiveCursor();
    }

    // Fade out a stream that has played for too long
    if (IsWait(687)) {
        BOOL isWaiting = !fn_801EE354(pScene);
        if (!isWaiting) {
            SetWait(687, FALSE);
        }
    }

    // Wait for a button
    if (IsWait(690)) {
        BOOL isWaiting = pLyt->selection < 0;
        if (isWaiting) {
            return;
        }
        SetWait(690, isWaiting);
    }

    if (IsFirst(692)) {
        switch (pLyt->selection) {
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
