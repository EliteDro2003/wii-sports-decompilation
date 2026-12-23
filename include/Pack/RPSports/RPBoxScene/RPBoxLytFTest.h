#ifndef RP_SPORTS_BOX_LYT_F_TEST_H
#define RP_SPORTS_BOX_LYT_F_TEST_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsLytBase.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPSysKokeshiIcon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Score of the fitness test and trainings (guess)
 */
class RPBoxLytFTest : public RPSportsLytBase {
public:
    virtual void Create();                        // at 0xC
    virtual void LoadResource(const char* pName); // at 0x14
    virtual void Reset();                         // at 0x18
    virtual void Draw();                          // at 0x1C
    virtual void Calc();                          // at 0x20
    virtual void Exit();                          // at 0x24

    void Open(int kind);
    void Close(int kind);
    /**
     * @brief Shows a score
     *
     * @param isAdd Whether to use the second set of text boxes
     */
    void SetScore(int score, BOOL isAdd);
    /**
     * @brief Turns the hand of the timer
     *
     * @param scale Remaining time from 0 to 1
     */
    void SetScale(f32 scale);

private:
    enum {
        cAnm_InTraining,
        cAnm_In,
        cAnm_Hand,
        cAnm_Count,
        cAnm_Point0,
        cAnm_Point1,
        cAnm_Out,
        cAnmNum
    };

    enum {
        cPane_Box,
        cPane_FTest0,
        cPane_Score0,
        cPane_TScore0,
        cPane_Score1,
        cPane_TScore1,
        cPane_Trainer0,
        cPane_Trainer1,
        cPane_FTest1,
        cPane_TScore2,
        cPane_TScore4,
        cPane_FTest2,
        cPane_TScore3,
        cPane_TimeWBase,
        cPane_TimeBase,
        cPane_Hand,
        cPaneNum
    };

    enum { cTextBoxNum = 10 };

    /**
     * @brief Kind of training
     */
    enum EKind {
        cKind_None,
        cKind_1,
        cKind_2,
        cKind_3,
    };

    /**
     * @brief Hides everything that depends on the kind of training
     */
    void HidePanes() {
        mppPanes[cPane_FTest0]->SetVisible(false);
        mppPanes[cPane_FTest1]->SetVisible(false);
        mppPanes[cPane_FTest2]->SetVisible(false);
        mppPanes[cPane_TimeWBase]->SetVisible(false);
        mppPanes[cPane_TimeBase]->SetVisible(false);
    }

    bool HasSign() const {
        return mKind == cKind_1 || mKind == cKind_2;
    }

private:
    f32 mLastTime;             // at 0x1C, last second with a sound
    bool mIsHandStopped;       // at 0x20
    RPSysKokeshiIcon* mpIcon;  // at 0x24
    int mKind;                 // at 0x28
    wchar_t mText[64];         // at 0x2C
    int mOutTimer;             // at 0xAC, frames until the layout is gone
    int mScore;                // at 0xB0
    int mAddScore;             // at 0xB4
};

//! @}

#endif
