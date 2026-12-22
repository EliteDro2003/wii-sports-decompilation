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
 * @brief Fitness test results (spFTest_00.brlyt, spFTest_01.brlyt)
 * @details Counts up the fitness age, stamps it on the screen and then shows
 * the graph of past results. RPSportsPhysicalResultScene owns it. The vtable
 * has no destructor and the constructor is inline (it only constructs the
 * frame cursor). Size 0x348.
 */
class RPSportsLytPhysicalResult {
public:
    enum EState {
        EState_Active = 2, //!< Results are shown
        EState_End = 3,    //!< Going back to the sports menu
    };

    enum EMenuState {
        EMenuState_In = 0,      //!< Opening animation
        EMenuState_GraphIn = 1, //!< Waiting for the graph
        EMenuState_Measure = 2, //!< Counting the age
        EMenuState_Age = 3,     //!< Showing the age
        EMenuState_Tilt = 4,    //!< Age is about to fall over
        EMenuState_Crash = 5,   //!< Age has fallen over
        EMenuState_CrashOut = 6, //!< Hiding the fallen age
        EMenuState_AgeOut = 7,  //!< Hiding the age
        EMenuState_Wait = 8,    //!< Waiting for the A button
        EMenuState_Reset = 9,   //!< Not started
        EMenuState_Select = 10, //!< Waiting for a button
        EMenuState_ButtonIn = 12, //!< Showing the buttons
        EMenuState_Save = 13,   //!< Waiting for the save
        EMenuState_Push = 14,   //!< Button animation
    };

    enum EButton {
        EButton_End,   //!< Leaves the results
        EButton_Graph, //!< Changes the graph

        EButton_Max
    };

    //! Animated parts. The first four are in spFTest_00.brlyt, the others in
    //! spFTest_01.brlyt.
    enum EText {
        EText_Measure,
        EText_SpAgeResult,
        EText_Result,
        EText_SpAge,
        EText_Banner,
        EText_ResultAge,
        EText_ResultSpAge,
        EText_Back,

        EText_Max
    };

    enum EPane {
        EPane_Graph1,
        EPane_Graph2,
        EPane_Graph3,
        EPane_Measure,
        EPane_Result,
        EPane_Button,

        EPane_Max
    };

public:
    /**
     * @brief Creates the objects that the layout uses
     */
    virtual void Init(); // at 0x8

    /**
     * @brief Loads the layouts, animations, messages and effects
     *
     * @param pCommon Archive that holds the point texture and the effects
     * @param pLocal Archive that holds spFTest.arc
     * @param pStaticLocal Archive that holds the cursor layout
     */
    virtual void LoadResource(EGG::Archive* pCommon, EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0xC

    /**
     * @brief Resets the results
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
     * @brief Tests whether the player has left the results
     */
    bool IsEnd() const;

    /**
     * @brief Updates the sequence and handles the input
     */
    void UpdateState();

    /**
     * @brief Draws the age layout (spFTest_01.brlyt)
     */
    void DrawAge();

    /**
     * @brief Draws the lines of the graph
     */
    void DrawGraph3D();

    /**
     * @brief Draws the points of the graph
     */
    void DrawGraph();

    /**
     * @brief Gets the length of the measurement
     *
     * @param type Kind of measurement (0, 1 or other)
     */
    static int GetMeasureFrame(int type);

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
    s32 mState;                             // at 0x4
    s32 mBackState;                         // at 0x8 (only written)
    s32 mMenuState;                         // at 0xC
    RPSportsLayoutButtonMgr* mpButtonMgr;   // at 0x10
    RPUtlLytButton* mpButtons[EButton_Max]; // at 0x14
    RPSportsLayoutButtonMgr* mpTextMgr;     // at 0x1C
    RPUtlLytButton* mpTexts[EText_Max];     // at 0x20
    nw4r::lyt::Pane* mpPlayerPane;          // at 0x40
    nw4r::lyt::Pane* mpPanes[EPane_Max];    // at 0x44
    s32 mTimer;                             // at 0x5C
    s32 mLastSelect;                        // at 0x60
    u8 _64[0x68 - 0x64];                    // at 0x64
    s32 mKeySelect;                         // at 0x68
    s32 mSelect;                            // at 0x6C
    bool mIsPointerValid;                   // at 0x70
    bool mIsKeyMode;                        // at 0x71
    bool mUnk72;                            // at 0x72
    s32 mAlpha;                             // at 0x74
    nw4r::lyt::Pane* mpTargetPane;          // at 0x78
    EGG::Vector2f mPointerPos;              // at 0x7C
    EGG::Vector2f mPointerRatio;            // at 0x84
    RPGrpScreen* mpScreen;                  // at 0x8C
    RPSysLayout* mpLayout;                  // at 0x90
    RPSysLayout* mpAgeLayout;               // at 0x94
    u8 _98[0x9C - 0x98];                    // at 0x98
    RPSysLytAnmObj* mpInAnm;                // at 0x9C
    RPSysLytAnmObj* mpAgeInAnm;             // at 0xA0
    RPUtlLytFrameCursor mFrameCursor;       // at 0xA4
    RPSysLytResAccessor* mpAccessor;        // at 0x2FC
    u8 _300[0x304 - 0x300];                 // at 0x300
    RPSysMessage* mpMessage;                // at 0x304
    RPSysSystemWinMgr* mpWinMgr;            // at 0x308
    RPSysKokeshiIcon* mpIcon;               // at 0x30C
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
