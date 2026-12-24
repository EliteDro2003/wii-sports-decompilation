#ifndef RP_SPORTS_GOL_COURSE_SELECT_SCENE_H
#define RP_SPORTS_GOL_COURSE_SELECT_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPSportsLytBackButton;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytBounding;
class RPSysLytResAccessor;
class RPUtlLytFrameCursor;

// NOTE: The names of the members are guesses.

/**
 * @brief Sports Pack golf course select scene
 *
 * The player selects the nine holes or one of the three courses with three
 * holes, with the pointer or the direction buttons. The choice goes to
 * RPSportsStaticMem, and the golf scene starts.
 */
class RPGolCourseSelectScene : public RPSysScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPGolCourseSelectScene(); // at 0x8

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54
    virtual void UserDraw();     // at 0x5C

private:
    static const int COURSE_MAX = 4;

    //! State of the screen
    enum EState {
        EState_Start,
        EState_In, //!< The screen appears
        EState_Wait,
    };

    //! State of the button of a course
    enum EButtonState {
        EButtonState_On, //!< Selected
        EButtonState_Off,
        EButtonState_Push,
    };

    //! State of the back button
    enum EBackState {
        EBackState_Start,
        EBackState_In, //!< The button appears
        EBackState_Wait,
        EBackState_Focus, //!< Pointed at
        EBackState_Push,
        EBackState_End, //!< The scene can change
    };

    //! Button of a course
    struct Button {
        int state;                   // at 0x0, EButtonState
        int prevState;               // at 0x4, or -1 at the start
        RPSysLytAnmObj* pActiveAnm;  // at 0x8
        RPSysLytAnmObj* pPushAnm;    // at 0xC
        RPSysLytBounding* pBounding; // at 0x10, pane for the pointer test
        nw4r::lyt::Pane* pPane;      // at 0x14, pane that the animations move
    };

private:
    int unk44;                          // at 0x44, set to 0, never read
    bool mIsHide;                       // at 0x48, never set to true
    RPSysLayout* mpLayout;              // at 0x4C
    RPSysLytResAccessor* mpResAccessor; // at 0x50
    RPSysLytAnmObj* mpInAnm;            // at 0x54
    RPSysLytAnmObj* mpBgAnm;            // at 0x58
    int mState;                         // at 0x5C, EState
    nw4r::lyt::Pane* mpBgPane;          // at 0x60
    //! Nine holes, beginner, intermediate and expert
    Button mButtons[COURSE_MAX]; // at 0x64
    bool mIsDecided;             // at 0xC4, a button was pushed
    //! Button that the control pad selects, or -1 for the pointer
    int mCursor;                         // at 0xC8
    int mLastCursor;                     // at 0xCC, last selected button
    RPUtlLytFrameCursor* mpFrameCursor;  // at 0xD0, frame around the selection
    RPSportsLytBackButton* mpBackButton; // at 0xD4
    int mBackState;                      // at 0xD8, EBackState
    bool mIsBack;                        // at 0xDC, go back to the main scene
    int mTimer;                          // at 0xE0, frames since the start
};

//! @}

#endif
