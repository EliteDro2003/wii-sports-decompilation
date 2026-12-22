#ifndef RP_SYSTEM_NUNCHUK_CHECK_SCENE_H
#define RP_SYSTEM_NUNCHUK_CHECK_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSystem/RPSysScene.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLytBackButton;
class RPSysKokeshiIcon;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytPicture;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;

// NOTE: Only the scene's class name is official. The other names are guesses.

/**
 * @brief Player panel of the Nunchuk check
 * @details Size 0x5C. Shows the player's name, the controller LEDs and the OK
 * mark.
 */
class RPSysLytNunchukCheck {
public:
    /**
     * @brief Loads the panel's layout objects
     *
     * @param player Player index
     * @param pAccessor Layout resource accessor
     * @param pLayout Scene layout
     * @param pMessage Common messages
     */
    void Load(u16 player, RPSysLytResAccessor* pAccessor, RPSysLayout* pLayout,
              RPSysMessage* pMessage);

    void Reset();
    void Calc();

    /**
     * @brief Shows the panel
     *
     * @param ok Whether the controller is set up correctly
     * @param channel Controller channel
     * @param pName Player name
     */
    void Start(bool ok, u8 channel, const wchar_t* pName);

    bool IsOK() const {
        return mIsOK;
    }
    void SetOK(bool ok) {
        mIsOK = ok;
    }

private:
    enum EPane {
        EPane_Player,
        EPane_OK,
        EPane_LED,
        EPane_LED1,
        EPane_LED2,
        EPane_LED3,
        EPane_LED4,

        EPane_Max
    };

    enum EAnm {
        EAnm_InOK,
        EAnm_InLED,
        EAnm_OutOK,
        EAnm_OutLED,
        EAnm_LED1,
        EAnm_LED2,
        EAnm_LED3,
        EAnm_LED4,

        EAnm_Max
    };

    enum { PLAYER_MAX = 4, COLOR_MAX = 2 };

private:
    int PlayAnm(nw4r::lyt::Pane* pPane, RPSysLytAnmObj* pAnm);
    void PlayAnmEnd(nw4r::lyt::Pane* pPane, RPSysLytAnmObj* pAnm);
    void StopAnm(nw4r::lyt::Pane* pPane, RPSysLytAnmObj* pAnm, int frame);

    void StartIn();
    void StartOut();
    void UpdateLED();

private:
    static const char* sPaneNames[PLAYER_MAX][EPane_Max];
    static const char* sAnmNames[EAnm_Max];
    static const char* sColorNames[PLAYER_MAX][COLOR_MAX];
    static const char* sPlayerNames[PLAYER_MAX];
    static const char* sOKNames[PLAYER_MAX];

    bool mIsActive;                         // at 0x0
    u8 mChannel;                            // at 0x1
    int mTimer;                             // at 0x4
    bool mIsOK;                             // at 0x8
    bool mIsPrevOK;                         // at 0x9
    nw4r::lyt::Pane* mpPanes[EPane_Max];    // at 0xC
    RPSysLytPicture* mpPictures[COLOR_MAX]; // at 0x28
    RPSysLytAnmObj* mpAnms[EAnm_Max];       // at 0x30
    RPSysLytTextBox* mpPlayerName;          // at 0x50
    RPSysLayout* mpLayout;                  // at 0x54
    RPSysMessage* mpMessage;                // at 0x58
};

/**
 * @brief Pack Project Nunchuk check scene
 */
class RPSysNunchukCheckScene : public RPSysScene, public IRPSysHostIOSocket {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPSysNunchukCheckScene(); // at 0x8

    virtual void Configure() override;    // at 0x44
    virtual void LoadResource() override; // at 0x48
    virtual void Reset() override;        // at 0x4C
    virtual void Calculate() override;    // at 0x50
    virtual void Exit() override;         // at 0x54
    virtual void UserDraw() override;

private:
    enum EState {
        EState_Start,       //!< Checks whether the scene can be skipped
        EState_Check,       //!< Waits for the players
        EState_Finish,      //!< Every player is ready
        EState_Next,        //!< Changes to the next scene
        EState_PushBack,    //!< Back button pressed
        EState_Back,        //!< Changes to the previous scene
        EState_QuitWindow,  //!< Opens the "quit" window
        EState_QuitSelect,  //!< Waits for the "quit" window
        EState_AbortWindow, //!< Opens the "test aborted" window
        EState_AbortWait,   //!< Waits for the "test aborted" window
    };

    enum { PLAYER_MAX = 4, PANE_MAX = 2, TEXT_MAX = 2 };

private:
    void Init();
    void UpdateStart() DECOMP_DONT_INLINE;
    void UpdateCheck() DECOMP_DONT_INLINE;
    void Finish() DECOMP_DONT_INLINE;
    void ChangeNextScene() DECOMP_DONT_INLINE;
    void ChangePrevScene() DECOMP_DONT_INLINE;
    void UpdateBackButton() DECOMP_DONT_INLINE;

    void PlayCursorSe();
    void PlayBackSe();

    bool IsNeedNunchuk() const;
    int GetSportID(s32 scene) const;
    bool IsTraining() const;
    bool IsPlayerOK(u8 player);

private:
    static const char* sArchiveName;
    static const char* sLayoutName;
    static const char* sPaneNames[PANE_MAX];
    static const char* sTextNames[TEXT_MAX];
    static const u16 sTextMessages[TEXT_MAX];

    RPGrpScreen* mpScreen;                      // at 0x48
    RPSysMessage* mpMessage;                    // at 0x4C
    int mState;                                 // at 0x50
    u8 mPlayerIdx;                              // at 0x54
    u8 mCoreTimer[PLAYER_MAX];                  // at 0x55
    s16 mPlayerNum;                             // at 0x5A
    int mWaitTimer;                             // at 0x5C
    bool mIsNeedNunchuk;                        // at 0x60
    bool mIsSkip;                               // at 0x61
    RPSportsLytBackButton* mpBackButton;        // at 0x64
    bool mIsBackFocus;                          // at 0x68
    RPSysLayout* mpLayout;                      // at 0x6C
    RPSysLytNunchukCheck* mpPanels[PLAYER_MAX]; // at 0x70
    nw4r::lyt::Pane* mpPanes[PANE_MAX];         // at 0x80
    RPSysKokeshiIcon* mpIcons[PLAYER_MAX];      // at 0x88
};

//! @}

#endif
