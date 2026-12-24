#ifndef RP_SPORTS_COMMON_PHYSICAL_MENU_LYT_H
#define RP_SPORTS_COMMON_PHYSICAL_MENU_LYT_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>
#include <egg/math.h>
#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsAlphaCtrl;
class RPSportsLayoutButtonMgr;
class RPSportsLytBackButton;
class RPSportsLytMenuFrame;
class RPSportsPhysicalGraph;
class RPSportsPhysicalText;
class RPSysKokeshiIcon;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysMessage;
class RPSysSystemWinMgr;
class RPUtlLytButton;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Start screen of the Wii Fitness test (spFTest_00.brlyt,
 * spFTest_01.brlyt)
 * @details RPSportsPhysicalMenuScene owns it. The screen has the graph of the
 * past results, a button that starts a test, and a back button. The scene calls
 * Reset and Start, then UpdateState and Calc every frame.
 *
 * Windows can open over the screen: an explanation before the first test, a
 * message when today's test is already taken (a test that was only started
 * counts too), and a question about the Nunchuk when Boxing is one of the
 * events.
 */
class RPSportsLytPhysicalMenu {
public:
    /**
     * @brief Result of the screen
     */
    enum EState {
        EState_Back = 1,   //!< Going back to the sports menu
        EState_Active = 2, //!< Screen is in use
        EState_End = 3,    //!< Not reached (see EMenuState_Push)
    };

    /**
     * @brief Step of the screen while it is in use
     */
    enum EMenuState {
        EMenuState_Reset,        //!< Not started
        EMenuState_Select,       //!< Waiting for a button
        EMenuState_Back,         //!< Push animation of the back button
        EMenuState_In,           //!< In animation
        EMenuState_FirstIn,      //!< In animation (first test)
        EMenuState_FirstWindow,  //!< Explaining the test (first test)
        EMenuState_BoxingPush,   //!< Push animation before the question
        EMenuState_BoxingWindow, //!< Asking whether the Nunchuk can be used
        EMenuState_NoBoxingWindow, //!< Saying that Boxing is left out
        EMenuState_DoneWindow,   //!< Saying that today's test is taken
        EMenuState_Save,         //!< Waiting for the save, then the test starts
        EMenuState_Push,         //!< Push animation (no code sets this state)
    };

    /**
     * @brief Button that the player can select
     */
    enum EButton {
        EButton_Test,  //!< Starts a test
        EButton_Graph, //!< The graph. Changes the number of months in it

        EButton_Max
    };

    /**
     * @brief Text with an animation. The screen hides both
     */
    enum EText {
        EText_Measure,     //!< "Testing..."
        EText_SpAgeResult, //!< Highlight behind the fitness age

        EText_Max
    };

    /**
     * @brief Pane that the screen shows or hides
     */
    enum EPane {
        EPane_Graph1,      //!< Background of the graph for one month
        EPane_Graph2,      //!< Background of the graph for two months
        EPane_Graph3,      //!< Background of the graph for three months
        EPane_Measure,     //!< "Testing..."
        EPane_Result,      //!< Bar with the text of the results
        EPane_Button,      //!< Button that starts a test
        EPane_SpAge0,      //!< Label of the fitness age
        EPane_SpAge1,      //!< Fitness age
        EPane_SpAge2,      //!< Text after the fitness age (empty in English)
        EPane_SpAgeResult, //!< Highlight behind the fitness age
        EPane_ResultAge,   //!< Large age of the results

        EPane_Max
    };

public:
    virtual void Init(); // at 0x8
    virtual void LoadResource(EGG::Archive* pCommon, EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0xC
    virtual void Reset(RPGrpScreen* pScreen);              // at 0x10
    virtual void Calc();                                   // at 0x14
    virtual void Draw();                                   // at 0x18
    virtual void Exit();                                   // at 0x1C

    void Start();
    bool IsBack() const;
    bool IsEnd() const;
    void UpdateState();
    void DrawFront();
    void DrawGraph3D();
    void DrawGraph();

    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

private:
    /**
     * @brief Animation slot of a button (see RPUtlLytButton)
     */
    enum EAnm {
        EAnm_NotAvailable, //!< Gray button, when today's test is taken
        EAnm_ActiveOn,     //!< Selected
        EAnm_ActiveOff,    //!< No longer selected (EAnm_ActiveOn backwards)
        EAnm_Push,         //!< Pushed
    };

    /**
     * @brief Whether the pointer is on the back button
     */
    enum EBackState {
        EBackState_On = 0,
        EBackState_Off = 2,
    };

private:
    bool UpdatePointer() DECOMP_DONT_INLINE;
    int GetButtonAt(EGG::Vector2f pos);
    int SelectByKey(int select);
    void LoadButtons(RPSysLayout* pLayout);
    void InitButtons(RPSysLayout* pLayout);
    void PlayCursorSe(EGG::Vector2f pos);

    void ChangeSelect(int next);
    void PlayDecideSe(const char* pName);
    void PushButton(int select);
    void PushGraph(int select);
    void OpenWindow(u32 group);

private:
    s32 mState;                              // at 0x4, see EState
    s32 mBackState;                          // at 0x8, see EBackState
    s32 mMenuState;                          // at 0xC, see EMenuState
    RPSportsLayoutButtonMgr* mpButtonMgr;    // at 0x10
    RPUtlLytButton* mpButtons[EButton_Max];  // at 0x14
    u8 _1C[0x24 - 0x1C];                     // at 0x1C
    RPSportsLayoutButtonMgr* mpTextMgr;      // at 0x24
    RPUtlLytButton* mpTexts[EText_Max];      // at 0x28
    nw4r::lyt::Pane* mpPlayerPane;           // at 0x30, place of mpIcon
    nw4r::lyt::Pane* mpPanes[EPane_Max];     // at 0x34
    s32 mTimer;                              // at 0x60, for the animations
    s32 mLastSelect;                         // at 0x64, last button (never -1)
    u8 _68[0x6C - 0x68];                     // at 0x68
    s32 mKeySelect;                          // at 0x6C, button in key mode
    s32 mSelect;                             // at 0x70, button or -1
    bool mIsPointerValid;                    // at 0x74 (never read)
    bool mIsKeyMode;                         // at 0x75, +Control Pad selects
    bool mUnk76;                             // at 0x76 (never read)
    s32 mAlpha;                              // at 0x78, of the graph and mpIcon
    nw4r::lyt::Pane* mpTargetPane;           // at 0x7C, for mFrameCursor
    EGG::Vector2f mPointerPos;               // at 0x80, in layout units
    EGG::Vector2f mPointerRatio;             // at 0x88, -1 to 1 on the screen
    RPGrpScreen* mpScreen;                   // at 0x90
    RPSysLayout* mpLayout;                   // at 0x94
    RPSysLayout* mpFrontLayout;              // at 0x98, over the graph
    RPSportsLytMenuFrame* mpMenuFrame;       // at 0x9C (never read)
    RPSysLytAnmObj* mpInAnm;                 // at 0xA0
    RPSysLytAnmObj* mpFrontInAnm;            // at 0xA4
    RPUtlLytFrameCursor mFrameCursor;        // at 0xA8
    RPSysLytResAccessor* mpAccessor;         // at 0x300
    u8 _304[0x308 - 0x304];                  // at 0x304
    RPSysMessage* mpMessage;                 // at 0x308
    RPSysSystemWinMgr* mpWinMgr;             // at 0x30C
    RPSysKokeshiIcon* mpIcon;                // at 0x310, Mii of the player
    RPSportsPhysicalText* mpText;            // at 0x314
    RPSportsPhysicalGraph* mpGraph;          // at 0x318
    s32 mSports[3];                          // at 0x31C, events of the test
    s32 mGames[3];                           // at 0x328, training of each event
    void* mpPointTexture;                    // at 0x334
    RPSportsLytBackButton* mpBackButton;     // at 0x338
    RPSportsAlphaCtrl* mpAlphaCtrl;          // at 0x33C
};

//! @}

#endif
