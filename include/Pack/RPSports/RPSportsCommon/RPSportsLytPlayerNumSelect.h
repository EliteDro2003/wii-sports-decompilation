#ifndef RP_SPORTS_COMMON_LYT_PLAYER_NUM_SELECT_H
#define RP_SPORTS_COMMON_LYT_PLAYER_NUM_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsStateMachine.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLytPlayerTag;
class RPSysLayout;
class RPSysLytAnmObj;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief List of the chosen players with the buttons "Change" and "OK"
 * (playerSelect_02.brlyt)
 * @details RPSportsPlayerNumSelectMgr owns it and handles the input. The layout
 * only shows what the manager asks for. One state machine runs the whole
 * layout, and one more runs the look of each button.
 */
class RPSportsLytPlayerNumSelect : public RPUtlLytFrameBase {
public:
    static const int PLAYER_MAX = 4;

    /**
     * @brief Button
     */
    enum EButton {
        EButton_None = -1,
        EButton_Cancel, //!< "Change": choose the players again
        EButton_Ok,     //!< "OK": play with these players

        EButton_Max
    };

public:
    RPSportsLytPlayerNumSelect();

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                       // at 0xC
    virtual void Calc();                        // at 0x10
    virtual void Draw();                        // at 0x14

    void Show();
    int GetPointedButton(const EGG::Vector2f& rPos);
    bool Select(int button);
    void DeselectAll();
    bool Decide(int button, u32 playerFlag);
    void Hide();
    nw4r::lyt::Pane* Get3DPane(int player);
    void PlayCursorSe(int button);

    /**
     * @brief Tests whether the layout is accepting input
     */
    bool IsWait() const {
        return mpStateMachine->IsState(EState_Wait);
    }

    /**
     * @brief Tests whether the layout has disappeared
     */
    bool IsEnd() const {
        return mpStateMachine->IsState(EState_End);
    }

    /**
     * @brief Tests whether a button was pushed and its animation has finished
     */
    bool IsDecided() const {
        return mDecidedButton != EButton_None &&
               mpStateMachine->IsState(EState_Wait);
    }

    /**
     * @brief Gets the pane with the touch area of a button
     */
    nw4r::lyt::Pane* GetBoundingPane(int button) const {
        return mpBoundingPanes[button];
    }

private:
    typedef RPSportsStateMachine<RPSportsLytPlayerNumSelect> StateMachine;

    /**
     * @brief Layout state
     */
    enum EState {
        EState_Hidden, //!< Hidden since the last Reset
        EState_In,     //!< Appearing
        EState_Wait,   //!< Accepting input
        EState_Decide, //!< Playing the push animation of a button
        EState_Out,    //!< Disappearing
        EState_End,    //!< Hidden again

        EState_Max
    };

    /**
     * @brief State of one button
     */
    enum EButtonState {
        EButtonState_On,      //!< Highlighted
        EButtonState_TurnOn,  //!< Highlight is appearing
        EButtonState_Off,     //!< Not highlighted
        EButtonState_TurnOff, //!< Highlight is disappearing
        EButtonState_Push,    //!< Playing the push animation
        EButtonState_PushEnd, //!< Push animation has finished

        EButtonState_Max
    };

    /**
     * @brief Layout animation
     */
    enum EAnm {
        EAnm_In,
        EAnm_Out,

        EAnm_Max
    };

    /**
     * @brief Button animation
     */
    enum EButtonAnm {
        EButtonAnm_Active, //!< Highlight, runs backwards to remove it
        EButtonAnm_Push,

        EButtonAnm_Max
    };

private:
    // Functions of the layout states
    void EnterIn();
    void CalcIn();
    void EnterWait();
    void CalcWait();
    void EnterDecide();
    void CalcDecide();
    void EnterOut();
    void CalcOut();

    // Functions of the button states, for mCurrentButton
    void EnterButtonOn();
    void CalcButtonOn();
    void EnterButtonTurnOn();
    void CalcButtonTurnOn();
    void EnterButtonOff();
    void CalcButtonOff();
    void EnterButtonTurnOff();
    void CalcButtonTurnOff();
    void EnterButtonPush();
    void CalcButtonPush();

    /**
     * @brief Removes the highlight from a button
     */
    void Deselect(int button) {
        if (mpStateMachine->IsState(EState_Wait) &&
            !mpButtonStateMachines[button]->IsInOrEntering(EButtonState_Off) &&
            !mpButtonStateMachines[button]->IsInOrEntering(
                EButtonState_TurnOff)) {
            mpButtonStateMachines[button]->Change(EButtonState_TurnOff);
        }
    }

    /**
     * @brief Removes the highlight from every button but one
     */
    void DeselectOthers(int button) {
        for (int i = 0; i < EButton_Max; i++) {
            if (i != button) {
                Deselect(i);
            }
        }
    }

private:
    StateMachine* mpStateMachine;                     // at 0x8
    StateMachine* mpButtonStateMachines[EButton_Max]; // at 0xC
    int mPlayerNum;                                   // at 0x14
    //! Button whose state machine Calc updates
    int mCurrentButton; // at 0x18
    //! Button that was pushed last, or EButton_None
    int mDecidedButton;                                        // at 0x1C
    RPSysLayout* mpLayout;                                     // at 0x20
    RPSysLytAnmObj* mpAnms[EAnm_Max];                          // at 0x24
    RPSysLytAnmObj* mpButtonAnms[EButtonAnm_Max][EButton_Max]; // at 0x2C
    nw4r::lyt::Pane* mpButtonPanes[EButton_Max];               // at 0x3C
    nw4r::lyt::Pane* mpBoundingPanes[EButton_Max];             // at 0x44
    //! Places of the tags for the current number of players
    nw4r::lyt::Pane* mpTagPanes[PLAYER_MAX];  // at 0x4C
    RPSportsLytPlayerTag* mpTags[PLAYER_MAX]; // at 0x5C
    //! Remotes that play the push sound
    u32 mPlayerFlag; // at 0x6C
};

//! @}

#endif
