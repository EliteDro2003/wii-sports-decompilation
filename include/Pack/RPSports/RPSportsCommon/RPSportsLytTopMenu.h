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
 * @brief Sports Pack main menu (sportsTop_00.brlyt)
 * @details Size 0x5CC. The main menu scene owns the only instance.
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
        EState_In,     //!< The layout is sliding in
        EState_Active, //!< The player can select a button
        EState_End,    //!< A button was pressed and its animation has ended
    };

    //! Panes that react to the selection
    enum EFramePane {
        EFramePane_TvLine,
        EFramePane_Image43,
        EFramePane_Image169,
        EFramePane_TextBg,

        EFramePane_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPSportsLytTopMenu* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Constructor
     */
    RPSportsLytTopMenu() {
        mAlphaCtrl.Reset();
    }

    virtual ~RPSportsLytTopMenu();                         // at 0x8
    virtual void Init();                                   // at 0xC
    virtual void LoadResource(EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0x10
    virtual void Reset(RPSportsLytMenuFrame* pFrame);      // at 0x14
    virtual void Calc();                                   // at 0x18
    virtual void Draw();                                   // at 0x1C
    virtual void Exit();                                   // at 0x20

    /**
     * @brief Tests whether a button was pressed and its animation has ended
     */
    bool IsEnd() const;

    /**
     * @brief Sets the next scene from the selected button
     * @return Always 1
     */
    s32 SetNextScene();

    void SetScreen(RPGrpScreen* pScreen);

private:
    static const int cColumnMax = 3;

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
    int mState;                                   // at 0x4
    u8 _08[0x40 - 0x8];                           // at 0x8
    nw4r::lyt::Pane* mpFramePanes[EFramePane_Max]; // at 0x40
    RPSysLytTextBox* mpTextBoxes[EButton_Max];    // at 0x50
    RPSysLytAnmObj* mpFrameAnms[EFramePane_Max];  // at 0x6C
    int mButtonState;                             // at 0x7C
    int mColumnPos[cColumnMax];                   // at 0x80
    int mColumnNum[cColumnMax];                   // at 0x8C
    RPSportsLayoutButtonMgr* mpButtonMgr;         // at 0x98
    RPUtlLytButton* mpButtons[EButton_Max];       // at 0x9C
    u8 _B8[0xC0 - 0xB8];                         // at 0xB8
    int mTimer;                                   // at 0xC0
    int mLastSelect;                              // at 0xC4
    int mInitialSelect;                           // at 0xC8
    int mKeySelect;                               // at 0xCC
    int mSelect;                                  // at 0xD0
    bool mIsPointerValid;                         // at 0xD4
    bool mIsKeyMode;                              // at 0xD5
    bool mIsCursorSe;                             // at 0xD6
    int mFrameDelay;                              // at 0xD8
    nw4r::lyt::Pane* mpTargetPane;                // at 0xDC
    EGG::Vector2f mPointerPos;                    // at 0xE0
    EGG::Vector2f mPointerRatio;                  // at 0xE8
    RPSysLayout* mpLayout;                        // at 0xF0
    RPSysLytAnmObj* mpInAnm;                      // at 0xF4
    RPUtlLytFrameCursor mFrameCursor;             // at 0xF8
    RPUtlLytFrameCursorCircle mCircleCursor;      // at 0x350
    RPGrpScreen* mpScreen;                        // at 0x5A0
    RPSysMessage* mpCommonMessage;                // at 0x5A4
    RPSysMessage* mpSportsMessage;                // at 0x5A8
    RPSysLytResAccessor* mpAccessor;              // at 0x5AC
    RPSportsLytMenuFrame* mpMenuFrame;            // at 0x5B0
    RPSportsAlphaCtrl mAlphaCtrl;                 // at 0x5B4
};

//! @}

#endif
