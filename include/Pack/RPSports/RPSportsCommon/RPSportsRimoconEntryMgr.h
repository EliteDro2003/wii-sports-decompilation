#ifndef RP_SPORTS_COMMON_RIMOCON_ENTRY_MGR_H
#define RP_SPORTS_COMMON_RIMOCON_ENTRY_MGR_H
#include <Pack/types_pack.h>

#include <egg/core.h>
#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLytMenuFrame;
class RPSportsLytRimoconEntry;
class RPSysMessage;
class RPUtlLytFrameCursor;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Player count selection and Wii Remote registration
 * @details RPSportsPlayerSelectScene owns it. Size 0x28.
 */
class RPSportsRimoconEntryMgr {
public:
    enum EState {
        EState_None = -1,
        EState_In,         //!< The screen is opening
        EState_Select,     //!< Choosing the number of players
        EState_PushEntry,  //!< The registration button was pressed
        EState_OpenPanel,  //!< The registration panel is opening
        EState_Entry,      //!< Registering Wii Remotes
        EState_PushEnd,    //!< The end button was pressed
        EState_ClosePanel, //!< The registration panel is closing
        EState_LackWindow, //!< "Not enough Wii Remotes" window
        EState_ShareWindow, //!< "Share the Wii Remotes" window
        EState_PushPlayer, //!< A player button was pressed
        EState_Out,        //!< The screen is closing
        EState_End,        //!< Finished
        EState_PushBack,   //!< The back button was pressed
        EState_BackEnd,    //!< Finished through the back button
    };

public:
    /**
     * @brief Constructor
     *
     * @param pMenuFrame Menu frame
     * @param pCursor Button cursor
     */
    RPSportsRimoconEntryMgr(RPSportsLytMenuFrame* pMenuFrame,
                            RPUtlLytFrameCursor* pCursor);

    /**
     * @brief Loads the layout
     *
     * @param pArchive Layout archive
     * @param pMessage Common messages
     */
    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    void Reset();

    /**
     * @brief Updates the current state
     *
     * @param display Whether the scene is fully displayed
     */
    void Calc(bool display);

    void Draw();
    void DrawCursor();

    /**
     * @brief Gets the current state (EState)
     */
    int GetState() const {
        return mState;
    }

    /**
     * @brief Gets the number of registered Wii Remotes
     */
    int GetRemoteNum() const {
        return mRemoteNum;
    }

    /**
     * @brief Gets the selected number of players
     */
    int GetPlayerNum() const {
        return mButton + 1;
    }

private:
    void UpdateRemoteNum();
    void CalcIn(bool display);
    void CalcSelect();
    void CalcPushEntry();
    void CalcOpenPanel();
    void CalcEntry();
    void CalcPushEnd();
    void CalcClosePanel();
    void CalcLackWindow();
    void CalcShareWindow();
    void CalcPushPlayer();
    void CalcOut();
    void CalcPushBack();

    /**
     * @brief Selects the button that the pointer is at
     *
     * @param[in,out] pUseKey Cleared when the pointer is at a button
     * @param[out] pBack Set when the pointer is at the back button
     */
    void UpdatePointer(bool* pUseKey, bool* pBack);

    /**
     * @brief Handles the selection screen's button input
     *
     * @param useKey Whether the pointer is not at any button
     * @param back Whether the pointer is at the back button
     */
    void UpdateSelect(bool useKey, bool back);

    /**
     * @brief Handles the registration panel's button input
     *
     * @param pointed Whether the pointer is at the end button
     */
    void UpdateEntry(bool pointed);

    /**
     * @brief Changes the menu frame's caption
     *
     * @param id Message group ID (Wii Sports uses one for each sport)
     */
    void ChangeCaption(u32 id);

    /**
     * @brief Deselects all buttons of the selection screen
     */
    void ClearButtons();

    /**
     * @brief Gets the players whose remotes play the sound effects
     */
    u32 GetSpeakerFlag();

    /**
     * @brief Plays the sound effect of a button that cannot be pressed
     */
    void PlayNgSe();

    /**
     * @brief Plays the button press sound effect
     */
    void PlayDecideSe();

    /**
     * @brief Plays the cursor sound effect at the pointer
     *
     * @param rPos Pointer position
     * @param isEntry Whether the pointer is at the registration button
     */
    void PlayCursorSe(const EGG::Vector2f& rPos, bool isEntry);

    /**
     * @brief Plays the cursor sound effect at the selected button
     *
     * @param isEntry Whether to use the registration button's sound effect
     */
    void PlayButtonSe(bool isEntry);

    bool IsEntryEnabled() const;
    bool IsButtonEnabled(int button) const;
    bool IsSelectEnabled() const;
    bool IsLackRemote(int button) const;
    bool IsShareRemote(int button) const;

    static bool IsFourPlayer();

private:
    //! Buttons to select from each button, per screen version and direction
    static const int sNextButtons[2][6][4];

    u8 mIsFourPlayer;                   // at 0x0
    int mState;                         // at 0x4
    int mPrevRemoteNum;                 // at 0x8
    int mRemoteNum;                     // at 0xC
    int mButton;                        // at 0x10
    int mPointButton;                   // at 0x14
    RPSysMessage* mpMessage;            // at 0x18
    RPSportsLytMenuFrame* mpMenuFrame;  // at 0x1C
    RPUtlLytFrameCursor* mpCursor;      // at 0x20
    RPSportsLytRimoconEntry* mpLyt;     // at 0x24
};

//! @}

#endif
