#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalText.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <cwchar>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
};

} // namespace

static const MsgId sGraphMsgs[RPSportsPhysicalText::GRAPH_FIXED_MAX + 1] = {
    {0x69DD, 0}, {0x69DC, 0}, {0x69DE, 0}, {0x6BD0, 0}, {0x6979, 0},
    {0x6996, 0}, {0x6982, 0}, {0x6983, 0}, {0x6997, 0},
};

static const MsgId sMonthMsgs[12] = {
    {0x6B08, 0}, {0x6B08, 1}, {0x6B08, 2},  {0x6B08, 3},
    {0x6B08, 4}, {0x6B08, 5}, {0x6B08, 6},  {0x6B08, 7},
    {0x6B08, 8}, {0x6B08, 9}, {0x6B08, 10}, {0x6B08, 11},
};

static const MsgId sWeekMsgs[7] = {
    {0x698D, 0}, {0x698D, 1}, {0x698D, 2}, {0x698D, 3},
    {0x698D, 4}, {0x698D, 5}, {0x698D, 6},
};

static const MsgId sInfoMsgs[6] = {
    {0x6A72, 0}, {0x6A73, 0}, {0x6A74, 0},
    {0x6A75, 0}, {0x6A76, 0}, {0x6A77, 0},
};

static const MsgId sResultMsgs[RPSportsPhysicalText::RESULT_TEXT_MAX] = {
    {0x6A40, 0}, {0x6A40, 0}, {0x6A40, 0}, {0x6BD1, 0}, {0x6BD1, 0},
    {0x6BD1, 0}, {0x6B6C, 0}, {0x6B6C, 0}, {0x6B6C, 0}, {0x6B6C, 0},
};

static const char* sGraphTextNames[RPSportsPhysicalText::GRAPH_TEXT_MAX + 1] = {
    "T_tGraph_00",     "T_tGraph_01",     "T_tGraph_02",
    "T_measure_00",    "T_fTtestBnr_00",  "T_button_01",
    "T_spAge_00",      "T_spAge_02",      "T_txtLGraphY_00",
    "T_txtLGraphY_01", "T_txtLGraphY_02", "T_txtLGraphY_03",
    "T_txtLGraphY_04", "T_txtLGraphY_05", "T_txtLGraphY_06",
};

static const char* sInfoTextNames[2][RPSportsPhysicalText::INFO_TEXT_MAX] = {
    {"T__txtLGraphX_00", "T__txtLGraphX_01", "T__txtLGraphX_02",
     "T__txtLGraphX_03", "T__txtLGraphX_04"},
    {"T_name_00", "T_spAge_01", "T_date_00", "T_week_00", "T_result_00"},
};

static const wchar_t* sGraphYTexts[RPSportsPhysicalText::GRAPH_TEXT_MAX -
                                   RPSportsPhysicalText::GRAPH_FIXED_MAX + 1] = {
    L"20-", L"30-", L"40-", L"50-", L"60-", L"70-", L"80-",
};

static const char* sResultTextNames[RPSportsPhysicalText::RESULT_TEXT_MAX] = {
    "T_resultBnr_00", "T_resultBnr_01", "T_resultBnr_02", "T_resultSpAge_00",
    "T_SpAgeEf_00",   "T_SpAgeEf_01",   "T_resultAge_00", "T_AgeEf_01",
    "T_AgeEf_00",     "T_resultAge_01",
};

RPSportsPhysicalText::RPSportsPhysicalText() {}

/**
 * @brief Loads the sports message file
 */
void RPSportsPhysicalText::CreateMessage(EGG::Heap* /* pHeap */) {
    void* pBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pBinary);
}

/**
 * @brief Finds the text boxes and sets their fixed texts
 */
void RPSportsPhysicalText::Init() {
    for (int i = 0; i < GRAPH_FIXED_MAX; i++) {
        mpGraphTexts[i] = mpGraphLayout->findTextBox(sGraphTextNames[i]);
        mpGraphTexts[i]->setMessage(mpMessage, sGraphMsgs[i].group,
                                    sGraphMsgs[i].idx);
    }

    for (int i = GRAPH_FIXED_MAX; i < GRAPH_TEXT_MAX; i++) {
        mpGraphTexts[i] = mpGraphLayout->findTextBox(sGraphTextNames[i]);
        mpGraphTexts[i]->setText(sGraphYTexts[i - GRAPH_FIXED_MAX]);
    }

    wchar_t empty[10] = {0};

    for (int i = 0; i < INFO_TEXT_MAX; i++) {
        mpInfoTexts[0][i] = mpGraphLayout->findTextBox(sInfoTextNames[0][i]);
        mpInfoTexts[0][i]->setText(empty);
    }

    for (int i = 0; i < INFO_TEXT_MAX; i++) {
        mpInfoTexts[1][i] = mpGraphLayout->findTextBox(sInfoTextNames[1][i]);
        mpInfoTexts[1][i]->setText(empty);
    }

    for (int i = 0; i < RESULT_TEXT_MAX; i++) {
        mpResultTexts[i] = mpResultLayout->findTextBox(sResultTextNames[i]);
        mpResultTexts[i]->setMessage(mpMessage, sResultMsgs[i].group,
                                     sResultMsgs[i].idx);
    }
}

/**
 * @brief Sets the player name
 */
void RPSportsPhysicalText::SetName(const wchar_t* pName) {
    mpInfoTexts[1][0]->setText(pName);
}

/**
 * @brief Sets the weekday
 */
void RPSportsPhysicalText::SetWeek(int week) {
    mpInfoTexts[1][3]->setMessage(mpMessage, sWeekMsgs[week].group,
                                  sWeekMsgs[week].idx);
}

/**
 * @brief Sets the date
 */
void RPSportsPhysicalText::SetDate(const wchar_t* pDate) {
    mpInfoTexts[1][2]->setText(pDate);
}

/**
 * @brief Sets the Wii Fit age shown next to the graph
 */
void RPSportsPhysicalText::SetSpAge(int age) {
    wchar_t text[100];
    std::swprintf(text, 100, L"%d", age);
    mpInfoTexts[1][1]->setText(text);
}

/**
 * @brief Sets the result ages
 */
void RPSportsPhysicalText::SetResultAge(int age, int prevAge) {
    wchar_t ageText[100];
    wchar_t prevText[100];

    std::swprintf(ageText, 100, L"%d", age);
    std::swprintf(prevText, 100, L"%d", prevAge);

    for (int i = 6; i < 9; i++) {
        mpResultTexts[i]->setMessage(mpMessage, sResultMsgs[i].group,
                                     sResultMsgs[i].idx, 1, ageText);
    }

    mpResultTexts[9]->setMessage(mpMessage, sResultMsgs[7].group,
                                 sResultMsgs[7].idx, 1, prevText);
}

/**
 * @brief Shows the result title
 */
void RPSportsPhysicalText::SetResultTitle() {
    mpInfoTexts[1][4]->setMessage(mpMessage, sInfoMsgs[5].group,
                                  sInfoMsgs[5].idx);
}

/**
 * @brief Writes the month names under the graph
 *
 * @param month Current month (0-11)
 * @param num Number of months to show (0: one, 1: two, other: three)
 */
void RPSportsPhysicalText::SetGraphMonths(int month, int num) {
    int prev = (month + 11) % 12;
    int prev2 = (month + 10) % 12;
    wchar_t empty[10] = {0};

    for (int i = 0; i < INFO_TEXT_MAX; i++) {
        mpInfoTexts[0][i]->setText(empty);
    }

    if (num == 0) {
        mpInfoTexts[0][2]->setMessage(mpMessage, sMonthMsgs[month].group,
                                      sMonthMsgs[month].idx);
    } else if (num == 1) {
        mpInfoTexts[0][3]->setMessage(mpMessage, sMonthMsgs[month].group,
                                      sMonthMsgs[month].idx);
        mpInfoTexts[0][1]->setMessage(mpMessage, sMonthMsgs[prev].group,
                                      sMonthMsgs[prev].idx);
    } else {
        mpInfoTexts[0][4]->setMessage(mpMessage, sMonthMsgs[month].group,
                                      sMonthMsgs[month].idx);
        mpInfoTexts[0][2]->setMessage(mpMessage, sMonthMsgs[prev].group,
                                      sMonthMsgs[prev].idx);
        mpInfoTexts[0][0]->setMessage(mpMessage, sMonthMsgs[prev2].group,
                                      sMonthMsgs[prev2].idx);
    }
}

/**
 * @brief Shows the button guide text
 */
void RPSportsPhysicalText::SetButtonText() {
    mpGraphTexts[5]->setMessage(mpMessage, sGraphMsgs[GRAPH_FIXED_MAX].group,
                                sGraphMsgs[GRAPH_FIXED_MAX].idx);
}
