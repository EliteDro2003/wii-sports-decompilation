#ifndef RP_KERNEL_MESSAGE_WINDOW_MGR_H
#define RP_KERNEL_MESSAGE_WINDOW_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>

#include <egg/core.h>
#include <egg/prim.h>

#include <nw4r/lyt.h>

#include <cwchar>

//! @addtogroup rp_kernel
//! @{

// Forward declarations
class RPSportsLytAButton;
class RPSysLayout;
class RPSysLytAnmObj;
class RPSysLytResAccessor;
class RPSysLytTextBox;
class RPSysMessage;

/**
 * @brief Message window manager
 * @details The message window shows a single message during gameplay, such as
 * the training instructions
 */
class RPSysMessageWinMgr {
    RP_SINGLETON_DECL_EX(RPSysMessageWinMgr);

public:
    /**
     * @brief Window type
     */
    enum EWindowType {
        EWindowType_B, //!< Black window
        EWindowType_W, //!< White window

        EWindowType_Max
    };

    /**
     * @brief Window position
     */
    enum EPosition {
        EPosition_0,
        EPosition_1,
        EPosition_2,

        EPosition_Max
    };

public:
    /**
     * @brief Sets the appearance of the window
     *
     * @param type Window type
     * @param position Window position
     */
    void setWindow(EWindowType type, EPosition position);

    /**
     * @brief Sets the window's message
     * @details If the window is already open, the text fades to the new message
     *
     * @param pMessage Message holder
     * @param group Message group ID
     * @param idx Message index
     * @return Success
     */
    bool setMessage(RPSysMessage* pMessage, u32 group, u32 idx);

    /**
     * @brief Opens the window
     *
     * @param useAButton Whether to show the A button prompt
     * @param displayFrame How long the window stays open, in frames (zero keeps
     * it open until it is closed)
     * @return Success
     */
    bool open(bool useAButton, u16 displayFrame);

    /**
     * @brief Closes the window
     *
     * @return Success
     */
    bool close();

    /**
     * @brief Loads the message window's resources
     */
    void createMessageWindow();

    /**
     * @brief Resets the window's state
     */
    void reset();

    /**
     * @brief Updates the window's state
     */
    void update();

    /**
     * @brief Draws the window
     */
    void draw();

    // NOTE: The two accessors have no symbols. Names are guesses.
    /**
     * @brief Tests whether the window is visible
     */
    bool isActive() const {
        return mFlags.onBit(cFlag_Active);
    }
    /**
     * @brief Tests whether the window accepts requests
     */
    bool isWait() const {
        return mFlags.onBit(cFlag_Wait);
    }

private:
    /**
     * @brief State flags
     */
    enum {
        cFlag_Active,      //!< Window is visible
        cFlag_In,          //!< Window is opening
        cFlag_Out,         //!< Window is closing
        cFlag_Wait,        //!< Window is accepting requests
        cFlag_TextFadeIn,  //!< New message is appearing
        cFlag_TextFadeOut, //!< Old message is disappearing
        cFlag_ChangeWait,  //!< Waiting to change the message
        cFlag_CloseWait,   //!< Waiting to close the window
    };

    /**
     * @brief Window animation
     */
    enum EWindowAnm {
        EWindowAnm_In,  //!< Window opens
        EWindowAnm_Out, //!< Window closes

        EWindowAnm_Max
    };

    //! Maximum text length
    static const int cTextLengthMax = 128;
    //! Duration of the text fade, in frames
    static const int cTextFadeFrame = 10;
    //! Delay before handling a request, in frames
    static const int cRequestWaitFrame = 10;

private:
    /**
     * @brief Replaces the current message after its text has faded out
     */
    void changeMessage() {
        mTextFadeTimer = 0;
        mFlags.resetBit(cFlag_TextFadeOut);
        mFlags.setBit(cFlag_TextFadeIn);

        mText[0] = L'\0';
        std::wcscpy(mText, mNextText);
        mNextText[0] = L'\0';

        mpMessage = mpNextMessage;
        mMessageGroup = mNextMessageGroup;
        mMessageIndex = mNextMessageIndex;

        mpNextMessage = NULL;
        mNextMessageGroup = 0;
        mNextMessageIndex = 0;
    }

private:
    //! Layout resource accessor
    RPSysLytResAccessor* mpResAccessor; // at 0x8
    //! Window layouts
    RPSysLayout* mpLayout[EWindowType_Max]; // at 0xC
    //! Window animations
    RPSysLytAnmObj* mpAnmObj[EWindowType_Max][EWindowAnm_Max]; // at 0x14

    //! Window panes
    nw4r::lyt::Pane* mpWindowPane[EWindowType_Max]; // at 0x24
    //! Panes which mark the window positions
    nw4r::lyt::Pane* mpPositionPane[EWindowType_Max][EPosition_Max]; // at 0x2C
    //! Message textboxes
    RPSysLytTextBox* mpTextBox[EWindowType_Max]; // at 0x44

    //! State flags
    EGG::TBitFlag<u32> mFlags; // at 0x4C
    //! Window type
    EWindowType mWindowType; // at 0x50
    //! Window position
    EPosition mPosition; // at 0x54

    //! How long the window stays open, in frames
    u16 mDisplayFrame; // at 0x58
    //! Frames since the window was opened
    u16 mDisplayTimer; // at 0x5A
    u16 UNK_0x5C;      // at 0x5C
    //! Frames since the last request
    u16 mRequestTimer; // at 0x5E
    //! Frames since the text fade began
    u16 mTextFadeTimer; // at 0x60

    //! Current text (overrides the message)
    wchar_t mText[cTextLengthMax]; // at 0x62
    //! Text to show after the current one fades out
    wchar_t mNextText[cTextLengthMax]; // at 0x162

    //! Current message holder
    RPSysMessage* mpMessage; // at 0x264
    //! Current message group ID
    u32 mMessageGroup; // at 0x268
    //! Current message index
    u32 mMessageIndex; // at 0x26C

    //! Message holder to use after the current text fades out
    RPSysMessage* mpNextMessage; // at 0x270
    //! Message group ID to use after the current text fades out
    u32 mNextMessageGroup; // at 0x274
    //! Message index to use after the current text fades out
    u32 mNextMessageIndex; // at 0x278

    //! Original opacity of the text
    u8 mTextAlpha[EWindowType_Max]; // at 0x27C
    //! Whether to show the A button prompt
    bool mIsUseAButton; // at 0x27E
    //! A button prompt
    RPSportsLytAButton* mpAButton; // at 0x280
};

//! @}

#endif
