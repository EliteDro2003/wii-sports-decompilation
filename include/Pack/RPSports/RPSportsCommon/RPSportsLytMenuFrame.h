#ifndef RP_SPORTS_COMMON_LYT_MENU_FRAME_H
#define RP_SPORTS_COMMON_LYT_MENU_FRAME_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsFrameStateMachine.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytTextBox;
class RPSysMessage;
class RPSysTagProcessor;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The other
// names are guesses.

/**
 * @brief Frame shared by the Sports Pack menus (menuFrame_00.brlyt)
 * @details The top menu, training menu and player select scenes each own one.
 * The fitness test menu scene creates one too, but does not use it.
 *
 * It draws the bars at the top and bottom of the screen and what is on them:
 * the caption, the back button, the name of a player and the name of a training
 * game. It does not read the controllers. The menu on the screen does that, and
 * tells the frame what to show.
 *
 * Each part has its own state machine. The functions that open, close or change
 * a part only store a request, and the state changes in the next calls of Calc.
 * SetCaption and SetTraining change the text at once.
 *
 * Each text has an ID, chosen by the caller. A change to the ID that is already
 * on the screen does nothing, unless it is forced.
 *
 * Nothing in this game opens the point game window or slides the bars out.
 */
class RPSportsLytMenuFrame : public RPUtlLytFrameBase {
public:
    typedef RPSportsFrameStateMachine<RPSportsLytMenuFrame> StateMachine;

    /**
     * @brief Game that the frame is for
     */
    enum EType {
        EType_Sports, //!< Wii Sports
        EType_Party,  //!< Wii Play ("Hajimete no Wii")
    };

    /**
     * @brief States of the bars
     */
    enum EFrameState {
        EFrameState_Hidden,
        EFrameState_In,
        EFrameState_Wait,
        EFrameState_Out, //!< Never requested

        EFrameState_Max
    };

    /**
     * @brief States of the back button
     */
    enum EBackState {
        EBackState_Hidden,
        EBackState_In,
        EBackState_Wait,    //!< Idle, with or without the highlight
        EBackState_Focus,   //!< The highlight appears
        EBackState_Unfocus, //!< The highlight disappears
        EBackState_Push,    //!< Playing the pressed animation
        EBackState_Out,

        EBackState_Max
    };

    /**
     * @brief States of the caption and of the back button's text
     */
    enum ETextState {
        ETextState_Wait,
        ETextState_Change,

        ETextState_Max
    };

    /**
     * @brief States of the name of the player
     */
    enum ENameState {
        ENameState_Hidden,
        ENameState_In,
        ENameState_Wait,
        ENameState_Out,

        ENameState_Max
    };

    /**
     * @brief States of the training and point game windows
     */
    enum EWindowState {
        EWindowState_Hidden,
        EWindowState_In,
        EWindowState_Wait,
        EWindowState_Change,
        EWindowState_Out,

        EWindowState_Max
    };

    /**
     * @brief Animations of the layout
     */
    enum EAnm {
        EAnm_InFrame,
        EAnm_OutFrame,
        EAnm_InBack,
        EAnm_OutBack,
        EAnm_ActiveBack,
        EAnm_PushBack,
        EAnm_ChangeBack, //!< Text of the back button
        EAnm_ChangeText, //!< Caption
        EAnm_InName,
        EAnm_OutName,
        EAnm_InTraining,
        EAnm_OutTraining,
        EAnm_ChangeTraining,
        EAnm_InPtGame,
        EAnm_OutPtGame,
        EAnm_ChangePtGame,
        EAnm_TpaSports,   //!< Design of EType_Sports
        EAnm_TpaHajimete, //!< Design of EType_Party

        EAnm_Max
    };

public:
    RPSportsLytMenuFrame(int type);

    virtual void Load(EGG::Archive* pArchive); // at 0x8
    virtual void Reset();                      // at 0xC
    virtual void Calc();                       // at 0x10
    virtual void Draw();                       // at 0x14

    bool OpenFrame();
    EGG::Vector2f GetLogoPos();

    bool IsBackWait() const;
    bool IsInsideBack(const EGG::Vector2f& rPos);
    bool FocusBack(bool focus, int controller);
    void PushBack(u32 playerFlag);
    bool IsBackNotPushed() const;
    bool OpenBack();
    bool CloseBack();

    void ChangeBackText(u32 id, bool force, RPSysMessage* pMessage, u32 group,
                        u32 idx, int argc, ...);

    void ChangeCaption(u32 id, bool force, RPSysMessage* pMessage, u32 group,
                       u32 idx, int argc, ...);
    void SetCaption(u32 id, RPSysMessage* pMessage, u32 group, u32 idx,
                    int argc, ...);

    void SetPlayer(int player);
    void HidePlayer();
    void SetPlayerName(RPSysMessage* pMessage, u32 group, u32 idx,
                       const wchar_t* pName);

    nw4r::lyt::Pane* GetModelPane();

    void OpenTraining();
    void CloseTraining();
    void ChangeTraining(u32 id, bool force, RPSysMessage* pMessage, u32 group,
                        u32 idx, int argc, ...);
    void SetTraining(u32 id, RPSysMessage* pMessage, u32 group, u32 idx,
                     int argc, ...);

private:
    /**
     * @brief Bars of the frame
     */
    enum EBar {
        EBar_Up,
        EBar_Down,

        EBar_Max
    };

    //! Size of the text buffers
    static const int TEXT_MAX = 32;
    //! Number of bounding panes of the back button
    static const int BACK_BOUNDING_MAX = 2;

    void EnterFrameHidden();
    void EnterFrameIn();
    void CalcFrameIn();
    void EnterFrameWait();
    void CalcFrameWait();
    void EnterFrameOut();
    void CalcFrameOut();

    void EnterBackIn();
    void CalcBackIn();
    void EnterBackWait();
    void CalcBackWait();
    void EnterBackFocus();
    void CalcBackFocus();
    void EnterBackUnfocus();
    void CalcBackUnfocus();
    void EnterBackPush();
    void CalcBackPush();
    void EnterBackOut();
    void CalcBackOut();

    void EnterBackTextWait();
    void CalcBackTextWait();
    void EnterBackTextChange();
    void CalcBackTextChange();

    void EnterCaptionWait();
    void CalcCaptionWait();
    void EnterCaptionChange();
    void CalcCaptionChange();

    void EnterNameHidden();
    void CalcNameHidden();
    void EnterNameIn();
    void CalcNameIn();
    void EnterNameWait();
    void CalcNameWait();
    void EnterNameOut();
    void CalcNameOut();

    void EnterTrainingHidden();
    void CalcTrainingHidden();
    void EnterTrainingIn();
    void CalcTrainingIn();
    void EnterTrainingWait();
    void CalcTrainingWait();
    void EnterTrainingChange();
    void CalcTrainingChange();
    void EnterTrainingOut();
    void CalcTrainingOut();

    void EnterPtGameHidden();
    void CalcPtGameHidden();
    void EnterPtGameIn();
    void CalcPtGameIn();
    void EnterPtGameWait();
    void CalcPtGameWait();
    void EnterPtGameChange();
    void CalcPtGameChange();
    void EnterPtGameOut();
    void CalcPtGameOut();

private:
    //! See EType
    int mType; // at 0x8, see EType

    StateMachine* mpFrameState;        // at 0xC
    //! Position of each bar when the frame is open
    EGG::Vector3f mFramePos[EBar_Max]; // at 0x10
    //! Marks the place of the 3D logo
    nw4r::lyt::Pane* mpLogoPane;       // at 0x28

    StateMachine* mpBackState;                          // at 0x2C
    //! Remote for the rumble, or -1
    int mBackController;                                // at 0x30
    //! Whether the button is highlighted
    bool mIsBackFocus;                                  // at 0x34
    nw4r::lyt::Pane* mpBackBounding[BACK_BOUNDING_MAX]; // at 0x38

    StateMachine* mpBackTextState;  // at 0x40
    //! Whether the text below waits to be shown
    bool mIsBackTextChange;         // at 0x44
    //! ID of the text on the screen
    u32 mBackTextId;                // at 0x48
    u32 mNextBackTextId;            // at 0x4C
    RPSysMessage* mpBackTextMsg;    // at 0x50
    u32 mBackTextGroup;             // at 0x54
    u32 mBackTextIdx;               // at 0x58
    wchar_t mBackText[TEXT_MAX];    // at 0x5C
    RPSysLytTextBox* mpBackTextBox; // at 0x9C
    //! Remotes that play the pressed sound
    u32 mBackPlayerFlag;            // at 0xA0

    StateMachine* mpCaptionState;  // at 0xA4
    //! Whether the text below waits to be shown
    bool mIsCaptionChange;         // at 0xA8
    //! ID of the text on the screen
    u32 mCaptionId;                // at 0xAC
    u32 mNextCaptionId;            // at 0xB0
    RPSysMessage* mpCaptionMsg;    // at 0xB4
    u32 mCaptionGroup;             // at 0xB8
    u32 mCaptionIdx;               // at 0xBC
    wchar_t mCaption[TEXT_MAX];    // at 0xC0
    RPSysLytTextBox* mpCaptionBox; // at 0x100

    StateMachine* mpNameState;        // at 0x104
    //! Requests to show and to hide the name
    bool mIsNameIn;                   // at 0x108
    bool mIsNameOut;                  // at 0x109
    //! Whether mNextPlayer comes in after the name went out
    bool mIsPlayerChange;             // at 0x10A
    int mPlayer;                      // at 0x10C
    int mNextPlayer;                  // at 0x110
    //! Never used
    int unk114;                       // at 0x114
    RPSysMessage* mpNameMsg;          // at 0x118
    u32 mNameGroup;                   // at 0x11C
    u32 mNameIdx;                     // at 0x120
    //! Whether the name below waits until the old one went out
    bool mIsNameChange;               // at 0x124
    wchar_t mName[TEXT_MAX];          // at 0x126
    //! "P1" or "P2", in Wii Play
    RPSysLytTextBox* mpPlayerBox;     // at 0x168
    RPSysLytTextBox* mpPlayerNameBox; // at 0x16C
    //! Marks the place of the Mii
    nw4r::lyt::Pane* mpModelPane;     // at 0x170

    StateMachine* mpTrainingState;  // at 0x174
    //! Requests to show and to hide the window
    bool mIsTrainingIn;             // at 0x178
    bool mIsTrainingOut;            // at 0x179
    //! Whether the text below waits to be shown
    bool mIsTrainingChange;         // at 0x17A
    //! ID of the text on the screen
    u32 mTrainingId;                // at 0x17C
    u32 mNextTrainingId;            // at 0x180
    RPSysMessage* mpTrainingMsg;    // at 0x184
    u32 mTrainingGroup;             // at 0x188
    u32 mTrainingIdx;               // at 0x18C
    wchar_t mTraining[TEXT_MAX];    // at 0x190
    RPSysLytTextBox* mpTrainingBox; // at 0x1D0

    StateMachine* mpPtGameState;  // at 0x1D4
    //! Like the training window, but nothing starts these requests
    bool mIsPtGameIn;             // at 0x1D8
    bool mIsPtGameOut;            // at 0x1D9
    bool mIsPtGameChange;         // at 0x1DA
    u32 mPtGameId;                // at 0x1DC
    u32 mNextPtGameId;            // at 0x1E0
    RPSysMessage* mpPtGameMsg;    // at 0x1E4
    u32 mPtGameGroup;             // at 0x1E8
    u32 mPtGameIdx;               // at 0x1EC
    wchar_t mPtGame[TEXT_MAX];    // at 0x1F0
    RPSysLytTextBox* mpPtGameBox; // at 0x230

    RPSysMessage* mpMessage;           // at 0x234
    RPSysTagProcessor* mpTagProcessor; // at 0x238
    RPSysLayout* mpLayout;             // at 0x23C
    RPSysLytAnmObj* mpAnms[EAnm_Max];  // at 0x240
};

//! @}

#endif
