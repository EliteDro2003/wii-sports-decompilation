#ifndef RP_KERNEL_PAUSE_MENU_H
#define RP_KERNEL_PAUSE_MENU_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>

#include <nw4r/lyt.h>

//! @addtogroup rp_kernel
//! @{

// Forward declarations
class RPSysLytBounding;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPUtlLytFrameCursor;

/**
 * @brief Pause menu layout
 */
class RPSysPauseMenu {
public:
    /**
     * @brief Menu button
     */
    enum EButton {
        EButton_Continue, //!< Closes the menu
        EButton_Retry,    //!< Starts the game over
        EButton_Quit,     //!< Quits the game

        EButton_Max,
        EButton_None = EButton_Max //!< Nothing has been selected yet
    };

public:
    /**
     * @brief Constructor
     */
    RPSysPauseMenu();

    /**
     * @brief Destructor
     */
    ~RPSysPauseMenu();

    /**
     * @brief Loads the menu's resources
     */
    void createLayout();

    /**
     * @brief Opens the menu
     */
    void start();

    /**
     * @brief Updates the menu's state
     *
     * @return Selected button, once the menu has closed
     */
    u8 update();

    /**
     * @brief Draws the menu
     */
    void draw();

    /**
     * @brief Sets the player which controls the menu
     *
     * @param player Player slot index
     */
    void setPlayer(u8 player) {
        mPlayer = player;
    }

private:
    /**
     * @brief Menu state
     */
    enum EState {
        EState_In = 1 << 0,     //!< Menu is opening
        EState_Active = 1 << 1, //!< Menu is accepting input
        EState_Push = 1 << 2,   //!< Button was pushed
        EState_Out = 1 << 3,    //!< Menu is closing
    };

    /**
     * @brief Button animation
     */
    enum EButtonAnm {
        EButtonAnm_Off,  //!< Button is deselected
        EButtonAnm_On,   //!< Button is selected
        EButtonAnm_Push, //!< Button is pushed

        EButtonAnm_Max
    };

    /**
     * @brief Button information
     */
    struct ButtonInfo {
        u8 isSelect;                             // at 0x0
        u8 anm;                                  // at 0x1
        nw4r::lyt::Pane* pNPane;                 // at 0x4
        RPSysLytBounding* pBPane;                // at 0x8
        RPSysLytTextBox* pTxtPane;               // at 0xC
        RPSysLytAnmObj* pAnmObj[EButtonAnm_Max]; // at 0x10
    };

private:
    /**
     * @brief Updates the menu while it is accepting input
     */
    void calcActive();

    /**
     * @brief Updates the selected button
     */
    void calcSelect();

    /**
     * @brief Forces the buttons to the end of their selection animations
     */
    void adjustButton();

    /**
     * @brief Pushes the selected button
     */
    void pushButton();

    /**
     * @brief Starts the specified button animation
     *
     * @param button Button index
     * @param anm Animation index
     */
    void startButtonAnm(u8 button, u8 anm);

    /**
     * @brief Deselects all buttons and restarts their animations
     */
    void resetAllButton();

    /**
     * @brief Checks whether the player's cursor is pointing at a button
     */
    bool isDpdOnButton();

    /**
     * @brief Checks the player's controller for directional input
     *
     * @return Whether there was any input
     */
    bool isKeyInput();

    /**
     * @brief Updates the player's cursor state
     */
    void checkDpd() {
        mIsPrevDpdOnButton = mIsDpdOnButton;

        if (mButtonTimer == 0) {
            mIsDpdOnButton = isDpdOnButton();
        } else {
            mIsDpdOnButton = mIsPrevDpdOnButton;
        }
    }

    /**
     * @brief Gets the length of the specified animation, in frames
     *
     * @param pAnmObj Animation
     */
    static int getAnmLength(RPSysLytAnmObj* pAnmObj) {
        return pAnmObj->getEndFrame() - pAnmObj->getStartFrame();
    }

private:
    //! Layout file names of the button selection animations
    static const char* BUTTON_SELECT_ANM_NAMES[EButtonAnm_Max];
    //! Layout file names of the button animations
    static const char* BUTTON_ANM_NAMES[EButtonAnm_Max];
    //! Names of the button panes
    static const char* BUTTON_PANE_NAMES[EButton_Max];
    //! Names of the button bounding panes
    static const char* BUTTON_BOUNDING_NAMES[EButton_Max];
    //! Names of the button textboxes
    static const char* BUTTON_TEXT_BOX_NAMES[EButton_Max];

    //! Layout resource accessor
    RPSysLytResAccessor* mpResAccessor; // at 0x0
    //! Menu layout
    RPSysLayout* mpLayout; // at 0x4

    //! Menu opening animation
    RPSysLytAnmObj* mpAnmObjIn; // at 0x8
    //! Menu closing animation
    RPSysLytAnmObj* mpAnmObjOut; // at 0xC
    //! Frames until the next state change
    int mWaitTimer; // at 0x10

    //! Pane which contains the menu
    nw4r::lyt::Pane* mpCenterPane; // at 0x14
    //! Background pane
    nw4r::lyt::Pane* mpBgPane; // at 0x18

    //! Menu buttons
    ButtonInfo mButton[EButton_Max]; // at 0x1C
    //! Cursor which surrounds the selected button
    RPUtlLytFrameCursor* mpFrameCursor; // at 0x70

    //! Menu state
    int mState; // at 0x74
    //! Whether the menu has not been updated since it was opened
    bool mIsFirstFrame; // at 0x78

    //! Whether the player's cursor is pointing at a button
    bool mIsDpdOnButton; // at 0x79
    //! Whether the player's cursor was pointing at a button in the last frame
    bool mIsPrevDpdOnButton; // at 0x7A
    //! Whether the player's controller has directional input
    bool mIsKeyInput; // at 0x7B
    //! Whether the menu is controlled with directional input
    bool mIsKeyMode; // at 0x7C

    //! Button at which the player's cursor is pointing
    u8 mPointButton; // at 0x7D
    //! Button to select through directional input
    u8 mNextButton; // at 0x7E
    //! Selected button
    u8 mSelectButton; // at 0x7F

    //! Player which controls the menu
    u8 mPlayer; // at 0x80
    //! Frames until the button animation finishes
    int mButtonTimer; // at 0x84
};

//! @}

#endif
