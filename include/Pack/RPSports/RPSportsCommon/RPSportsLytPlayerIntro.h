#ifndef RP_SPORTS_COMMON_LYT_PLAYER_INTRO_H
#define RP_SPORTS_COMMON_LYT_PLAYER_INTRO_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysEffect;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Player introduction before a training game
 * (playerIntroduction_00.brlyt)
 * @details RPSportsBaseScene owns one in training mode, and the sequence of
 * each training game opens it. It shows the name, the best record and the medal
 * of the current player, and lights the lamp of the remote to use. When
 * needed, the player first has to press A and B together (RPSportsLytABPress).
 * After that the A button closes the introduction.
 */
class RPSportsLytPlayerIntro {
public:
    RPSportsLytPlayerIntro();

    void Init(EGG::Archive* pArchive, RPSysMessage* pMessage);
    void Reset();
    void Calc();
    void Draw();

    void Open();
    bool IsClosing() const;
    bool IsClosed() const;

private:
    /**
     * @brief Layout state
     */
    enum EState {
        EState_None,  //!< Hidden
        EState_Open,  //!< Opened, the in animation starts in the next Calc
        EState_In,    //!< Playing the in animation
        EState_Wait,  //!< Waiting for the player's A button
        EState_Out,   //!< Playing the out animation
        EState_Close, //!< Finished, stays until Reset
    };

    /**
     * @brief Layout animation
     */
    enum EAnm {
        EAnm_In,
        EAnm_Out,
        EAnm_2,      //!< Not loaded
        EAnm_LedOn,  //!< Look of a lit lamp
        EAnm_LedOff, //!< Look of a dark lamp
        EAnm_Max
    };

    /**
     * @brief Layout pane
     */
    enum EPane {
        EPane_0, //!< Not loaded
        EPane_Led1,
        EPane_Led2,
        EPane_Led3,
        EPane_Led4,
        EPane_Medal, //!< Parent of the four medals
        EPane_MedalCopper,
        EPane_MedalSilver,
        EPane_MedalGold,
        EPane_MedalPlatinum,
        EPane_Strap, //!< Reminder to use the wrist strap
        EPane_11,    //!< Not loaded
        EPane_12,    //!< Not loaded
        EPane_Max
    };

    //! Number of platinum medal effects
    static const int EFFECT_MAX = 3;

    void StartAnm(int id);
    void OpenButton();
    void UpdateColor();
    void UpdateName();
    void UpdateStrap();
    void UpdateRecord();
    void UpdateEffect();
    void UpdateLed();
    void UpdateMedal();

private:
    RPSysMessage* mpMessage;             // at 0x0, nothing reads it
    RPSysLayout* mpLayout;               // at 0x4
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0x8
    nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x1C
    RPSysEffect* mpEffects[EFFECT_MAX];  // at 0x50, for the platinum medal
    int mState;                          // at 0x5C, see EState
    //! Frames since the opening, -1 before it. Stops after the turn sound
    f32 mTimer;       // at 0x60
    bool mIsVisible;  // at 0x64
    bool mIsSePlayed; // at 0x65, whether the turn sound has been played
};

//! @}

#endif
