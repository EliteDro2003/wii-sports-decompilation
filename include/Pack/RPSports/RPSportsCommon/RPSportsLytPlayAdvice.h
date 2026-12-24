#ifndef RP_SPORTS_COMMON_LYT_PLAY_ADVICE_H
#define RP_SPORTS_COMMON_LYT_PLAY_ADVICE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsStateMachine.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Advice window shown after choosing the number of players
 * (playAdvice_00.brlyt)
 * @details RPSportsPlayerNumSelectMgr owns it. The window tells the players to
 * take a break, or to use the Wii Remote Jacket and keep enough room. Then it
 * waits for the A button. The owner opens it (Open), passes the button on
 * (Decide) and waits for EState_End.
 */
class RPSportsLytPlayAdvice : public RPUtlLytFrameBase {
public:
    /**
     * @brief Window state
     */
    enum EState {
        EState_Hidden,    //!< Not drawn
        EState_In,        //!< Playing the in animation
        EState_InAButton, //!< Playing the A button's in animation
        EState_Wait,      //!< Waiting for the A button
        EState_Decide,    //!< Finishing the A button's blink animation
        EState_Out,       //!< Playing the out animation
        EState_End,       //!< Finished

        EState_Max
    };

    /**
     * @brief Advice that the window can show
     */
    enum EAdvice {
        EAdvice_Break, //!< Take a break
        EAdvice_Range, //!< Use the remote jacket and keep enough room
    };

    /**
     * @brief Layout animation
     */
    enum EAnm {
        EAnm_In,
        EAnm_InAButton,
        EAnm_BlinkAButton,
        EAnm_Out,

        EAnm_Max
    };

public:
    RPSportsLytPlayAdvice();

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                       // at 0xC
    virtual void Calc();                        // at 0x10
    virtual void Draw();                        // at 0x14

    void Open(int advice, bool isOut);

    bool Decide(u32 playerFlag);

    /**
     * @brief Tests whether the window is in a state with no change pending
     */
    bool IsState(int state) {
        return mpStateMachine->IsState(state);
    }

private:
    void EnterIn();
    void CalcIn();
    void EnterInAButton();
    void CalcInAButton();
    void EnterWait();
    void CalcWait();
    void EnterDecide();
    void CalcDecide();
    void EnterOut();
    void CalcOut();

private:
    RPSportsStateMachine<RPSportsLytPlayAdvice>* mpStateMachine; // at 0x8
    bool mIsOut;                                                 // at 0xC
    RPSysLayout* mpLayout;                                       // at 0x10
    RPSysLytAnmObj* mpAnms[EAnm_Max];                            // at 0x14
    u32 mPlayerFlag;                                             // at 0x24
};

//! @}

#endif
