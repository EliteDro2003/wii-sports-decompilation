#ifndef RP_SPORTS_COMMON_LYT_BUTTON_H
#define RP_SPORTS_COMMON_LYT_BUTTON_H
#include <Pack/types_pack.h>

#include <egg/math.h>
#include <nw4r/lyt.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLayoutCursorBase;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytBounding;
class RPSysLytResAccessor;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Layout button driven by a RPSportsLayoutCursorBase
 */
class RPSportsLytButton {
    friend class RPSportsLayoutCursorBase;

public:
    enum EState {
        EState_On,     //!< Selected
        EState_Off,    //!< Not selected
        EState_Decide, //!< Pressed

        EState_Max
    };

    enum EDirection {
        EDirection_Right,
        EDirection_Left,
        EDirection_Up,
        EDirection_Down,

        EDirection_Max
    };

    /**
     * @brief Construction arguments
     */
    struct Arg {
        s32 id;                         // at 0x0
        RPSysLayout* pLayout;           // at 0x4
        RPSysLytResAccessor* pAccessor; // at 0x8
        const char* pPaneName;          // at 0xC
        const char* pBoundingName;      // at 0x10
        const char* pOnAnmName;         // at 0x14
        //! NULL to play the "on" animation backwards
        const char* pOffAnmName;    // at 0x18
        const char* pDecideAnmName; // at 0x1C

        Arg()
            : id(0),
              pLayout(NULL),
              pAccessor(NULL),
              pPaneName(NULL),
              pBoundingName(NULL),
              pOnAnmName(NULL),
              pOffAnmName(NULL),
              pDecideAnmName(NULL) {}
    };

public:
    /**
     * @brief Constructor
     *
     * @param rArg Construction arguments
     */
    RPSportsLytButton(const Arg& rArg);

    /**
     * @brief Returns the button to its unselected state
     */
    void Reset();

    /**
     * @brief Updates the button's state and binds its animation
     *
     * @param selected Whether the button is selected with the D-pad
     * @param forceBind Whether to bind by name prefix
     * @return Whether the decide animation has finished
     */
    bool Calc(int selected, int forceBind);

    /**
     * @brief Changes the state and starts its animation
     *
     * @param state New state
     */
    void SetState(int state);

    /**
     * @brief Tests whether the pointer is over the button
     *
     * @param rPos Pointer position
     * @param valid Whether the pointer position is valid
     */
    int CheckPointer(EGG::Vector2f& rPos, int valid);

    /**
     * @brief Sets the button that the D-pad selects next
     *
     * @param dir Direction
     * @param pButton Button in that direction
     */
    void SetNeighbor(EDirection dir, RPSportsLytButton* pButton) {
        mpNeighbors[dir] = pButton;
    }

private:
    s32 mID;                                      // at 0x0
    RPSysLayout* mpLayout;                        // at 0x4
    nw4r::lyt::Pane* mpPane;                      // at 0x8
    RPSysLytBounding* mpBounding;                 // at 0xC
    RPSportsLytButton* mpNeighbors[EDirection_Max]; // at 0x10
    RPSportsLytButton* mpNext;                    // at 0x20
    RPSportsLytButton* mpPrev;                    // at 0x24
    RPSysLytAnmObj* mpAnms[EState_Max];           // at 0x28
    int mState;                                   // at 0x34
    int mIsPointed;                               // at 0x38
    int mIsOffReverse;                            // at 0x3C
    RPSportsLayoutCursorBase* mpCursor;           // at 0x40
};

//! @}

#endif
