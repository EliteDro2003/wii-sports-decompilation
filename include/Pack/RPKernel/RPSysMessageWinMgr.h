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
 * @brief Window with a single message, shown over the scene
 *
 * RPSysSystem creates it. Only Golf uses it: for the help that it offers to an
 * idle player, and for its explanations. RPSysCommonObject resets it for a new
 * scene, updates it after the scene, and draws it.
 *
 * To show a message, call setWindow, setMessage and open. A new message or a
 * request to close is only accepted while the window is open and at rest
 * (isWait), and takes effect after a short delay. The window can have an A
 * button prompt, but does not read the button itself.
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
     *
     * The places are those of the position panes in the layout files.
     */
    enum EPosition {
        EPosition_Top,
        EPosition_Middle,
        EPosition_Bottom,

        EPosition_Max
    };

public:
    void setWindow(EWindowType type, EPosition position);
    bool setMessage(RPSysMessage* pMessage, u32 group, u32 idx);

    bool open(bool useAButton, u16 displayFrame);
    bool close();

    void createMessageWindow();
    void reset();
    void update();
    void draw();

    // NOTE: The two accessors have no symbols. Names are guesses.
    /**
     * @brief Tests whether the window is visible
     */
    bool isActive() const {
        return mFlags.onBit(cFlag_Active);
    }
    /**
     * @brief Tests whether the window is open and at rest, so that it accepts
     * a new message or a request to close
     */
    bool isWait() const {
        return mFlags.onBit(cFlag_Wait);
    }

private:
    /**
     * @brief State flags (bit indices)
     */
    enum {
        cFlag_Active,      //!< Window is visible
        cFlag_In,          //!< Window is opening
        cFlag_Out,         //!< Window is closing
        cFlag_Wait,        //!< Window is open and at rest
        cFlag_TextFadeIn,  //!< New message is appearing
        cFlag_TextFadeOut, //!< Old message is disappearing
        cFlag_ChangeWait,  //!< Delay before the message changes
        cFlag_CloseWait,   //!< Delay before the window closes
    };

    /**
     * @brief Window animation
     */
    enum EWindowAnm {
        EWindowAnm_In,  //!< Window opens
        EWindowAnm_Out, //!< Window closes

        EWindowAnm_Max
    };

    //! Size of the texts, with the terminator
    static const int cTextLengthMax = 128;
    //! Duration of the text fade, in frames
    static const int cTextFadeFrame = 10;
    //! Delay before a message changes or the window closes, in frames
    static const int cRequestWaitFrame = 10;

private:
    /**
     * @brief Makes the next message the current one and starts to fade it in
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
    //! Panes that mark the window positions
    nw4r::lyt::Pane* mpPositionPane[EWindowType_Max][EPosition_Max]; // at 0x2C
    //! Message textboxes
    RPSysLytTextBox* mpTextBox[EWindowType_Max]; // at 0x44

    //! State flags
    EGG::TBitFlag<u32> mFlags; // at 0x4C
    //! Window type
    EWindowType mWindowType; // at 0x50
    //! Window position
    EPosition mPosition; // at 0x54

    //! How long the window stays open, in frames (0: until close is called)
    u16 mDisplayFrame; // at 0x58
    //! Frames that the window has been open and at rest. Only counts when the
    //! window closes by itself.
    u16 mDisplayTimer; // at 0x5A
    //! Set to 120 by reset and not read
    u16 UNK_0x5C; // at 0x5C
    //! Frames since the request to change the message or to close
    u16 mRequestTimer; // at 0x5E
    //! Frames since the text fade began
    u16 mTextFadeTimer; // at 0x60

    //! Text to show when there is no message. Nothing sets it.
    wchar_t mText[cTextLengthMax]; // at 0x62
    //! Next value of mText. Nothing sets it.
    wchar_t mNextText[cTextLengthMax]; // at 0x162

    //! Message file of the current message (NULL: no message)
    RPSysMessage* mpMessage; // at 0x264
    //! Current message group ID
    u32 mMessageGroup; // at 0x268
    //! Current message index
    u32 mMessageIndex; // at 0x26C

    //! Message file of the next message
    RPSysMessage* mpNextMessage; // at 0x270
    //! Next message group ID
    u32 mNextMessageGroup; // at 0x274
    //! Next message index
    u32 mNextMessageIndex; // at 0x278

    //! Alpha of the text in the layout file
    u8 mTextAlpha[EWindowType_Max]; // at 0x27C
    //! Whether to show the A button prompt
    bool mIsUseAButton; // at 0x27E
    //! A button prompt
    RPSportsLytAButton* mpAButton; // at 0x280
};

//! @}

#endif
