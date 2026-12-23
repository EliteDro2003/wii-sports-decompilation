#ifndef RP_SPORTS_COMMON_PLAYER_SELECT_MGR_H
#define RP_SPORTS_COMMON_PLAYER_SELECT_MGR_H
#include <Pack/types_pack.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsKokeshiMgr;
class RPSportsLytMenuFrame;
class RPSportsLytPlayerSelect;
class RPSysMessage;
class RPUtlLytFrameCursor;
class RPUtlLytFrameCursorCircle;
namespace EGG {
class Archive;
}

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Mii selection logic of the player select screen
 */
class RPSportsPlayerSelectMgr {
public:
    /**
     * @brief Manager states
     */
    enum EState {
        EState_None = -1,

        EState_In,            //!< Layout is appearing
        EState_Select,        //!< Accepting input
        EState_ArrowActive,   //!< Arrow is highlighted from the +Control Pad
        EState_ArrowPush,     //!< Arrow is pushed
        EState_Slide,         //!< Page is sliding
        EState_TabPush,       //!< Button of the current tab is pushed
        EState_TabChange,     //!< Button of another tab is pushed
        EState_TabFadeOut,    //!< Miis of the old tab are fading out
        EState_LoadTextIn,    //!< Remote loading text is appearing
        EState_Load,          //!< Miis are loading from the remote
        EState_LoadTextOut,   //!< Remote loading text is disappearing
        EState_11,            //!< Unused
        EState_TabFadeInInit, //!< Miis of the new tab are set up
        EState_TabFadeIn,     //!< Miis of the new tab are fading in
        EState_Decide,        //!< Mii was selected
        EState_DecideOut,     //!< Layout is disappearing (Mii was selected)
        EState_DecideEnd,     //!< Finished (Mii was selected)
        EState_Back,          //!< Back button was pushed
        EState_BackOut,       //!< Layout is disappearing (back button)
        EState_BackEnd,       //!< Finished (back button)
        EState_Window,        //!< System window is open
        EState_ReturnToMenu   //!< Returning to the Wii Menu
    };

    /**
     * @brief Result of the selection
     */
    struct Selection {
        int group; // at 0x0
        s32 index; // at 0x4
    };

public:
    RPSportsPlayerSelectMgr(RPSportsLytMenuFrame* pMenuFrame,
                            RPUtlLytFrameCursor* pCursor,
                            RPUtlLytFrameCursorCircle* pCursorCircle,
                            RPSportsKokeshiMgr* pKokeshiMgr);

    void Load(EGG::Archive* pArchive, RPSysMessage* pMessage);
    void Reset(int player);
    void Calc(bool isSceneDisplay);
    void Draw();
    void DrawFront();

    Selection GetSelection();

    s32 GetState() const {
        return mState;
    }

private:
    /**
     * @brief Mii source. The first is the Wii, the second holds the guests and
     * the others are the controllers
     */
    struct Group {
        bool isValid; // at 0x0
        s32 first;    // at 0x4
        s32 num;      // at 0x8
        s32 page;     // at 0xC
        s32 pageNum;  // at 0x10
        s32 dispNum;  // at 0x14
    };

    enum ETab {
        ETab_Wii,
        ETab_Guest,
        ETab_Remote,
    };

    enum EWindow {
        EWindow_None,
        EWindow_Guest,       //!< Confirms the use of a guest Mii
        EWindow_NoRemoteMii, //!< Remote has no Miis
        EWindow_NoWiiMii,    //!< Wii has no Miis
        EWindow_LoadError    //!< Failed to load from the remote
    };

    static const int GROUP_NUM = 6;
    static const int PAGE_SIZE = 10;

private:
    void CalcIn(bool isSceneDisplay);
    void CalcArrowPush();
    void CalcSlide();
    void CalcTabFadeOut();
    void CalcTabFadeInInit();
    void CalcTabFadeIn();

    void OpenWindow(int window);
    void HandleWindowResult(bool yes);

    void CalcPointing(bool* pCanUseCursor, bool* pIsBack);
    void CalcInput(bool canUseCursor, bool isBack);

    void InitGroups(bool add, int channel);
    void PlaceMiis(int direction);
    void SelectStartTab() DECOMP_DONT_INLINE;

    bool IsUsableButton(int button);
    int GetMiiIndex(int group) DECOMP_DONT_INLINE;
    int GetFreeButton() DECOMP_DONT_INLINE;
    int GetSlideButton() DECOMP_DONT_INLINE;

    void StartDecideEffect(int player, int button) DECOMP_DONT_INLINE;
    void StartCursorSe(int button, const EGG::Vector2f* pPos);

    void CalcSelect();
    void InitWiiGroup();
    void PlaceWii(int direction);
    u32 GetSpeakerFlag();
    int GetGroup();
    s32 GetMiiNum(int group) const {
        return mpGroups[group].num;
    }
    bool IsFirstPage();
    bool IsLastPage();
    bool IsTaken(int button);
    void UpdateCursorCircle(bool hide);
    void UpdateName(bool hide);

private:
    s32 mButton;                               // at 0x0
    s32 mTab;                                  // at 0x4
    s32 mCursorButton;                         // at 0x8
    s32 mState;                                // at 0xC
    s32 mWindow;                               // at 0x10
    s32 mPointButton;                          // at 0x14
    s32 mPlayer;                               // at 0x18
    s32 mChannel;                              // at 0x1C
    Group* mpGroups;                           // at 0x20
    RPSportsKokeshiMgr* mpKokeshiMgr;          // at 0x24
    RPSysMessage* mpMessage;                   // at 0x28
    RPSportsLytMenuFrame* mpMenuFrame;         // at 0x2C
    RPUtlLytFrameCursor* mpCursor;             // at 0x30
    RPUtlLytFrameCursorCircle* mpCursorCircle; // at 0x34
    RPSportsLytPlayerSelect* mpLayout;         // at 0x38
};

//! @}

#endif
