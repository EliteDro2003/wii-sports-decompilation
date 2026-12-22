#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysKokeshiLocation.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPKernel/RPSysTagProcessor.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <RPSports/RPSportsCommon/RPSportsMailMgr.h>
#include <RPSports/RPSportsCommon/RPSportsNwc24Manager.h>
#include <RPSports/RPSportsCommon/RPSportsPhysicalMgr.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsScore.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>

#include <cstdlib>
#include <cstring>
#include <cwchar>

#include <revolution/OS.h>

// The functions are written in reverse address order (-inline deferred).

typedef RPSportsPlayerData::ECourse ECourse;

RPSportsMailMgr* RPSportsMailMgr::spInstance;

void RPSportsMailMgr::CreateInstance() {
    spInstance = new RPSportsMailMgr();
}

void RPSportsMailMgr::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPSportsMailMgr::~RPSportsMailMgr() {}

void RPSportsMailMgr::Init(RPSysMessage* pMessage, EGG::Heap* pHeap) {
    mpNwc24Mgr = new (pHeap, 4) RPSportsNwc24Manager(pHeap);
    mpMessage = pMessage;
    mIsUnlimited = false;
}

void RPSportsMailMgr::Exit() {}

void RPSportsMailMgr::Calc() {}

void RPSportsMailMgr::ListNormal(MailList* pList, RPSportsPlayer* pPlayer,
                                 int sport, RPSportsStaticMem* pStaticMem,
                                 BOOL all) {
    // Became a pro
    if ((!pPlayer->IsInitPro() && pPlayer->IsPro()) || all) {
        pList->Add(0, 0, 10, 10, 10);
    }

    // No longer a pro
    if ((pPlayer->IsInitPro() && !pPlayer->IsPro()) || all) {
        pList->Add(0, 0, 11, 11, 11);
    }

    // New record
    if ((pPlayer->GetStandardPlayCount() > 1 &&
         pPlayer->GetSkillLevel(0) >= 500.0f) ||
        all) {
        if (sport == ESport_Bow) {
            if (pPlayer->GetInitBowStandardBest() <
                    pPlayer->GetBowStandardBest() ||
                all) {
                pList->Add(0, 0, 12, 12, 12);
            }
        }
    }

    if ((pPlayer->GetInitGolStandardBest(
             static_cast<ECourse>(pStaticMem->GetUnkAC())) != 99 &&
         pPlayer->GetSkillLevel(0) >= 500.0f) ||
        all) {
        if (sport == ESport_Gol) {
            ECourse course = static_cast<ECourse>(pStaticMem->GetUnkAC());

            if (pPlayer->GetInitGolStandardBest(course) >
                    pPlayer->GetGolStandardBest(course) ||
                all) {
                pList->Add(0, 0, 12, 12, 12);
            }
        }
    }

    // First win against the champion
    if (sport == ESport_Tns || sport == ESport_Bsb || sport == ESport_Box) {
        if (all || pPlayer->mFirstChampion) {
            pList->Add(0, 0, 13, 13, 13);
        }
    }

    // Perfect game
    if (sport == ESport_Bow) {
        if (pPlayer->mIsPerfectGame || all) {
            pList->Add(0, 0, 14, -1, 14);
        }
    }

    // Hole in one
    if (sport == ESport_Gol) {
        s16 count = pPlayer->GetGolAceCount();

        int num = 0;
        for (int i = 0; i < 9; i++) {
            if (pPlayer->GetUnk2A(i + 1)) {
                num++;
            }
        }

        // The total already includes every one of this game
        if (num > 1) {
            count -= num - 1;
        }

        for (int i = 0; i < 9; i++) {
            if (pPlayer->GetUnk2A(i + 1) || (i == 0 && all)) {
                pList->Add(i, count++, 14, -1, 14);
            }
        }
    }
}

void RPSportsMailMgr::ListTraining(MailList* pList, RPSportsPlayer* pPlayer,
                                   int /* sport */,
                                   RPSportsStaticMem* /* pStaticMem */,
                                   BOOL all) {
    pList->medal = 4 - pPlayer->GetTrainingMedal();
    if (all && pPlayer->GetTrainingMedal() == 0) {
        pList->medal = 0;
    }

    // New medal
    if ((pPlayer->mIsNewMedal || all) &&
        (pPlayer->GetTrainingMedal() >= 2 || all)) {
        pList->Add(0, 0, 21, 21, 21);
    }

    // Gold medal in everything
    if (all || (pPlayer->mNewMedalLevel[3] && !pPlayer->mNewMedalLevel[4])) {
        pList->Add(0, 0, 22, -1, 30);
    }

    // Platinum medal in everything
    if (all || pPlayer->mNewMedalLevel[4]) {
        pList->Add(0, 0, 23, -1, 31);
    }

    // New record
    if ((pPlayer->mIsNewRecord && pPlayer->GetTrainingMedal() >= 3 &&
         pPlayer->GetTrainingPlayCount() > 1) ||
        all) {
        pList->Add(0, 0, 20, 20, 20);
    }
}

static inline void AddNewLine(wchar_t* pBuffer, int num) {
    for (int i = 0; i < num; i++) {
        std::wcscat(pBuffer, L"\n");
    }
}

static inline void Append(wchar_t* pBuffer, const wchar_t* pStr) {
    std::wcscat(pBuffer, pStr);
}

void RPSportsMailMgr::PostList(MailList* pList, RPSportsPlayer* pPlayer,
                               int sport, int /* mode */, int game,
                               RPSportsStaticMem* pStaticMem,
                               const RPSportsPhysicalMgr::Result* pPhysical) {
    wchar_t body[0x1000];
    wchar_t work[0x400];
    wchar_t dateStr[0x80];
    wchar_t title[0x80];
    MsgArg arg;

    int medal = pList->medal;

    int course = 0;
    if (pStaticMem != NULL) {
        if (static_cast<ECourse>(pStaticMem->GetUnkAC()) == RPSportsPlayerData::ECourse_NineHole) {
            course = 3;
        }
        if (static_cast<ECourse>(pStaticMem->GetUnkAC()) == RPSportsPlayerData::ECourse_Beginner) {
            course = 0;
        }
        if (static_cast<ECourse>(pStaticMem->GetUnkAC()) == RPSportsPlayerData::ECourse_Intermediate) {
            course = 1;
        }
        if (static_cast<ECourse>(pStaticMem->GetUnkAC()) == RPSportsPlayerData::ECourse_Expert) {
            course = 2;
        }
    }

    RPSysSystem* pSystem = RPSysSystem::GetInstance();
    RPTime16 date = pSystem->getCalendarTime16();
    GetDateString(dateStr, ARRAY_SIZE(dateStr), date,
                  pSystem->getCalendarTime32());

    if (pPhysical != NULL) {
        date = pPhysical->date;
    }

    arg.pPlayer = pPlayer;
    arg.course = course;
    arg.sport = sport;
    arg.pAvatar = pPlayer != NULL ? pPlayer->GetIcon() : pPhysical->pAvatar;
    arg.pPhysical = pPhysical;
    arg.pDate = dateStr;
    arg.pStaticMem = pStaticMem;

    if (arg.pAvatar->GetGenInfo().GetLocation().GetDataSource() !=
        RFLDataSource_Official) {
        return;
    }

    for (int i = 0; i < pList->num; i++) {
        std::memset(body, 0, sizeof(body));
        std::memset(title, 0, sizeof(title));
        std::memset(work, 0, sizeof(work));

        const Mail* pMail = &pList->mails[i];
        arg.hole = pMail->hole;
        arg.count = pMail->count;

        // Title
        {
            u32 group = 0x1FA4 + pMail->title;
            u32 idx = 0;
            if (group == 0x1FB9) {
                idx = medal;
            }
            if (group == 0x1FB2) {
                idx = sport * 10;
            }
            GetString(group, idx, title, ARRAY_SIZE(title), &arg);
        }

        // Greeting
        if (pMail->title != 30) {
            GetString(0x22C4, 0, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            std::wcscat(body, L"\n");
        }

        // Text
        if (pMail->text != -1) {
            u32 group = 0x2008 + pMail->text;
            u32 idx = 0;
            if (group == 0x2012 || group == 0x2013 || group == 0x2014 ||
                group == 0x2015) {
                idx = sport * 10;
            }
            if (group == 0x201D) {
                idx = (medal + game * 4) + sport * 20;
            }
            if (group == 0x201C) {
                idx = game + sport * 10;
            }
            GetString(group, idx, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            std::wcscat(body, L"\n");
        }

        if (pMail->title != 30) {
            GetString(0x22C5, 0, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            AddNewLine(body, 2);
        }

        // Comment
        {
            u32 group = 0x206C + pMail->comment;
            u32 idx = 0;
            if (group == 0x2076 || group == 0x2077 || group == 0x2079) {
                idx = sport * 10;
            }
            if (group == 0x2080) {
                idx = game + sport * 10;
            }
            if (group == 0x2081) {
                idx = (medal + game * 4) + sport * 20;
            }
            if (group == 0x207A) {
                if (sport == ESport_Bow) {
                    idx = 50;
                } else {
                    idx = 30 + pMail->hole;
                }
            }
            if (group == 0x2078) {
                idx = 20;
                if (sport != ESport_Bow) {
                    idx = 30 + course;
                }
            }

            if (pMail->comment >= 42 && pMail->comment <= 46) {
                // Fitness age
                GetString(0x2094, 0, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                AddNewLine(body, 2);

                GetString(0x2095, 0, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");

                if (pMail->comment != 46) {
                    Append(body, L"\n");
                    GetString(0x2096, pMail->comment - 42, work,
                              ARRAY_SIZE(work), &arg);
                    std::wcscat(body, work);
                    std::wcscat(body, L"\n");
                }
            } else {
                GetString(group, idx, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");

                // Previous and new record
                if (pMail->comment == 12) {
                    Append(body, L"\n");
                    GetString(0x207F, 0, work, ARRAY_SIZE(work), &arg);
                    std::wcscat(body, work);
                    std::wcscat(body, L"\n");
                }

                if (pMail->comment == 20) {
                    Append(body, L"\n");
                    u32 scoreIdx = 0;
                    if (sport == ESport_Bsb && game == 0) {
                        scoreIdx = 1;
                    }
                    if (sport == ESport_Gol && game == 1) {
                        scoreIdx = 2;
                    }
                    GetString(0x2089, scoreIdx, work, ARRAY_SIZE(work), &arg);
                    std::wcscat(body, work);
                    std::wcscat(body, L"\n");
                }
            }
        }

        // Statistics
        if (pMail->title != 0 && pMail->title != 22 && pMail->title != 23) {
            Append(body, L"\n");

            u32 group = 0x2134 + pMail->title;
            u32 idx = 0;
            if (group == 0x213E || group == 0x213F || group == 0x2140 ||
                group == 0x2141) {
                idx = sport * 10;
            }
            if (group == 0x2142) {
                idx = sport == ESport_Bow;
            }
            GetString(group, idx, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            std::wcscat(body, L"\n");

            if (group == 0x213E || group == 0x213F || group == 0x2140) {
                GetString(group, idx + 5, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, idx + 6, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, idx + 7, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
            }

            if (group == 0x2141) {
                GetString(group, 5, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 6, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 7, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
            }

            if (group == 0x2148) {
                GetString(group, medal + 1, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 5, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 6, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
            }

            if (group == 0x2149) {
                u32 scoreIdx = 1;
                if (sport == ESport_Bsb && game == 0) {
                    scoreIdx = 2;
                }
                if (sport == ESport_Gol && game == 1) {
                    scoreIdx = 3;
                }
                GetString(group, scoreIdx, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 5, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 6, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
            }

            if (group == 0x2152) {
                GetString(group, 1, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 2, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
                GetString(group, 3, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                AddNewLine(body, 2);
                GetString(group, 4, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");
            }
        }

        // Rare mails have a higher daily limit
        const s32 rareTitles[] = {22, 23, 14};
        RPSportsNwc24Manager::EMailType type = RPSportsNwc24Manager::EMailType_0;
        for (int j = 0; j < ARRAY_SIZE(rareTitles); j++) {
            if (pMail->title == rareTitles[j]) {
                type = RPSportsNwc24Manager::EMailType_1;
            }
        }

mpNwc24Mgr->CommitMail(title, body, date, arg.pAvatar, mIsUnlimited ? RPSportsNwc24Manager::EMailType_Unlimited : type, 0);
    }
}

void RPSportsMailMgr::AppendDate(wchar_t* pBuffer, RPTime16 date) {
    OSCalendarTime time = RPSportsPhysicalMgr::GetCalendarTime(date);
    time.month++;

    wchar_t work[0x80];
    RPSysStringUtility::GetStringHalfSizeDate(time.year, time.month, time.mday,
                                              work, ARRAY_SIZE(work));
    std::wcscat(pBuffer, work);
    std::wcscat(pBuffer, L" ");
    std::wcscat(pBuffer, mpMessage->GetMsg(0x698D, time.wday));
}

void RPSportsMailMgr::GetString(u32 group, u32 idx, wchar_t* pBuffer, u32 size,
                                MsgArg* pArg) {
    // Messages that name the player
    const u32 nameGroups[] = {0x206C, 0x2076, 0x2077, 0x2094, 0x208A, 0x208B};
    // Messages that name the player, with a title for pros
    const u32 proNameGroups[] = {0x2078, 0x2080, 0x2081, 0x207A};

    wchar_t args[8][0x80];
    wchar_t dateStr[0x80];

    RPSportsPlayer* pPlayer = pArg->pPlayer;
    int sport = pArg->sport;
    const RPSysAvatar* pAvatar = pArg->pAvatar;
    const RPSportsPhysicalMgr::Result* pPhysical = pArg->pPhysical;
    RPSportsStaticMem* pStaticMem = pArg->pStaticMem;

    const wchar_t* pMsg = mpMessage->GetMsg(group, idx);
    RPSysTagProcessor* pTagProcessor = RPSysTagProcessor::GetInstance();

    if (group == 0x22C5) {
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, pArg->pDate);
        return;
    }

    for (int i = 0; i < ARRAY_SIZE(nameGroups); i++) {
        if (group == nameGroups[i]) {
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2,
                                        pAvatar->GetAdditionalInfo().name,
                                        mpMessage->GetMsg(0x22C6, 0));
            return;
        }
    }

    for (int i = 0; i < ARRAY_SIZE(proNameGroups); i++) {
        if (group == proNameGroups[i]) {
            if (pPlayer->IsPro()) {
                pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2,
                                            pAvatar->GetAdditionalInfo().name,
                                            mpMessage->GetMsg(0x22C7, 0));
            } else {
                pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2,
                                            pAvatar->GetAdditionalInfo().name,
                                            mpMessage->GetMsg(0x22C6, 0));
            }
            return;
        }
    }

    // First win against the champion
    if (group == 0x2079) {
        const wchar_t* pChampion;
        if (sport == ESport_Tns) {
            pChampion = RPSportsBaseScene::GetInstance()->GetCpuData()
                            ->FindTns(0)
                            ->GetName();
        }
        if (sport == ESport_Bsb) {
            pChampion = RPSportsBaseScene::GetInstance()->GetCpuData()
                            ->FindBsb(0)
                            ->GetName();
        }
        if (sport == ESport_Box) {
            pChampion = RPSportsBaseScene::GetInstance()->GetCpuData()
                            ->FindBox(0)
                            ->GetName();
        }

        if (pPlayer->IsPro()) {
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 3,
                                        pAvatar->GetAdditionalInfo().name,
                                        mpMessage->GetMsg(0x22C7, 0),
                                        pChampion);
        } else {
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 3,
                                        pAvatar->GetAdditionalInfo().name,
                                        mpMessage->GetMsg(0x22C6, 0),
                                        pChampion);
        }
        return;
    }

    // Skill level
    if (group >= 0x213E && group <= 0x2141 && idx % 10 == 5) {
        RPSysStringUtility::GetStringHalfSizeNumber(
            static_cast<s32>(pPlayer->GetSkillLevel(0)), dateStr,
            ARRAY_SIZE(dateStr));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Date of the first game
    if (group >= 0x213E && group <= 0x2141 && idx % 10 == 6) {
        RPTime16 date = pPlayer->GetStandardFirstDate();
        dateStr[0] = L'\0';
        AppendDate(dateStr, date);
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Number of games
    if (group >= 0x213E && group <= 0x2141 && idx % 10 == 7) {
        if (sport == ESport_Tns) {
            s32 count = pPlayer->GetStandardPlayCount();
            RPSysStringUtility::GetStringHalfSizeNumber(count, args[0], 0x80);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            0x22CF,
                            1 - RPSysStringUtility::IsSingular(count)));
        } else if (sport == ESport_Gol) {
            s32 count = pPlayer->GetStandardPlayCount();
            RPSysStringUtility::GetStringHalfSizeNumber(count, args[0], 0x80);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            0x22D0,
                            1 - RPSysStringUtility::IsSingular(count)));
        } else {
            s32 count = pPlayer->GetStandardPlayCount();
            RPSysStringUtility::GetStringHalfSizeNumber(count, args[0], 0x80);
            std::wcscpy(args[1], mpMessage->GetMsg(0x22CE, 0));
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Previous and new record
    if (group == 0x207F) {
        if (sport == ESport_Bow) {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetInitBowStandardBest(), args[0], 0x80);
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetBowStandardBest(), args[1], 0x80);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetInitGolStandardBest(
                    static_cast<ECourse>(pStaticMem->GetUnkAC())),
                args[0], 0x80, true);
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetGolStandardBest(
                    static_cast<ECourse>(pStaticMem->GetUnkAC())),
                args[1], 0x80, true);
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Number of perfect games or holes in one
    if (group == 0x2142) {
        if (sport == ESport_Bow) {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetBowPerfectCount(), args[0], 0x80);
            std::wcscpy(args[1], mpMessage->GetMsg(0x22CE, 0));
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(pArg->count, args[0],
                                                        0x80);
            std::wcscpy(args[1], mpMessage->GetMsg(0x22CE, 0));
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Date of the first training game
    if ((group == 0x2148 || group == 0x2149) && idx % 10 == 5) {
        RPTime16 date = pPlayer->GetTrainingFirstDate();
        dateStr[0] = L'\0';
        AppendDate(dateStr, date);
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Number of training games
    if ((group == 0x2148 || group == 0x2149) && idx % 10 == 6) {
        RPSysStringUtility::GetStringHalfSizeNumber(
            pPlayer->GetTrainingPlayCount(), args[0], 0x80);
        std::wcscpy(args[1], mpMessage->GetMsg(0x22CE, 0));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Previous and new training record
    if (group == 0x2089) {
        RPSportsScore best = pPlayer->GetBestScore();
        RPSportsScore prevBest = pPlayer->GetInitBestScore();

        BOOL isPair = FALSE;
        BOOL isText = FALSE;
        if (idx == 1) {
            isPair = TRUE;
        }
        if (idx == 2) {
            isText = TRUE;
        }

        if (isPair) {
            s32 value = prevBest.GetValue(0);
            RPSysStringUtility::GetStringHalfSizeNumber(value, args[0], 0x80);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            0x22D1,
                            1 - RPSysStringUtility::IsSingular(value)));
            prevBest.GetString(1, args[2], 0x80, true);
            std::wcscpy(args[3], mpMessage->GetMsg(0x22D2, 0));

            value = best.GetValue(0);
            RPSysStringUtility::GetStringHalfSizeNumber(value, args[4], 0x80);
            std::wcscpy(args[5],
                        mpMessage->GetMsg(
                            0x22D1,
                            1 - RPSysStringUtility::IsSingular(value)));
            best.GetString(1, args[6], 0x80, true);
            std::wcscpy(args[7], mpMessage->GetMsg(0x22D2, 0));

            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 8, args[0],
                                        args[1], args[2], args[3], args[4],
                                        args[5], args[6], args[7]);
        } else if (isText) {
            prevBest.GetString(0, args[0], 0x80, true);
            best.GetString(0, args[1], 0x80, true);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                        args[1]);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(prevBest.GetValue(0),
                                                        args[0], 0x80);
            RPSysStringUtility::GetStringHalfSizeNumber(best.GetValue(0),
                                                        args[1], 0x80);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                        args[1]);
        }
        return;
    }

    // Training record
    if (group == 0x2149 && (idx == 1 || idx == 2 || idx == 3)) {
        RPSportsScore best = pPlayer->GetBestScore();

        BOOL isPair = FALSE;
        BOOL isText = FALSE;
        if (idx == 2) {
            isPair = TRUE;
        }
        if (idx == 3) {
            isText = TRUE;
        }

        if (isPair) {
            s32 value = best.GetValue(0);
            RPSysStringUtility::GetStringHalfSizeNumber(value, args[0], 0x80);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            0x22D1,
                            1 - RPSysStringUtility::IsSingular(value)));
            best.GetString(1, args[2], 0x80, true);
            std::wcscpy(args[3], mpMessage->GetMsg(0x22D2, 0));
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 4, args[0],
                                        args[1], args[2], args[3]);
        } else if (isText) {
            best.GetString(0, args[0], 0x80, true);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, args[0]);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(best.GetValue(0),
                                                        args[0], 0x80);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, args[0]);
        }
        return;
    }

    // Fitness age
    if (group == 0x2095) {
        RPSysStringUtility::GetStringHalfSizeNumber(pPhysical->age, args[0],
                                                    0x80);
        std::wcscpy(args[1], mpMessage->GetMsg(0x22D3, 0));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Change of the fitness age
    if (group == 0x2096) {
        s32 diff = std::abs(pPhysical->age - pPhysical->prevAge);
        RPSysStringUtility::GetStringHalfSizeNumber(diff, args[0], 0x80);
        if (RPSysStringUtility::IsSingular(diff)) {
            std::wcscpy(args[1], mpMessage->GetMsg(0x22D4, 1));
        } else {
            std::wcscpy(args[1], mpMessage->GetMsg(0x22D4, 0));
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Dates of the fitness tests
    if (group == 0x2152 && (idx == 1 || idx == 2)) {
        RPTime16 date;
        if (idx == 1) {
            date = pPhysical->date;
        } else {
            date = pPhysical->firstDate;
        }
        dateStr[0] = L'\0';
        AppendDate(dateStr, date);
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Number of fitness tests
    if (group == 0x2152 && idx == 3) {
        RPSysStringUtility::GetStringHalfSizeNumber(pPhysical->count, args[0],
                                                    0x80);
        std::wcscpy(args[1], mpMessage->GetMsg(0x22CE, 0));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 0);
}

void RPSportsMailMgr::GetDateString(wchar_t* pBuffer, u32 /* size */,
                                    RPTime16 date, RPTime32 time) {
    wchar_t work[0x80];

    pBuffer[0] = L'\0';
    RPSysSystem* pSystem = RPSysSystem::GetInstance();

    OSCalendarTime cal = RPSportsPhysicalMgr::GetCalendarTime(date);
    cal.month++;

    RPSysStringUtility::GetStringHalfSizeDate(cal.year, cal.month, cal.mday,
                                              work, ARRAY_SIZE(work));
    std::wcscat(pBuffer, work);
    std::wcscat(pBuffer, L" ");
    std::wcscat(pBuffer, mpMessage->GetMsg(0x698D, cal.wday));
    std::wcscat(pBuffer, L" ");

    RPTime32 time32 = time;
    u32 year;
    u32 mon;
    u32 mday;
    u32 hour;
    u32 min;
    pSystem->getCalendarTime(&time32, year, mon, mday, hour, min);
    RPSysStringUtility::GetStringHalfSizeTime(hour, min, work,
                                              ARRAY_SIZE(work));
    std::wcscat(pBuffer, work);
}

void RPSportsMailMgr::PostResult(RPSportsPlayer* pPlayer) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    int sport;
    int mode;
    int game;

    if (RPSysSceneCreator::GetInstance()->getSportID() ==
        RPSysSceneCreator::ESportID_Bsb) {
        sport = ESport_Bsb;
    } else if (RPSysSceneCreator::GetInstance()->getSportID() ==
               RPSysSceneCreator::ESportID_Tns) {
        sport = ESport_Tns;
    } else if (RPSysSceneCreator::GetInstance()->getSportID() ==
               RPSysSceneCreator::ESportID_Gol) {
        sport = ESport_Gol;
    } else if (RPSysSceneCreator::GetInstance()->getSportID() ==
               RPSysSceneCreator::ESportID_Box) {
        sport = ESport_Box;
    } else if (RPSysSceneCreator::GetInstance()->getSportID() ==
               RPSysSceneCreator::ESportID_Bow) {
        sport = ESport_Bow;
    }

    if (pPlayer == NULL) {
        mode = EMode_Physical;
    } else {
        if (pStaticMem->mMode == 2) {
            mode = EMode_Normal;
        }
        if (pStaticMem->mMode == 0) {
            mode = EMode_Training;
        }

        // The Tennis messages are in the opposite order
        if (sport == ESport_Tns) {
            if (pStaticMem->mUnkC == 0) {
                game = 2;
            }
            if (pStaticMem->mUnkC == 1) {
                game = 1;
            }
            if (pStaticMem->mUnkC == 2) {
                game = 0;
            }
        } else {
            if (pStaticMem->mUnkC == 0) {
                game = 0;
            }
            if (pStaticMem->mUnkC == 1) {
                game = 1;
            }
            if (pStaticMem->mUnkC == 2) {
                game = 2;
            }
        }
    }

    Post(pPlayer, sport, mode, game, FALSE);
}

void RPSportsMailMgr::PostPhysical(const RPSportsPhysicalMgr::Result* pResult) {
    mMailList.Clear();

    int player = pResult->pAvatar->GetGenInfo().GetPlayerNo();
    if (!mpNwc24Mgr->IsFirstPlay(player)) {
        mMailList.Add(0, 0, 0, 0, 0);
        mpNwc24Mgr->SetFirstPlay(player);
    }

    int diff = pResult->age - pResult->prevAge;
    if (diff < -9) {
        mMailList.Add(0, 0, 30, -1, 42);
    } else if (diff < 0) {
        mMailList.Add(0, 0, 30, -1, 43);
    } else if (diff > 9) {
        mMailList.Add(0, 0, 30, -1, 45);
    } else if (diff > 0) {
        mMailList.Add(0, 0, 30, -1, 44);
    } else {
        mMailList.Add(0, 0, 30, -1, 46);
    }

    PostList(&mMailList, NULL, 0, EMode_Physical, 0, NULL, pResult);
}

void RPSportsMailMgr::Post(void* pArg, int sport, int mode, int game,
                           BOOL all) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    int player;
    RPSportsPlayer* pPlayer = static_cast<RPSportsPlayer*>(pArg);
    RPSysKokeshiIcon* pIcon = pPlayer->GetIcon();

    mMailList.Clear();

    player = pIcon->GetGenInfo().GetPlayerNo();
    if (!mpNwc24Mgr->IsFirstPlay(player) || all) {
        mMailList.Add(0, 0, 0, 0, 0);
        if (!all) {
            mpNwc24Mgr->SetFirstPlay(player);
        }
    }

    if (mode == EMode_Normal) {
        ListNormal(&mMailList, pPlayer, sport, pStaticMem, all);
    }
    if (mode == EMode_Training) {
        ListTraining(&mMailList, pPlayer, sport, pStaticMem, all);
    }

    PostList(&mMailList, pPlayer, sport, mode, game, pStaticMem, NULL);
}
