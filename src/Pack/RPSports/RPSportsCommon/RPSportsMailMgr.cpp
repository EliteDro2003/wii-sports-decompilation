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

//! Skill level from which a new record in Bowling or Golf gets a mail
#define BEST_SKILL_MIN 500.0f

RPSportsMailMgr* RPSportsMailMgr::spInstance;

void RPSportsMailMgr::CreateInstance() {
    spInstance = new RPSportsMailMgr();
}

void RPSportsMailMgr::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPSportsMailMgr::~RPSportsMailMgr() {}

/**
 * @brief Prepares the manager for posting
 *
 * @param pMessage Messages of sports_message.bmg
 * @param pHeap Heap to use for allocations
 */
void RPSportsMailMgr::Init(RPSysMessage* pMessage, EGG::Heap* pHeap) {
    mpNwc24Mgr = new (pHeap, 4) RPSportsNwc24Manager(pHeap);
    mpMessage = pMessage;
    mIsUnlimited = false;
}

void RPSportsMailMgr::Exit() {}

void RPSportsMailMgr::Calc() {}

/**
 * @brief Lists the mails of a normal game
 *
 * @param[out] pList Mail list
 * @param pPlayer Player
 * @param sport Sport (ESport)
 * @param pStaticMem Holds the Golf course
 * @param all Whether to list all mails of the sport
 */
void RPSportsMailMgr::ListNormal(MailList* pList, RPSportsPlayer* pPlayer,
                                 int sport, RPSportsStaticMem* pStaticMem,
                                 BOOL all) {
    // Became a pro
    if ((!pPlayer->IsInitPro() && pPlayer->IsPro()) || all) {
        pList->Add(0, 0, EMail_Pro, EMail_Pro, EMail_Pro);
    }

    // No longer a pro
    if ((pPlayer->IsInitPro() && !pPlayer->IsPro()) || all) {
        pList->Add(0, 0, EMail_ProLost, EMail_ProLost, EMail_ProLost);
    }

    // New record in Bowling, but not for the first game
    if ((pPlayer->GetStandardPlayCount() > 1 &&
         pPlayer->GetSkillLevel(0) >= BEST_SKILL_MIN) ||
        all) {
        if (sport == ESport_Bow) {
            if (pPlayer->GetInitBowStandardBest() <
                    pPlayer->GetBowStandardBest() ||
                all) {
                pList->Add(0, 0, EMail_Best, EMail_Best, EMail_Best);
            }
        }
    }

    // New record on this Golf course. A record of 99 means that the player had
    // not finished it before. The lower score is better
    if ((pPlayer->GetInitGolStandardBest(
             static_cast<ECourse>(pStaticMem->GetGolCourse())) != 99 &&
         pPlayer->GetSkillLevel(0) >= BEST_SKILL_MIN) ||
        all) {
        if (sport == ESport_Gol) {
            ECourse course = static_cast<ECourse>(pStaticMem->GetGolCourse());

            if (pPlayer->GetInitGolStandardBest(course) >
                    pPlayer->GetGolStandardBest(course) ||
                all) {
                pList->Add(0, 0, EMail_Best, EMail_Best, EMail_Best);
            }
        }
    }

    // First win against the champion
    if (sport == ESport_Tns || sport == ESport_Bsb || sport == ESport_Box) {
        if (all || pPlayer->mFirstChampion) {
            pList->Add(0, 0, EMail_Champion, EMail_Champion,
                       EMail_Champion);
        }
    }

    // Perfect game
    if (sport == ESport_Bow) {
        if (pPlayer->mIsPerfectGame || all) {
            pList->Add(0, 0, EMail_Feat, EMail_None, EMail_Feat);
        }
    }

    // Holes in one, with one mail for each
    if (sport == ESport_Gol) {
        s16 count = pPlayer->GetGolAceCount();

        int num = 0;
        for (int i = 0; i < 9; i++) {
            if (pPlayer->HasHoleInOne(i + 1)) {
                num++;
            }
        }

        // The total already includes every one of this game. Go back to the
        // number of the first one
        if (num > 1) {
            count -= num - 1;
        }

        for (int i = 0; i < 9; i++) {
            if (pPlayer->HasHoleInOne(i + 1) || (i == 0 && all)) {
                pList->Add(i, count++, EMail_Feat, EMail_None, EMail_Feat);
            }
        }
    }
}

/**
 * @brief Lists the mails of a training game
 *
 * @param[out] pList Mail list
 * @param pPlayer Player
 * @param all Whether to list all mails of the mode
 */
void RPSportsMailMgr::ListTraining(MailList* pList, RPSportsPlayer* pPlayer,
                                   int /* sport */,
                                   RPSportsStaticMem* /* pStaticMem */,
                                   BOOL all) {
    // The messages start with the best medal
    pList->medal = 4 - pPlayer->GetTrainingMedal();
    if (all && pPlayer->GetTrainingMedal() == 0) {
        pList->medal = 0;
    }

    // New medal, silver or better
    if ((pPlayer->mIsNewMedal || all) &&
        (pPlayer->GetTrainingMedal() >= 2 || all)) {
        pList->Add(0, 0, EMail_Medal, EMail_Medal, EMail_Medal);
    }

    // Now a gold medal or better in every training game
    if (all || (pPlayer->mNewMedalLevel[3] && !pPlayer->mNewMedalLevel[4])) {
        pList->Add(0, 0, EMail_AllGold, EMail_None, EBody_AllGold);
    }

    // Now a platinum medal in every training game
    if (all || pPlayer->mNewMedalLevel[4]) {
        pList->Add(0, 0, EMail_AllPlatinum, EMail_None,
                   EBody_AllPlatinum);
    }

    // New record, with a gold medal or better and not for the first game
    if ((pPlayer->mIsNewRecord && pPlayer->GetTrainingMedal() >= 3 &&
         pPlayer->GetTrainingPlayCount() > 1) ||
        all) {
        pList->Add(0, 0, EMail_TrainingBest, EMail_TrainingBest,
                   EMail_TrainingBest);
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

/**
 * @brief Builds and posts the listed mails
 * @details Does nothing when the Mii is not from the Mii Channel, for example
 * for a guest.
 *
 * @param pList Mails to post
 * @param pPlayer Player (NULL in the fitness test)
 * @param sport Sport (ESport)
 * @param game Training game, in the order of the messages
 * @param pStaticMem Holds the Golf course (NULL in the fitness test)
 * @param pPhysical Fitness test result (NULL in the other modes)
 */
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

    // Course, in the order of the messages
    int course = 0;
    if (pStaticMem != NULL) {
        if (static_cast<ECourse>(pStaticMem->GetGolCourse()) ==
            RPSportsPlayerData::ECourse_NineHole) {
            course = 3;
        }
        if (static_cast<ECourse>(pStaticMem->GetGolCourse()) ==
            RPSportsPlayerData::ECourse_Beginner) {
            course = 0;
        }
        if (static_cast<ECourse>(pStaticMem->GetGolCourse()) ==
            RPSportsPlayerData::ECourse_Intermediate) {
            course = 1;
        }
        if (static_cast<ECourse>(pStaticMem->GetGolCourse()) ==
            RPSportsPlayerData::ECourse_Expert) {
            course = 2;
        }
    }

    RPSysSystem* pSystem = RPSysSystem::GetInstance();
    RPTime16 date = pSystem->getCalendarTime16();
    GetDateString(dateStr, ARRAY_SIZE(dateStr), date,
                  pSystem->getCalendarTime32());

    // The fitness test mail is dated by the test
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

        // Title. In most groups the messages of a sport start at a multiple
        // of ten
        {
            u32 group = EMsgGroup_Title + pMail->title;
            u32 idx = 0;
            if (group == EMsgGroup_Title + EMail_Medal) {
                idx = medal;
            }
            if (group == EMsgGroup_Title + EMail_Feat) {
                idx = sport * 10;
            }
            GetString(group, idx, title, ARRAY_SIZE(title), &arg);
        }

        // Name of the paper
        if (pMail->title != EMail_Physical) {
            GetString(EMsgGroup_Paper, 0, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            std::wcscat(body, L"\n");
        }

        // Headline
        if (pMail->headline != EMail_None) {
            u32 group = EMsgGroup_Headline + pMail->headline;
            u32 idx = 0;
            if (group == EMsgGroup_Headline + EMail_Pro ||
                group == EMsgGroup_Headline + EMail_ProLost ||
                group == EMsgGroup_Headline + EMail_Best ||
                group == EMsgGroup_Headline + EMail_Champion) {
                idx = sport * 10;
            }
            // Three games with four medals each, and a gap of eight
            if (group == EMsgGroup_Headline + EMail_Medal) {
                idx = (medal + game * 4) + sport * 20;
            }
            if (group == EMsgGroup_Headline + EMail_TrainingBest) {
                idx = game + sport * 10;
            }
            GetString(group, idx, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            std::wcscat(body, L"\n");
        }

        // Date
        if (pMail->title != EMail_Physical) {
            GetString(EMsgGroup_Date, 0, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            AddNewLine(body, 2);
        }

        // Body text
        {
            u32 group = EMsgGroup_Body + pMail->body;
            u32 idx = 0;
            if (group == EMsgGroup_Body + EMail_Pro ||
                group == EMsgGroup_Body + EMail_ProLost ||
                group == EMsgGroup_Body + EMail_Champion) {
                idx = sport * 10;
            }
            if (group == EMsgGroup_Body + EMail_TrainingBest) {
                idx = game + sport * 10;
            }
            if (group == EMsgGroup_Body + EMail_Medal) {
                idx = (medal + game * 4) + sport * 20;
            }
            // The holes and the courses of Golf start at 30
            if (group == EMsgGroup_Body + EMail_Feat) {
                if (sport == ESport_Bow) {
                    idx = 50;
                } else {
                    idx = 30 + pMail->hole;
                }
            }
            if (group == EMsgGroup_Body + EMail_Best) {
                idx = 20;
                if (sport != ESport_Bow) {
                    idx = 30 + course;
                }
            }

            if (pMail->body >= EBody_AgeMuchYounger &&
                pMail->body <= EBody_AgeSame) {
                // Fitness age, and its change if there is one
                GetString(EMsgGroup_BodyPhysical, 0, work, ARRAY_SIZE(work),
                          &arg);
                std::wcscat(body, work);
                AddNewLine(body, 2);

                GetString(EMsgGroup_BodyAge, 0, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");

                if (pMail->body != EBody_AgeSame) {
                    Append(body, L"\n");
                    GetString(EMsgGroup_BodyAgeDiff,
                              pMail->body - EBody_AgeMuchYounger, work,
                              ARRAY_SIZE(work), &arg);
                    std::wcscat(body, work);
                    std::wcscat(body, L"\n");
                }
            } else {
                GetString(group, idx, work, ARRAY_SIZE(work), &arg);
                std::wcscat(body, work);
                std::wcscat(body, L"\n");

                // Old and new record
                if (pMail->body == EMail_Best) {
                    Append(body, L"\n");
                    GetString(EMsgGroup_BodyBest, 0, work, ARRAY_SIZE(work),
                              &arg);
                    std::wcscat(body, work);
                    std::wcscat(body, L"\n");
                }

                // Home runs come with a distance, Hitting the Green is a
                // distance
                if (pMail->body == EMail_TrainingBest) {
                    Append(body, L"\n");
                    u32 scoreIdx = 0;
                    if (sport == ESport_Bsb && game == 0) {
                        scoreIdx = 1;
                    }
                    if (sport == ESport_Gol && game == 1) {
                        scoreIdx = 2;
                    }
                    GetString(EMsgGroup_BodyTrainingBest, scoreIdx, work,
                              ARRAY_SIZE(work), &arg);
                    std::wcscat(body, work);
                    std::wcscat(body, L"\n");
                }
            }
        }

        // Statistics: a heading and then one message per line
        if (pMail->title != EMail_Debut && pMail->title != EMail_AllGold &&
            pMail->title != EMail_AllPlatinum) {
            Append(body, L"\n");

            u32 group = EMsgGroup_Info + pMail->title;
            u32 idx = 0;
            if (group == EMsgGroup_Info + EMail_Pro ||
                group == EMsgGroup_Info + EMail_ProLost ||
                group == EMsgGroup_Info + EMail_Best ||
                group == EMsgGroup_Info + EMail_Champion) {
                idx = sport * 10;
            }
            // The only line: number of perfect games or holes in one
            if (group == EMsgGroup_Info + EMail_Feat) {
                idx = sport == ESport_Bow;
            }
            GetString(group, idx, work, ARRAY_SIZE(work), &arg);
            std::wcscat(body, work);
            std::wcscat(body, L"\n");

            // Skill level, date of the first game and number of games
            if (group == EMsgGroup_Info + EMail_Pro ||
                group == EMsgGroup_Info + EMail_ProLost ||
                group == EMsgGroup_Info + EMail_Best) {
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

            // The same three lines. All sports use the ones of Tennis
            if (group == EMsgGroup_Info + EMail_Champion) {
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

            // Medal, date of the first game and number of games
            if (group == EMsgGroup_Info + EMail_TrainingBest) {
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

            // Record, date of the first game and number of games
            if (group == EMsgGroup_Info + EMail_Medal) {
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

            // Dates of this and the first test, number of tests and a text
            // about the fitness test
            if (group == EMsgGroup_Info + EMail_Physical) {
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
        const s32 rareTitles[] = {EMail_AllGold, EMail_AllPlatinum, EMail_Feat};
        RPSportsNwc24Manager::EMailType type =
            RPSportsNwc24Manager::EMailType_Normal;
        for (int j = 0; j < ARRAY_SIZE(rareTitles); j++) {
            if (pMail->title == rareTitles[j]) {
                type = RPSportsNwc24Manager::EMailType_Rare;
            }
        }

        mpNwc24Mgr->CommitMail(
            title, body, date, arg.pAvatar,
            mIsUnlimited ? RPSportsNwc24Manager::EMailType_Unlimited : type,
            0);
    }
}

/**
 * @brief Appends a date and its day of the week to a string
 *
 * @param[in,out] pBuffer String
 * @param date Date
 */
void RPSportsMailMgr::AppendDate(wchar_t* pBuffer, RPTime16 date) {
    OSCalendarTime time = RPSportsPhysicalMgr::GetCalendarTime(date);
    time.month++;

    wchar_t work[0x80];
    RPSysStringUtility::GetStringHalfSizeDate(time.year, time.month, time.mday,
                                              work, ARRAY_SIZE(work));
    std::wcscat(pBuffer, work);
    std::wcscat(pBuffer, L" ");
    std::wcscat(pBuffer, mpMessage->GetMsg(EMsgGroup_WeekDay, time.wday));
}

/**
 * @brief Writes a message with its arguments filled in
 * @details The group and the index decide which values of pArg the message
 * needs.
 *
 * @param group Message group ID
 * @param idx Message index
 * @param[out] pBuffer Text buffer
 * @param size Text buffer size, in characters
 * @param pArg Values for the message
 */
void RPSportsMailMgr::GetString(u32 group, u32 idx, wchar_t* pBuffer, u32 size,
                                MsgArg* pArg) {
    enum { ARG_MAX = 8, ARG_SIZE = 0x80 };

    // Messages that name the player
    const u32 nameGroups[] = {
        EMsgGroup_Body + EMail_Debut,   EMsgGroup_Body + EMail_Pro,
        EMsgGroup_Body + EMail_ProLost, EMsgGroup_BodyPhysical,
        EMsgGroup_Body + EBody_AllGold, EMsgGroup_Body + EBody_AllPlatinum,
    };
    // Messages that name the player, with a title for pros
    const u32 proNameGroups[] = {
        EMsgGroup_Body + EMail_Best,
        EMsgGroup_Body + EMail_TrainingBest,
        EMsgGroup_Body + EMail_Medal,
        EMsgGroup_Body + EMail_Feat,
    };

    wchar_t args[ARG_MAX][ARG_SIZE];
    wchar_t dateStr[0x80];

    RPSportsPlayer* pPlayer = pArg->pPlayer;
    int sport = pArg->sport;
    const RPSysAvatar* pAvatar = pArg->pAvatar;
    const RPSportsPhysicalMgr::Result* pPhysical = pArg->pPhysical;
    RPSportsStaticMem* pStaticMem = pArg->pStaticMem;

    const wchar_t* pMsg = mpMessage->GetMsg(group, idx);
    RPSysTagProcessor* pTagProcessor = RPSysTagProcessor::GetInstance();

    // Current date
    if (group == EMsgGroup_Date) {
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, pArg->pDate);
        return;
    }

    for (int i = 0; i < ARRAY_SIZE(nameGroups); i++) {
        if (group == nameGroups[i]) {
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2,
                                        pAvatar->GetAdditionalInfo().name,
                                        mpMessage->GetMsg(EMsgGroup_NameAmateur,
                                                          0));
            return;
        }
    }

    for (int i = 0; i < ARRAY_SIZE(proNameGroups); i++) {
        if (group == proNameGroups[i]) {
            if (pPlayer->IsPro()) {
                pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2,
                                            pAvatar->GetAdditionalInfo().name,
                                            mpMessage->GetMsg(EMsgGroup_NamePro,
                                                              0));
            } else {
                pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2,
                                            pAvatar->GetAdditionalInfo().name,
                                            mpMessage->GetMsg(
                                                EMsgGroup_NameAmateur, 0));
            }
            return;
        }
    }

    // First win against the champion, who is CPU player 0
    if (group == EMsgGroup_Body + EMail_Champion) {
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
                                        mpMessage->GetMsg(EMsgGroup_NamePro, 0),
                                        pChampion);
        } else {
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 3,
                                        pAvatar->GetAdditionalInfo().name,
                                        mpMessage->GetMsg(EMsgGroup_NameAmateur,
                                                          0),
                                        pChampion);
        }
        return;
    }

    // Skill level
    if (group >= EMsgGroup_Info + EMail_Pro &&
        group <= EMsgGroup_Info + EMail_Champion && idx % 10 == 5) {
        RPSysStringUtility::GetStringHalfSizeNumber(
            static_cast<s32>(pPlayer->GetSkillLevel(0)), dateStr,
            ARRAY_SIZE(dateStr));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Date of the first game
    if (group >= EMsgGroup_Info + EMail_Pro &&
        group <= EMsgGroup_Info + EMail_Champion && idx % 10 == 6) {
        RPTime16 date = pPlayer->GetStandardFirstDate();
        dateStr[0] = L'\0';
        AppendDate(dateStr, date);
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Number of games, or of holes in Golf. The units have the singular first
    if (group >= EMsgGroup_Info + EMail_Pro &&
        group <= EMsgGroup_Info + EMail_Champion && idx % 10 == 7) {
        if (sport == ESport_Tns) {
            s32 count = pPlayer->GetStandardPlayCount();
            RPSysStringUtility::GetStringHalfSizeNumber(count, args[0],
                                                        ARG_SIZE);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            EMsgGroup_UnitSet,
                            1 - RPSysStringUtility::IsSingular(count)));
        } else if (sport == ESport_Gol) {
            s32 count = pPlayer->GetStandardPlayCount();
            RPSysStringUtility::GetStringHalfSizeNumber(count, args[0],
                                                        ARG_SIZE);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            EMsgGroup_UnitHole,
                            1 - RPSysStringUtility::IsSingular(count)));
        } else {
            s32 count = pPlayer->GetStandardPlayCount();
            RPSysStringUtility::GetStringHalfSizeNumber(count, args[0],
                                                        ARG_SIZE);
            std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitTimes, 0));
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Old and new record
    if (group == EMsgGroup_BodyBest) {
        if (sport == ESport_Bow) {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetInitBowStandardBest(), args[0], ARG_SIZE);
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetBowStandardBest(), args[1], ARG_SIZE);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetInitGolStandardBest(
                    static_cast<ECourse>(pStaticMem->GetGolCourse())),
                args[0], ARG_SIZE, true);
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetGolStandardBest(
                    static_cast<ECourse>(pStaticMem->GetGolCourse())),
                args[1], ARG_SIZE, true);
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Number of perfect games or holes in one
    if (group == EMsgGroup_Info + EMail_Feat) {
        if (sport == ESport_Bow) {
            RPSysStringUtility::GetStringHalfSizeNumber(
                pPlayer->GetBowPerfectCount(), args[0], ARG_SIZE);
            std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitTimes, 0));
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(pArg->count, args[0],
                                                        ARG_SIZE);
            std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitTimes, 0));
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Date of the first training game
    if ((group == EMsgGroup_Info + EMail_TrainingBest ||
         group == EMsgGroup_Info + EMail_Medal) &&
        idx % 10 == 5) {
        RPTime16 date = pPlayer->GetTrainingFirstDate();
        dateStr[0] = L'\0';
        AppendDate(dateStr, date);
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, dateStr);
        return;
    }

    // Number of training games
    if ((group == EMsgGroup_Info + EMail_TrainingBest ||
         group == EMsgGroup_Info + EMail_Medal) &&
        idx % 10 == 6) {
        RPSysStringUtility::GetStringHalfSizeNumber(
            pPlayer->GetTrainingPlayCount(), args[0], ARG_SIZE);
        std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitTimes, 0));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Old and new training record
    if (group == EMsgGroup_BodyTrainingBest) {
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
            RPSysStringUtility::GetStringHalfSizeNumber(value, args[0],
                                                        ARG_SIZE);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            EMsgGroup_UnitHomer,
                            1 - RPSysStringUtility::IsSingular(value)));
            prevBest.GetString(1, args[2], ARG_SIZE, true);
            std::wcscpy(args[3], mpMessage->GetMsg(EMsgGroup_UnitFeet, 0));

            value = best.GetValue(0);
            RPSysStringUtility::GetStringHalfSizeNumber(value, args[4],
                                                        ARG_SIZE);
            std::wcscpy(args[5],
                        mpMessage->GetMsg(
                            EMsgGroup_UnitHomer,
                            1 - RPSysStringUtility::IsSingular(value)));
            best.GetString(1, args[6], ARG_SIZE, true);
            std::wcscpy(args[7], mpMessage->GetMsg(EMsgGroup_UnitFeet, 0));

            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 8, args[0],
                                        args[1], args[2], args[3], args[4],
                                        args[5], args[6], args[7]);
        } else if (isText) {
            prevBest.GetString(0, args[0], ARG_SIZE, true);
            best.GetString(0, args[1], ARG_SIZE, true);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                        args[1]);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(prevBest.GetValue(0),
                                                        args[0], ARG_SIZE);
            RPSysStringUtility::GetStringHalfSizeNumber(best.GetValue(0),
                                                        args[1], ARG_SIZE);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                        args[1]);
        }
        return;
    }

    // Training record
    if (group == EMsgGroup_Info + EMail_Medal &&
        (idx == 1 || idx == 2 || idx == 3)) {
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
            RPSysStringUtility::GetStringHalfSizeNumber(value, args[0],
                                                        ARG_SIZE);
            std::wcscpy(args[1],
                        mpMessage->GetMsg(
                            EMsgGroup_UnitHomer,
                            1 - RPSysStringUtility::IsSingular(value)));
            best.GetString(1, args[2], ARG_SIZE, true);
            std::wcscpy(args[3], mpMessage->GetMsg(EMsgGroup_UnitFeet, 0));
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 4, args[0],
                                        args[1], args[2], args[3]);
        } else if (isText) {
            best.GetString(0, args[0], ARG_SIZE, true);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, args[0]);
        } else {
            RPSysStringUtility::GetStringHalfSizeNumber(best.GetValue(0),
                                                        args[0], ARG_SIZE);
            pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 1, args[0]);
        }
        return;
    }

    // Fitness age
    if (group == EMsgGroup_BodyAge) {
        RPSysStringUtility::GetStringHalfSizeNumber(pPhysical->age, args[0],
                                                    ARG_SIZE);
        std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitAge, 0));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Change of the fitness age
    if (group == EMsgGroup_BodyAgeDiff) {
        s32 diff = std::abs(pPhysical->age - pPhysical->prevAge);
        RPSysStringUtility::GetStringHalfSizeNumber(diff, args[0], ARG_SIZE);
        if (RPSysStringUtility::IsSingular(diff)) {
            std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitYear, 1));
        } else {
            std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitYear, 0));
        }
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Dates of the fitness tests
    if (group == EMsgGroup_Info + EMail_Physical && (idx == 1 || idx == 2)) {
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
    if (group == EMsgGroup_Info + EMail_Physical && idx == 3) {
        RPSysStringUtility::GetStringHalfSizeNumber(pPhysical->count, args[0],
                                                    ARG_SIZE);
        std::wcscpy(args[1], mpMessage->GetMsg(EMsgGroup_UnitTimes, 0));
        pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 2, args[0],
                                    args[1]);
        return;
    }

    // Everything else has no arguments
    pTagProcessor->PreProcessEx(pMsg, pBuffer, size, NULL, 0);
}

/**
 * @brief Writes a date, its day of the week and a time
 *
 * @param[out] pBuffer Text buffer
 * @param date Date
 * @param time Time of day (its date is not used)
 */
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
    std::wcscat(pBuffer, mpMessage->GetMsg(EMsgGroup_WeekDay, cal.wday));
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

/**
 * @brief Posts the mails of the game that has just ended
 * @details The result sequence calls this for each player after a normal game,
 * and for the current player after a training game.
 *
 * @param pPlayer Player
 */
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
        if (pStaticMem->mMode == RPSportsBaseScene::EMode_Normal) {
            mode = EMode_Normal;
        }
        if (pStaticMem->mMode == RPSportsBaseScene::EMode_Training) {
            mode = EMode_Training;
        }

        // The Tennis messages are in the opposite order
        if (sport == ESport_Tns) {
            if (pStaticMem->mGame == 0) {
                game = 2;
            }
            if (pStaticMem->mGame == 1) {
                game = 1;
            }
            if (pStaticMem->mGame == 2) {
                game = 0;
            }
        } else {
            if (pStaticMem->mGame == 0) {
                game = 0;
            }
            if (pStaticMem->mGame == 1) {
                game = 1;
            }
            if (pStaticMem->mGame == 2) {
                game = 2;
            }
        }
    }

    Post(pPlayer, sport, mode, game, FALSE);
}

/**
 * @brief Posts the mails of a finished fitness test
 *
 * @param pResult Test result
 */
void RPSportsMailMgr::PostPhysical(const RPSportsPhysicalMgr::Result* pResult) {
    mMailList.Clear();

    int player = pResult->pAvatar->GetGenInfo().GetPlayerNo();
    // IsFirstPlay is true after the first game or fitness test
    if (!mpNwc24Mgr->IsFirstPlay(player)) {
        mMailList.Add(0, 0, EMail_Debut, EMail_Debut, EMail_Debut);
        mpNwc24Mgr->SetFirstPlay(player);
    }

    int diff = pResult->age - pResult->prevAge;
    if (diff < -9) {
        mMailList.Add(0, 0, EMail_Physical, EMail_None, EBody_AgeMuchYounger);
    } else if (diff < 0) {
        mMailList.Add(0, 0, EMail_Physical, EMail_None, EBody_AgeYounger);
    } else if (diff > 9) {
        mMailList.Add(0, 0, EMail_Physical, EMail_None, EBody_AgeMuchOlder);
    } else if (diff > 0) {
        mMailList.Add(0, 0, EMail_Physical, EMail_None, EBody_AgeOlder);
    } else {
        mMailList.Add(0, 0, EMail_Physical, EMail_None, EBody_AgeSame);
    }

    PostList(&mMailList, NULL, 0, EMode_Physical, 0, NULL, pResult);
}

/**
 * @brief Posts the mails of a player's game
 *
 * @param pArg Player (RPSportsPlayer). The type is a guess: the build only
 * matches when the pointer goes through a cast
 * @param sport Sport (ESport)
 * @param mode Game mode (EMode)
 * @param game Training game, in the order of the messages
 * @param all Whether to post every mail of the mode, for testing. The only
 * caller passes FALSE
 */
void RPSportsMailMgr::Post(void* pArg, int sport, int mode, int game,
                           BOOL all) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    int player;
    RPSportsPlayer* pPlayer = static_cast<RPSportsPlayer*>(pArg);
    RPSysKokeshiIcon* pIcon = pPlayer->GetIcon();

    mMailList.Clear();

    player = pIcon->GetGenInfo().GetPlayerNo();
    if (!mpNwc24Mgr->IsFirstPlay(player) || all) {
        mMailList.Add(0, 0, EMail_Debut, EMail_Debut, EMail_Debut);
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
