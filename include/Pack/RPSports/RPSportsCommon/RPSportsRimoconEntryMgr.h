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
 * @brief Input of the screen for the number of players and the Wii Remotes
 * @details RPSysPlayerSelectScene owns it. RPSportsLytRimoconEntry is the
 * layout. The player selects a number of players. The button "More" opens a
 * panel, and only while it is open can more remotes connect.
 *
 * The buttons work with the pointer or with the directions. The cursor frame
 * marks the button that the directions have selected. It is off while the
 * pointer is at a button.
 */
class RPSportsRimoconEntryMgr {
public:
    enum EState {
        EState_None = -1,
        EState_In,         //!< The screen is opening
        EState_Select,     //!< Choosing the number of players
        EState_PushEntry,  //!< The registration button ("More") was pressed
        EState_OpenPanel,  //!< The registration panel is opening
        EState_Entry,      //!< Registering Wii Remotes
        EState_PushEnd,    //!< The end button ("OK") was pressed
        EState_ClosePanel, //!< The registration panel is closing
        EState_LackWindow, //!< Window: not enough remotes for the players
        EState_ShareWindow, //!< Window: the players share the remotes
        EState_PushPlayer, //!< A player button was pressed
        EState_Out,        //!< The screen is closing
        EState_End,        //!< Finished
        EState_PushBack,   //!< The back button was pressed
        EState_BackEnd,    //!< Finished through the back button
    };

public:
    RPSportsRimoconEntryMgr(RPSportsLytMenuFrame* pMenuFrame,
                            RPUtlLytFrameCursor* pCursor);

    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);

    void Reset();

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
     * @brief Gets the number of connected Wii Remotes
     */
    int GetRemoteNum() const {
        return mRemoteNum;
    }

    /**
     * @brief Gets the selected number of players
     * @details Only valid in EState_End.
     */
    int GetPlayerNum() const {
        return mButton + 1;
    }

private:
    inline int CountRemotes();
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

    void UpdatePointer(bool* pUseKey, bool* pBack);
    void UpdateSelect(bool useKey, bool back);
    void UpdateEntry(bool pointed);
    void ChangeCaption(u32 id);
    u32 GetSpeakerFlag();
    void PlayNgSe();
    void PlayDecideSe();
    void PlayCursorSe(const EGG::Vector2f& rPos, bool isEntry);
    void PlayButtonSe(bool isEntry);

    bool IsEntryEnabled() const;
    bool IsButtonEnabled(int button) const;
    bool IsSelectEnabled() const;
    bool IsLackRemote(int button) const;
    bool IsShareRemote(int button) const;

    static bool IsFourPlayer();

private:
    //! Button that each direction selects, by version (two or four players),
    //! selected button and direction (up, right, down, left)
    static const int sNextButtons[2][6][4];

    //! Whether the screen offers up to four players, otherwise two
    u8 mIsFourPlayer; // at 0x0
    int mState;       // at 0x4, see EState
    //! Number of connected remotes in the last frame
    int mPrevRemoteNum; // at 0x8
    int mRemoteNum;     // at 0xC
    //! Selected button (RPSportsLytRimoconEntry::EButton)
    int mButton; // at 0x10
    //! Button that the pointer was at in the last frame, 6 for the back button,
    //! -1 for none
    int mPointButton;                  // at 0x14
    RPSysMessage* mpMessage;           // at 0x18, common_message.bmg
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x1C, belongs to the scene
    RPUtlLytFrameCursor* mpCursor;     // at 0x20, belongs to the scene
    RPSportsLytRimoconEntry* mpLyt;    // at 0x24
};

//! @}

#endif
