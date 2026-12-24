#ifndef RP_SPORTS_COMMON_LYT_RIMOCON_ENTRY_H
#define RP_SPORTS_COMMON_LYT_RIMOCON_ENTRY_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysMessage;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Screen for the number of players and the remotes
 * (rimoconEntry_00.brlyt)
 * @details RPSportsRimoconEntryMgr owns it and handles the input. The left side
 * has a button for each number of players. The right side shows the connected
 * remotes and the button "More". That button opens the registration panel,
 * where players can add remotes. There is a version for four players and one
 * for two, which use different panes.
 */
class RPSportsLytRimoconEntry : public RPUtlLytFrameBase {
public:
    static const int PLAYER_MAX = 4;
    static const int BUTTON_MAX = 6;
    static const int LAMP_MAX = 4;

    /**
     * @brief Button
     * @details The two player version has no buttons for three and four players.
     */
    enum EButton {
        EButton_Player1,  //!< One player
        EButton_Player2,  //!< Two players
        EButton_Player3,  //!< Three players
        EButton_Player4,  //!< Four players
        EButton_Entry,    //!< "More": opens the registration panel
        EButton_EntryEnd, //!< "OK": closes the registration panel
    };

    /**
     * @brief State of a button
     */
    enum EButtonState {
        EButtonState_Off,  //!< Not selected
        EButtonState_On,   //!< Selected
        EButtonState_Push, //!< Pressed
        EButtonState_None, //!< No state yet, so that any new state counts
    };

    /**
     * @brief Animation
     * @details Some have a copy for each button, player or lamp. The value is
     * the first copy then.
     */
    enum EAnm {
        EAnm_InScene,  //!< Fades in the screen
        EAnm_OutScene, //!< Fades out the screen

        //! By button: highlight, runs backwards to remove it
        EAnm_ActiveButton,
        //! By button: press
        EAnm_PushButton = EAnm_ActiveButton + BUTTON_MAX,

        //! By player: darkens the small remote
        EAnm_OffRimocon = EAnm_PushButton + BUTTON_MAX,
        //! By player: look of the small remote when it is connected
        EAnm_OnRimocon = EAnm_OffRimocon + PLAYER_MAX,

        //! Slides the registration panel in and the player buttons out
        EAnm_InOutScene2 = EAnm_OnRimocon + PLAYER_MAX,
        //! Fades in the contents of the registration panel
        EAnm_InOutRimoOn,

        //! By player: blinks the 1 and 2 buttons of a missing remote
        EAnm_LoopRimoOff,
        //! By player: lights up the remote on the panel
        EAnm_OffOnRimo = EAnm_LoopRimoOff + PLAYER_MAX,

        //! Darkens the registration button
        EAnm_OnOffButton = EAnm_OffOnRimo + PLAYER_MAX,

        //! By player and lamp: blinks a lamp, then leaves it on
        EAnm_OffOnLamp,
        EAnm_Max = EAnm_OffOnLamp + PLAYER_MAX * LAMP_MAX,
    };

public:
    RPSportsLytRimoconEntry(bool isFourPlayer);

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14

    void SetMessage(RPSysMessage* pMessage);
    void SetEntry(int player, int entry);
    void StartOut();
    bool IsPlayingScene() const;

    void SetButtonState(int button, int state);
    bool IsInsideButton(int button, const EGG::Vector2f& rPos);
    nw4r::lyt::Pane* GetButtonPane(int button);
    bool IsFinishedPush() const;
    void DisableEntryButton();

    void StartEntryPanel(bool in);
    bool IsPlayingEntryPanel() const;

private:
    void UpdateEntries();
    void ResetEntryPanel() DECOMP_DONT_INLINE;
    void UpdateMiniRimocon(int player, int entry);
    void UpdateEntryRimocon(int player, int entry);

private:
    bool mIsFourPlayer;            // at 0x8
    int mButtonStates[BUTTON_MAX]; // at 0xC, see EButtonState
    //! Shown state of each remote: 1 connected, 0 missing, -1 not shown yet
    int mEntries[PLAYER_MAX]; // at 0x24
    //! State that UpdateEntries shows next
    int mNextEntries[PLAYER_MAX];     // at 0x34
    RPSysLayout* mpLayout;            // at 0x44
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x48, see EAnm
};

//! @}

#endif
