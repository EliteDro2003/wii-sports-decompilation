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
 * @brief Wii Remote registration screen (rimoconEntry_00.brlyt)
 * @details RPSportsRimoconEntryMgr owns it. It has a four player and a two
 * player version, which use different panes.
 */
class RPSportsLytRimoconEntry : public RPUtlLytFrameBase {
public:
    static const int PLAYER_MAX = 4;
    static const int BUTTON_MAX = 6;
    static const int LAMP_MAX = 4;

    enum EButton {
        EButton_Player1,  //!< One player
        EButton_Player2,  //!< Two players
        EButton_Player3,  //!< Three players
        EButton_Player4,  //!< Four players
        EButton_Entry,    //!< Opens the registration panel
        EButton_EntryEnd, //!< Closes the registration panel
    };

    enum EButtonState {
        EButtonState_Off,  //!< Not selected
        EButtonState_On,   //!< Selected
        EButtonState_Push, //!< Pressed
        EButtonState_None, //!< No animation yet
    };

    enum EAnm {
        EAnm_InScene,
        EAnm_OutScene,
        EAnm_ActiveButton,
        EAnm_PushButton = EAnm_ActiveButton + BUTTON_MAX,
        EAnm_OffRimocon = EAnm_PushButton + BUTTON_MAX,
        EAnm_OnRimocon = EAnm_OffRimocon + PLAYER_MAX,
        EAnm_InOutScene2 = EAnm_OnRimocon + PLAYER_MAX,
        EAnm_InOutRimoOn,
        EAnm_LoopRimoOff,
        EAnm_OffOnRimo = EAnm_LoopRimoOff + PLAYER_MAX,
        EAnm_OnOffButton = EAnm_OffOnRimo + PLAYER_MAX,
        EAnm_OffOnLamp,
        EAnm_Max = EAnm_OffOnLamp + PLAYER_MAX * LAMP_MAX,
    };

public:
    /**
     * @brief Constructor
     *
     * @param isFourPlayer Whether to use the four player version
     */
    RPSportsLytRimoconEntry(bool isFourPlayer);

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14

    /**
     * @brief Sets the screen's text
     *
     * @param pMessage Common messages
     */
    void SetMessage(RPSysMessage* pMessage);

    /**
     * @brief Sets the registration state of a player on the next update
     *
     * @param player Player index
     * @param entry Whether the player's Wii Remote is registered
     */
    void SetEntry(int player, int entry);

    /**
     * @brief Starts the closing animation
     */
    void StartOut();

    /**
     * @brief Tests whether the opening or the closing animation is playing
     */
    bool IsPlayingScene() const;

    /**
     * @brief Changes the state of a button
     *
     * @param button Button index
     * @param state New state
     */
    void SetButtonState(int button, int state);

    /**
     * @brief Tests whether a point is inside a button
     *
     * @param button Button index
     * @param rPos Point to test
     */
    bool IsInsideButton(int button, const EGG::Vector2f& rPos);

    /**
     * @brief Gets the pane of a button
     *
     * @param button Button index
     */
    nw4r::lyt::Pane* GetButtonPane(int button);

    /**
     * @brief Tests whether every button's press animation has finished
     */
    bool IsFinishedPush() const;

    /**
     * @brief Changes the registration button to its disabled look
     */
    void DisableEntryButton();

    /**
     * @brief Slides the registration panel in or out
     *
     * @param in Whether to slide the panel in
     */
    void StartEntryPanel(bool in);

    /**
     * @brief Tests whether the registration panel is sliding
     */
    bool IsPlayingEntryPanel() const;

private:
    /**
     * @brief Updates the players whose registration state changed
     */
    void UpdateEntries();

    /**
     * @brief Puts the registration panel back to its first frame
     */
    void ResetEntryPanel() DECOMP_DONT_INLINE;

    /**
     * @brief Shows whether a player is registered on the player buttons
     */
    void UpdatePlayerRimocon(int player, int entry);

    /**
     * @brief Shows whether a player is registered on the registration panel
     */
    void UpdateEntryRimocon(int player, int entry);

private:
    bool mIsFourPlayer;              // at 0x8
    int mButtonStates[BUTTON_MAX];   // at 0xC
    int mEntries[PLAYER_MAX];        // at 0x24
    int mNextEntries[PLAYER_MAX];    // at 0x34
    RPSysLayout* mpLayout;           // at 0x44
    RPSysLytAnmObj* mpAnms[EAnm_Max]; // at 0x48
};

//! @}

#endif
