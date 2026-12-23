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

    enum EState {
        EState_Start,
        EState_In,
        EState_Wait,
    };

    enum EButtonState {
        EButtonState_On, //!< Pointed at
        EButtonState_Off,
        EButtonState_Push,
    };

    enum EBackState {
        EBackState_Start,
        EBackState_In,
        EBackState_Wait,
        EBackState_Focus,
        EBackState_Push,
        EBackState_End,
    };

    //! Button of a course
    struct Button {
        int state;                    // at 0x0
        int prevState;                // at 0x4
        RPSysLytAnmObj* pActiveAnm;   // at 0x8
        RPSysLytAnmObj* pPushAnm;     // at 0xC
        RPSysLytBounding* pBounding;  // at 0x10
        nw4r::lyt::Pane* pPane;       // at 0x14
    };

private:
    int unk44;                          // at 0x44
    bool mIsHide;                       // at 0x48
    RPSysLayout* mpLayout;              // at 0x4C
    RPSysLytResAccessor* mpResAccessor; // at 0x50
    RPSysLytAnmObj* mpInAnm;            // at 0x54
    RPSysLytAnmObj* mpBgAnm;            // at 0x58
    int mState;                         // at 0x5C
    nw4r::lyt::Pane* mpBgPane;          // at 0x60
    Button mButtons[COURSE_MAX];        // at 0x64
    bool mIsDecided;                    // at 0xC4
    //! Button that the control pad selects, or -1 for the pointer
    int mCursor;                        // at 0xC8
    int mLastCursor;                    // at 0xCC
    RPUtlLytFrameCursor* mpFrameCursor; // at 0xD0
    RPSportsLytBackButton* mpBackButton; // at 0xD4
    int mBackState;                     // at 0xD8
    bool mIsBack;                       // at 0xDC
    int mTimer;                         // at 0xE0
};

//! @}

#endif
