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
 * @brief Fitness test menu (spFTest_00.brlyt, spFTest_01.brlyt)
 * @details Shows the graph of past results, a button that starts a new test
 * and a back button. RPSportsPhysicalMenuScene owns it. The vtable has no
 * destructor and the constructor is inline (it only constructs the frame
 * cursor). Size 0x340.
 */
class RPSportsLytPhysicalMenu {
public:
    enum EState {
        EState_Back = 1,   //!< Going back to the sports menu
        EState_Active = 2, //!< Menu is shown
        EState_End = 3,    //!< Going on to the first event
    };

    enum EMenuState {
        EMenuState_0,
        EMenuState_Select,         //!< Waiting for a button
        EMenuState_Back,           //!< Waiting for the back button
        EMenuState_In,             //!< Opening animation
        EMenuState_FirstIn,        //!< Opening animation (first test)
        EMenuState_FirstWindow,    //!< Explaining the first test
        EMenuState_BowlingPush,    //!< Button animation before the question
        EMenuState_BowlingWindow,  //!< Asking whether bowling can be used
        EMenuState_NoBowlingWindow, //!< Player answered "No"
        EMenuState_DoneWindow,     //!< Today's test has already been taken
        EMenuState_Save,           //!< Waiting for the save
        EMenuState_Push,           //!< Button animation
    };

    enum EButton {
        EButton_Test,  //!< Starts a test
        EButton_Graph, //!< Changes the graph

        EButton_Max
    };

    enum EPane {
        EPane_Graph1,
        EPane_Graph2,
        EPane_Graph3,
        EPane_Measure,
        EPane_Result,
        EPane_Button,
        EPane_SpAge0,
        EPane_SpAge1,
        EPane_SpAge2,
        EPane_SpAgeResult,
        EPane_ResultAge,

        EPane_Max
    };

public:
    /**
     * @brief Creates the objects that the layout uses
     */
    virtual void Init(); // at 0x8

    /**
     * @brief Loads the layouts, animations and messages
     *
     * @param pCommon Archive that holds the graph's point texture
     * @param pLocal Archive that holds spFTest.arc
     * @param pStaticLocal Archive that holds the cursor layout
     */
    virtual void LoadResource(EGG::Archive* pCommon, EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0xC

    /**
     * @brief Resets the menu
     *
     * @param pScreen Screen that the graph is drawn to
     */
    virtual void Reset(RPGrpScreen* pScreen); // at 0x10

    virtual void Calc(); // at 0x14
    virtual void Draw(); // at 0x18
    virtual void Exit(); // at 0x1C

    /**
     * @brief Starts the opening animation
     */
    void Start();

    /**
     * @brief Tests whether the player went back
     */
    bool IsBack() const;

    /**
     * @brief Tests whether a test is about to start
     */
    bool IsEnd() const;

    /**
     * @brief Handles the input
     */
    void UpdateState();

    /**
     * @brief Draws the button layout (spFTest_01.brlyt)
     */
    void DrawButton();

    /**
     * @brief Draws the lines of the graph
     */
    void DrawGraph3D();

    /**
     * @brief Draws the points of the graph
     */
    void DrawGraph();

    /**
     * @brief Sets the menu frame
     */
    void SetMenuFrame(RPSportsLytMenuFrame* pFrame) {
        mpMenuFrame = pFrame;
    }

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
    s32 mState;                              // at 0x4
    s32 mBackState;                          // at 0x8 (2: off the back button)
    s32 mMenuState;                          // at 0xC
    RPSportsLayoutButtonMgr* mpButtonMgr;    // at 0x10
    RPUtlLytButton* mpButtons[EButton_Max];  // at 0x14
    u8 _1C[0x24 - 0x1C];                     // at 0x1C
    RPSportsLayoutButtonMgr* mpTextMgr;      // at 0x24
    RPUtlLytButton* mpTexts[2];              // at 0x28
    nw4r::lyt::Pane* mpPlayerPane;           // at 0x30
    nw4r::lyt::Pane* mpPanes[EPane_Max];     // at 0x34
    s32 mTimer;                              // at 0x60
    s32 mLastSelect;                         // at 0x64
    u8 _68[0x6C - 0x68];                     // at 0x68
    s32 mKeySelect;                          // at 0x6C
    s32 mSelect;                             // at 0x70
    bool mIsPointerValid;                    // at 0x74
    bool mIsKeyMode;                         // at 0x75
    bool mUnk76;                             // at 0x76
    s32 mAlpha;                              // at 0x78
    nw4r::lyt::Pane* mpTargetPane;           // at 0x7C
    EGG::Vector2f mPointerPos;               // at 0x80
    EGG::Vector2f mPointerRatio;             // at 0x88
    RPGrpScreen* mpScreen;                   // at 0x90
    RPSysLayout* mpLayout;                   // at 0x94
    RPSysLayout* mpButtonLayout;             // at 0x98
    RPSportsLytMenuFrame* mpMenuFrame;       // at 0x9C
    RPSysLytAnmObj* mpInAnm;                 // at 0xA0
    RPSysLytAnmObj* mpButtonInAnm;           // at 0xA4
    RPUtlLytFrameCursor mFrameCursor;        // at 0xA8
    RPSysLytResAccessor* mpAccessor;         // at 0x300
    u8 _304[0x308 - 0x304];                  // at 0x304
    RPSysMessage* mpMessage;                 // at 0x308
    RPSysSystemWinMgr* mpWinMgr;             // at 0x30C
    RPSysKokeshiIcon* mpIcon;                // at 0x310
    RPSportsPhysicalText* mpText;            // at 0x314
    RPSportsPhysicalGraph* mpGraph;          // at 0x318
    s32 mSports[3];                          // at 0x31C
    s32 mGames[3];                           // at 0x328
    void* mpPointTexture;                    // at 0x334
    RPSportsLytBackButton* mpBackButton;     // at 0x338
    RPSportsAlphaCtrl* mpAlphaCtrl;          // at 0x33C
};

//! @}

#endif
