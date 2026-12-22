#ifndef RP_SPORTS_COMMON_PHYSICAL_TEXT_H
#define RP_SPORTS_COMMON_PHYSICAL_TEXT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>

#include <egg/core.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Text boxes of the fitness test graph and result layouts
 * @details The class name is from upstream's unit name. The member and
 * function names are guesses. RPSportsLytPhysicalMenu and
 * RPSportsLytPhysicalResult create it and set the two layouts directly.
 */
class RPSportsPhysicalText {
public:
    //! Number of graph text boxes
    static const int GRAPH_TEXT_MAX = 15;
    //! Number of graph Y axis labels (after the first fixed texts)
    static const int GRAPH_FIXED_MAX = 8;
    //! Number of text boxes per info row
    static const int INFO_TEXT_MAX = 5;
    //! Number of result text boxes
    static const int RESULT_TEXT_MAX = 10;

public:
    RPSportsPhysicalText();

    /**
     * @brief Loads the sports message file
     */
    void CreateMessage(EGG::Heap* pHeap);

    /**
     * @brief Sets the layouts that hold the text boxes
     */
    void SetLayout(RPSysLayout* pGraphLayout, RPSysLayout* pResultLayout) {
        mpGraphLayout = pGraphLayout;
        mpResultLayout = pResultLayout;
    }

    /**
     * @brief Finds the text boxes and sets their fixed texts
     */
    void Init();

    /**
     * @brief Sets the player name
     */
    void SetName(const wchar_t* pName);

    /**
     * @brief Sets the weekday
     */
    void SetWeek(int week);

    /**
     * @brief Sets the date
     */
    void SetDate(const wchar_t* pDate);

    /**
     * @brief Sets the Wii Fit age shown next to the graph
     */
    void SetSpAge(int age);

    /**
     * @brief Sets the result ages
     */
    void SetResultAge(int age, int prevAge);

    /**
     * @brief Shows the result title
     */
    void SetResultTitle();

    /**
     * @brief Writes the month names under the graph
     *
     * @param month Current month (0-11)
     * @param num Number of months to show (0: one, 1: two, other: three)
     */
    void SetGraphMonths(int month, int num);

    /**
     * @brief Shows the button guide text
     */
    void SetButtonText();

public:
    RPSysLytTextBox* mpGraphTexts[GRAPH_TEXT_MAX];               // at 0x0
    RPSysLytTextBox* mpInfoTexts[2][INFO_TEXT_MAX];               // at 0x3C
    RPSysLytTextBox* mpResultTexts[RESULT_TEXT_MAX];              // at 0x64
    RPSysMessage* mpMessage;                                      // at 0x8C
    RPSysLayout* mpGraphLayout;                                   // at 0x90
    RPSysLayout* mpResultLayout;                                  // at 0x94
};

//! @}

#endif
