#ifndef RP_SPORTS_COMMON_PHYSICAL_RESULT_LYT_H
#define RP_SPORTS_COMMON_PHYSICAL_RESULT_LYT_H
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
class RPSportsLytAButton;
class RPSportsPhysicalGraph;
class RPSportsPhysicalText;
class RPSysEffect;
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
 * @brief Results of the Wii Fitness test (spFTest_00.brlyt, spFTest_01.brlyt)
 * @details RPSportsPhysicalResultScene owns it. The scene calls Reset and
 * Start, then UpdateState and Calc every frame.
 *
 * The screen measures the results, shows the fitness age in large digits, and
 * then puts it next to the graph. After the A button the player can change the
 * graph or leave. Sometimes (RPSportsPhysicalGraph::IsCrash) a wrong age comes
 * first. It tilts, and the real age falls from above and knocks it away. The
 * code calls this the crash.
 */
class RPSportsLytPhysicalResult {
public:
    /**
     * @brief Result of the screen
     */
    enum EState {
        EState_Active = 2, //!< Screen is in use
        EState_End = 3,    //!< Player has left the results
    };

    /**
     * @brief Step of the screen while it is in use
     */
    enum EMenuState {
        EMenuState_In = 0,        //!< In animation
        EMenuState_GraphIn = 1,   //!< Waiting for the save and the graph
        EMenuState_Measure = 2,   //!< Measuring ("Testing...")
        EMenuState_Age = 3,       //!< Showing the large age
        EMenuState_Tilt = 4,      //!< Crash: the wrong age tilts
        EMenuState_Crash = 5,     //!< Crash: the real age has hit the wrong one
        EMenuState_CrashOut = 6,  //!< Hiding the large age after the crash
        EMenuState_AgeOut = 7,    //!< Hiding the large age
        EMenuState_Wait = 8,      //!< Waiting for the A button
        EMenuState_Reset = 9,     //!< Not started
        EMenuState_Select = 10,   //!< Waiting for a button
        EMenuState_ButtonIn = 12, //!< Showing the buttons
        EMenuState_Save = 13,     //!< Waiting for the save (no code sets it)
        EMenuState_Push = 14,     //!< Push animation of the end button
    };

    /**
     * @brief Button that the player can select
     */
    enum EButton {
        EButton_End,   //!< Leaves the results
        EButton_Graph, //!< The graph. Changes the number of months in it

        EButton_Max
    };

    /**
     * @brief Part with its own animations
     * @details The first four are in spFTest_00.brlyt, the others in
     * spFTest_01.brlyt.
     */
    enum EText {
        EText_Measure,     //!< "Testing..."
        EText_SpAgeResult, //!< Highlight behind the fitness age
        EText_Result,      //!< Bar with the text of the results
        EText_SpAge,       //!< Fitness age next to the graph
        EText_Banner,      //!< "Results" banner
        EText_ResultAge,   //!< Large age
        EText_ResultSpAge, //!< Title of the large age
        EText_Back,        //!< Dark band behind the large age

        EText_Max
    };

    /**
     * @brief Pane that the screen shows or hides
     */
    enum EPane {
        EPane_Graph1,  //!< Background of the graph for one month
        EPane_Graph2,  //!< Background of the graph for two months
        EPane_Graph3,  //!< Background of the graph for three months
        EPane_Measure, //!< "Testing..."
        EPane_Result,  //!< Bar with the text of the results
        EPane_Button,  //!< Button that leaves the results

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
    bool IsEnd() const;
    void UpdateState();
    void DrawFront();
    void DrawGraph3D();
    void DrawGraph();
    static int GetMeasureFrame(int isCrash);

private:
    /**
     * @brief Animation slot of a button (see RPUtlLytButton)
     */
    enum EAnm {
        EAnm_In,        //!< Appears (the graph moves up)
        EAnm_ActiveOn,  //!< Selected
        EAnm_ActiveOff, //!< No longer selected (EAnm_ActiveOn backwards)
        EAnm_Push,      //!< Pushed
    };

    /**
     * @brief Animation slot of a text (see RPUtlLytButton)
     */
    enum ETextAnm {
        ETextAnm_Out = 0,
        ETextAnm_In = 1,       //!< Appears, or blinks (Measure, SpAgeResult)
        ETextAnm_InBack = 2,   //!< ETextAnm_In backwards
        ETextAnm_CrashOut = 4, //!< Out animation after the crash
        ETextAnm_Crash = 5,    //!< The real age knocks the wrong one away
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

private:
    s32 mState;                             // at 0x4, see EState
    s32 mBackState;                         // at 0x8 (never read)
    s32 mMenuState;                         // at 0xC, see EMenuState
    RPSportsLayoutButtonMgr* mpButtonMgr;   // at 0x10
    RPUtlLytButton* mpButtons[EButton_Max]; // at 0x14
    RPSportsLayoutButtonMgr* mpTextMgr;     // at 0x1C
    RPUtlLytButton* mpTexts[EText_Max];     // at 0x20
    nw4r::lyt::Pane* mpPlayerPane;          // at 0x40, place of mpIcon
    nw4r::lyt::Pane* mpPanes[EPane_Max];    // at 0x44
    s32 mTimer;                             // at 0x5C, frames left in the step
    s32 mLastSelect;                        // at 0x60, last button (never -1)
    u8 _64[0x68 - 0x64];                    // at 0x64
    s32 mKeySelect;                         // at 0x68, button in key mode
    s32 mSelect;                            // at 0x6C, button or -1
    bool mIsPointerValid;                   // at 0x70 (never read)
    bool mIsKeyMode;                        // at 0x71, +Control Pad selects
    bool mUnk72;                            // at 0x72 (never read)
    s32 mAlpha;                             // at 0x74, of the graph and mpIcon
    nw4r::lyt::Pane* mpTargetPane;          // at 0x78, for mFrameCursor
    EGG::Vector2f mPointerPos;              // at 0x7C, in layout units
    EGG::Vector2f mPointerRatio;            // at 0x84, -1 to 1 on the screen
    RPGrpScreen* mpScreen;                  // at 0x8C
    RPSysLayout* mpLayout;                  // at 0x90
    RPSysLayout* mpFrontLayout;             // at 0x94, over the graph
    u8 _98[0x9C - 0x98];                    // at 0x98
    RPSysLytAnmObj* mpInAnm;                // at 0x9C
    RPSysLytAnmObj* mpFrontInAnm;           // at 0xA0
    RPUtlLytFrameCursor mFrameCursor;       // at 0xA4
    RPSysLytResAccessor* mpAccessor;        // at 0x2FC
    u8 _300[0x304 - 0x300];                 // at 0x300
    RPSysMessage* mpMessage;                // at 0x304
    RPSysSystemWinMgr* mpWinMgr;            // at 0x308
    RPSysKokeshiIcon* mpIcon;               // at 0x30C, Mii of the player
    RPSportsPhysicalText* mpText;           // at 0x310
    RPSportsPhysicalGraph* mpGraph;         // at 0x314
    u8 _318[0x330 - 0x318];                 // at 0x318
    void* mpPointTexture;                   // at 0x330
    RPSportsLytAButton* mpAButton;          // at 0x334
    RPSportsAlphaCtrl* mpAlphaCtrl;         // at 0x338
    RPSysEffect* mpAppearEffect;            // at 0x33C
    RPSysEffect* mpSmokeEffect;             // at 0x340
    s32 mAgeFrame;                          // at 0x344 (only counted up)
};

//! @}

#endif
