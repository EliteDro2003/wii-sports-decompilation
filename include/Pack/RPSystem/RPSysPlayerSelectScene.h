#ifndef RP_SYSTEM_PLAYER_SELECT_SCENE_H
#define RP_SYSTEM_PLAYER_SELECT_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPSportsKokeshiMgr;
class RPSportsLogoModel;
class RPSportsLytMenuFrame;
class RPSportsMenuBgModel;
class RPSportsPlayerSelectMgr;
class RPSportsRimoconEntryMgr;
class RPSysLayout;
class RPSysMessage;
class RPUtlLytFrameCursor;
class RPUtlLytFrameCursorCircle;

/**
 * @brief Pack Project player select scene
 * @details The code is in RPSportsPlayerSelectScene.cpp.
 */
// NOTE: Only the class name is official. The member names are guesses.
class RPSysPlayerSelectScene : public RPSysScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPSysPlayerSelectScene(); // at 0x8

    /**
     * @brief User-level draw pass
     */
    virtual void UserDraw(); // at 0x5C

    /**
     * @brief Initializes the scene's state for the first time
     */
    virtual void Configure(); // at 0x44

    /**
     * @brief Loads the scene's required assets
     */
    virtual void LoadResource(); // at 0x48

    /**
     * @brief Re-initializes the scene's state
     */
    virtual void Reset(); // at 0x4C

    /**
     * @brief Updates the scene's state
     */
    virtual void Calculate(); // at 0x50

    /**
     * @brief Exits the scene
     */
    virtual void Exit(); // at 0x54

private:
    /**
     * @brief Scene states
     */
    enum EState {
        EState_None = -1,

        EState_EntryStart,     //!< Remote entry is set up
        EState_Entry,          //!< Remotes are being entered
        EState_SingleStart,    //!< Set up for one player, without the entry
        EState_MiiStart,       //!< Mii selection is set up
        EState_MiiNext,        //!< Same, after moving to the next player
        EState_MiiBack,        //!< Same, after going back to the last player
        EState_Mii,            //!< Player is selecting a Mii
        EState_HandStart,      //!< Hand selection is set up
        EState_HandBack,       //!< Same, after going back to the last player
        EState_Hand,           //!< Player is selecting the dominant hand
        EState_OldData,        //!< Players of the last game are restored
        EState_ConfirmStart,   //!< Final confirmation is set up
        EState_Confirm,        //!< Final confirmation is open
        EState_ChangeScene,    //!< Changing to the game
        EState_BackScene,      //!< Changing back to the menu
        EState_Restart,        //!< Selection starts over
        EState_Window          //!< System window is open
    };

    /**
     * @brief Kinds of system window
     */
    enum EWindow {
        EWindow_Erased,    //!< Save data of deleted Miis was erased
        EWindow_NewPlayer  //!< Player is registered for the first time
    };

private:
    void CalcEntry();
    void StartMiiSelect();
    void CalcMiiSelect();
    void CalcOldData();
    void StartHandSelect();
    void CalcHandSelect();
    void StartConfirm();
    void CalcConfirm();
    void CalcChangeScene();

    void SetState(s32 state, s32 window);
    void CalcDisconnect();
    bool RestoreOldData();
    void SetFrameText(u32 id);
    void StartChangeSe(s32 player, bool checkChannel, bool toActive);

    void LoadBgLayout(EGG::Archive* pArchive);
    bool IsPhysical() const;
    bool IsABPressScene() const;

private:
    s32 mState;                                // at 0x44
    s32 mNextState;                            // at 0x48
    bool mIsDisconnect;                        // at 0x4C
    bool mIsSaved;                             // at 0x4D
    bool mCanUseOldData[4];                    // at 0x4E
    bool mIsOldData;                           // at 0x52
    bool mIsDisplayed;                         // at 0x53
    s32 mPlayer;                               // at 0x54
    s32 mPack;                                 // at 0x58
    u32 mDisconnectTimer;                      // at 0x5C
    //! Advice of the final confirmation (RPSportsLytPlayAdvice::EAdvice), or -1
    s32 mAdvice;                               // at 0x60
    RPSysMessage* mpMessage;                   // at 0x64
    RPSportsMenuBgModel* mpBgModel;            // at 0x68
    RPSportsLogoModel* mpLogoModel;            // at 0x6C
    RPSysLayout* mpBgLayout;                   // at 0x70
    RPSportsLytMenuFrame* mpMenuFrame;         // at 0x74
    RPUtlLytFrameCursor* mpCursor;             // at 0x78
    RPUtlLytFrameCursorCircle* mpCursorCircle; // at 0x7C
    RPSportsRimoconEntryMgr* mpEntryMgr;       // at 0x80
    RPSportsPlayerSelectMgr* mpSelectMgr;      // at 0x84
    RPSportsKokeshiMgr* mpKokeshiMgr;          // at 0x88
};

//! @}

#endif
