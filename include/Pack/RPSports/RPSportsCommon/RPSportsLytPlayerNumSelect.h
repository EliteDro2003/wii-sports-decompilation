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
 * @brief Player list with a "start over" and an "OK" button
 * (playerSelect_02.brlyt)
 */
class RPSportsLytPlayerNumSelect : public RPUtlLytFrameBase {
public:
    static const int PLAYER_MAX = 4;

    enum EButton {
        EButton_None = -1,
        EButton_Cancel,
        EButton_Ok,

        EButton_Max
    };

public:
    /**
     * @brief Constructor
     */
    RPSportsLytPlayerNumSelect();

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                       // at 0xC
    virtual void Calc();                        // at 0x10
    virtual void Draw();                        // at 0x14

    /**
     * @brief Shows the layout for the current number of players
     */
    void Show();

    /**
     * @brief Finds the button under the pointer
     *
     * @param rPos Pointer position
     * @return Button index, or -1 if there is none
     */
    int GetPointedButton(const EGG::Vector2f& rPos);

    /**
     * @brief Highlights one button and no other
     *
     * @param button Button index
     * @return Success
     */
    bool Select(int button);

    /**
     * @brief Removes the highlight from every button
     */
    void DeselectAll();

    /**
     * @brief Pushes a button
     *
     * @param button Button index
     * @param playerFlag Remotes that play the sound effect
     * @return Success
     */
    bool Decide(int button, u32 playerFlag);

    /**
     * @brief Hides the layout
     */
    void Hide();

    /**
     * @brief Gets the pane that marks where a player's Mii is drawn
     *
     * @param player Player index
     */
    nw4r::lyt::Pane* Get3DPane(int player);

    /**
     * @brief Plays the cursor sound effect at a button's position
     *
     * @param button Button index
     */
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
     * @brief Tests whether a pushed button has finished its animation
     */
    bool IsDecided() const {
        return mDecidedButton != EButton_None &&
               mpStateMachine->IsState(EState_Wait);
    }

    /**
     * @brief Gets the bounding pane of a button
     */
    nw4r::lyt::Pane* GetBoundingPane(int button) const {
        return mpBoundingPanes[button];
    }

private:
    typedef RPSportsStateMachine<RPSportsLytPlayerNumSelect> StateMachine;

    enum EState {
        EState_Hidden,
        EState_In,     //!< Appearing
        EState_Wait,   //!< Accepting input
        EState_Decide, //!< Button is pushed
        EState_Out,    //!< Disappearing
        EState_End,

        EState_Max
    };

    enum EButtonState {
        EButtonState_On,      //!< Highlighted
        EButtonState_TurnOn,  //!< Highlight is appearing
        EButtonState_Off,     //!< Not highlighted
        EButtonState_TurnOff, //!< Highlight is disappearing
        EButtonState_Push,    //!< Pushed
        EButtonState_PushEnd, //!< Push animation has finished

        EButtonState_Max
    };

    enum EAnm {
        EAnm_In,
        EAnm_Out,

        EAnm_Max
    };

    enum EButtonAnm {
        EButtonAnm_Active,
        EButtonAnm_Push,

        EButtonAnm_Max
    };

private:
    void EnterIn();
    void CalcIn();
    void EnterWait();
    void CalcWait();
    void EnterDecide();
    void CalcDecide();
    void EnterOut();
    void CalcOut();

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
    StateMachine* mpStateMachine;                             // at 0x8
    StateMachine* mpButtonStateMachines[EButton_Max];         // at 0xC
    int mPlayerNum;                                           // at 0x14
    int mCurrentButton;                                       // at 0x18
    int mDecidedButton;                                       // at 0x1C
    RPSysLayout* mpLayout;                                    // at 0x20
    RPSysLytAnmObj* mpAnms[EAnm_Max];                         // at 0x24
    RPSysLytAnmObj* mpButtonAnms[EButtonAnm_Max][EButton_Max]; // at 0x2C
    nw4r::lyt::Pane* mpButtonPanes[EButton_Max];              // at 0x3C
    nw4r::lyt::Pane* mpBoundingPanes[EButton_Max];            // at 0x44
    nw4r::lyt::Pane* mpTagPanes[PLAYER_MAX];                  // at 0x4C
    RPSportsLytPlayerTag* mpTags[PLAYER_MAX];                 // at 0x5C
    u32 mPlayerFlag;                                          // at 0x6C
};

//! @}

#endif
