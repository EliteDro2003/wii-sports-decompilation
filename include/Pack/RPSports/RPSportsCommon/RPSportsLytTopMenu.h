#ifndef RP_SPORTS_COMMON_LYT_TOP_MENU_H
#define RP_SPORTS_COMMON_LYT_TOP_MENU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsAlphaCtrl.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/RPUtility/RPUtlLytFrameCursorCircle.h>

#include <egg/core.h>
#include <egg/math.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLayoutButtonMgr;
class RPSportsLytMenuFrame;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;
class RPUtlLytButton;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Main menu of Wii Sports (sportsTop_00.brlyt)
 * @details RPSportsMainScene creates the only instance. The five sports are in
 * a column on the left. Training and Wii Fitness are next to each other on the
 * right, below a TV that shows a picture of the selected button.
 *
 * The player selects with the pointer or with the D-pad (or the stick of the
 * Nunchuk). After a press of the D-pad the menu is in key mode: a frame marks
 * the button, until the pointer touches a button again.
 *
 * SetNextScene stores the chosen scene in RPSysGameOption. The player select
 * scene comes first and reads it from there. Size 0x5CC.
 */
class RPSportsLytTopMenu {
public:
    enum EButton {
        EButton_Tennis,
        EButton_Baseball,
        EButton_Bowling,
        EButton_Golf,
        EButton_Boxing,
        EButton_Training,
        EButton_Physical,

        EButton_Max,
        EButton_SportsMax = EButton_Training
    };

    enum EState {
        EState_In,     //!< The menu appears
        EState_Active, //!< Selecting a button, or playing its animation
        EState_End,    //!< A button was pressed and its animation has ended
    };

    //! Panes of the TV
    enum EFramePane {
        EFramePane_TvLine,   //!< Moving lines over the picture, always on
        EFramePane_Image43,  //!< Picture of a sport, 4:3
        EFramePane_Image169, //!< Picture of a sport, 16:9
        EFramePane_TextBg,   //!< Picture and title of Training or Wii Fitness

        EFramePane_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPSportsLytTopMenu* GetInstance() {
        return spInstance;
    }

    RPSportsLytTopMenu() {}

    virtual ~RPSportsLytTopMenu();                         // at 0x8
    virtual void Init();                                   // at 0xC
    virtual void LoadResource(EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0x10
    virtual void Reset(RPSportsLytMenuFrame* pFrame);      // at 0x14
    virtual void Calc();                                   // at 0x18
    virtual void Draw();                                   // at 0x1C
    virtual void Exit();                                   // at 0x20

    bool IsEnd() const;
    s32 SetNextScene();
    void SetScreen(RPGrpScreen* pScreen);

private:
    //! Animations of a button (IDs of RPUtlLytButton)
    enum EAnm {
        EAnm_Focus = 1,
        EAnm_Unfocus = 2, //!< The focus animation, backwards
        EAnm_Push = 3,
    };

    enum EButtonState {
        EButtonState_Wait = 0, //!< The player can select and press a button
        EButtonState_Push = 4, //!< Playing the animation of the pressed button
    };

    //! Columns of buttons for the D-pad: the sports, Training and Wii Fitness
    static const int COLUMN_MAX = 3;

    void UpdateState();
    void UpdateButtons();
    void UpdateImage(int next);
    void LoadButtons(RPSysLayout* pLayout);
    void InitButtons(RPSysLayout* pLayout);
    int GetButtonAt(EGG::Vector2f pos);
    int SelectByKey(int select);
    bool UpdatePointer() DECOMP_DONT_INLINE;
    EGG::Vector2f ToScreenRatio(EGG::Vector2f pos);
    void PlayCursorSe(int select, EGG::Vector2f pos);
    int GetInitialButton();

    void ChangeSelect(int next);
    void PushButton(int select);
    void InitTextBoxes();
    void PlayDecideSe(const char* pName);

private:
    static RPSportsLytTopMenu* spInstance;

private:
    int mState;                                    // at 0x4, see EState
    u8 _08[0x40 - 0x8];                            // at 0x8
    nw4r::lyt::Pane* mpFramePanes[EFramePane_Max]; // at 0x40
    RPSysLytTextBox* mpTextBoxes[EButton_Max];     // at 0x50
    RPSysLytAnmObj* mpFrameAnms[EFramePane_Max];   // at 0x6C
    int mButtonState;                              // at 0x7C, see EButtonState
    int mColumnPos[COLUMN_MAX];           // at 0x80, row in each column
    int mColumnNum[COLUMN_MAX];           // at 0x8C, number of rows
    RPSportsLayoutButtonMgr* mpButtonMgr; // at 0x98
    RPUtlLytButton* mpButtons[EButton_Max]; // at 0x9C
    u8 _B8[0xC0 - 0xB8];                  // at 0xB8
    int mTimer;                           // at 0xC0, frames of the animation
    int mLastSelect;                      // at 0xC4, like mSelect, but never -1
    int mInitialSelect;                   // at 0xC8
    int mKeySelect;                       // at 0xCC, button in key mode
    int mSelect;                          // at 0xD0, selected button, or -1
    bool mIsPointerValid;                 // at 0xD4, never read
    bool mIsKeyMode;                      // at 0xD5, D-pad in use
    bool mIsCursorSe;                     // at 0xD6, off until PlayCursorSe
    int mFrameDelay;                      // at 0xD8, until the frame opens
    nw4r::lyt::Pane* mpTargetPane;        // at 0xDC, for mFrameCursor
    EGG::Vector2f mPointerPos;            // at 0xE0
    EGG::Vector2f mPointerRatio;          // at 0xE8, from -1 to 1 on the screen
    RPSysLayout* mpLayout;                // at 0xF0
    RPSysLytAnmObj* mpInAnm;              // at 0xF4
    RPUtlLytFrameCursor mFrameCursor;     // at 0xF8, marks the button
    RPUtlLytFrameCursorCircle mCircleCursor; // at 0x350, never used
    RPGrpScreen* mpScreen;                // at 0x5A0, never read
    RPSysMessage* mpCommonMessage;        // at 0x5A4
    RPSysMessage* mpSportsMessage;        // at 0x5A8
    RPSysLytResAccessor* mpAccessor;      // at 0x5AC
    RPSportsLytMenuFrame* mpMenuFrame;    // at 0x5B0
    RPSportsAlphaCtrl mAlphaCtrl;         // at 0x5B4, fade-in of a picture
};

//! @}

#endif
