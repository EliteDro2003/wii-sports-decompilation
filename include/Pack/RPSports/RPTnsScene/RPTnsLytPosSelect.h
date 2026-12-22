#ifndef RP_SPORTS_TNS_LYT_POS_SELECT_H
#define RP_SPORTS_TNS_LYT_POS_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPUtility/RPUtlDirMath.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Position select screen, shown before a Tennis match
 * @details The players point at the characters on the court to choose who
 * controls them, and then press one of the buttons.
 */
class RPTnsLytPosSelect : public RPTnsLytBase {
public:
    //! Number of characters on the court
    static const int PLAYER_MAX = 4;

    /**
     * @brief Things that a cursor can select
     */
    enum EButton {
        EButton_Player0,
        EButton_Player1,
        EButton_Player2,
        EButton_Player3,
        EButton_Game0,
        EButton_Game1,
        EButton_Game2,
        EButton_Back,

        EButton_Max
    };

public:
    RPTnsLytPosSelect();
    virtual ~RPTnsLytPosSelect(); // at 0x8

    virtual void OnLoadResource() override;      // at 0xC
    virtual void OnReset() override;             // at 0x10
    virtual void OnCalculate() override;         // at 0x14
    virtual void OnUpdate() override;            // at 0x18
    virtual void OnDraw() override;              // at 0x1C
    virtual void OnDebugDraw(u32 arg) override;  // at 0x20

    /**
     * @brief Starts showing the layout
     */
    void Show();
    /**
     * @brief Starts hiding the layout
     */
    void Hide();
    /**
     * @brief Starts the out animation of the character names
     */
    void StartNameOut();
    /**
     * @brief Presses a button without a cursor
     */
    void ForcePush(int button);
    /**
     * @brief Starts the effect of choosing a character
     *
     * @param player Character index
     * @param chan Controller channel, or a negative value for the CPU
     * @param isCancel Whether the character was released
     */
    void StartEffect(int player, int chan, BOOL isCancel);

    /**
     * @brief Gets the button that was pressed, or a negative value
     */
    s32 GetPushButton() const {
        return mPushButton;
    }
    /**
     * @brief Gets the pressed button after its animation, or a negative value
     */
    s32 GetEndButton() const {
        return mEndButton;
    }

private:
    enum EPane {
        EPane_Button0,
        EPane_Button1,
        EPane_Button2,
        EPane_Back,
        EPane_Bounding0,
        EPane_Bounding1,
        EPane_Bounding2,
        EPane_BoundingBack,

        EPane_Max
    };

    enum EText {
        EText_Exp,
        EText_Button0,
        EText_Button1,
        EText_Button2,
        EText_Button3,
        EText_Button4,
        EText_Button5,
        EText_Button6,
        EText_Button7,
        EText_Button8,
        EText_Caption,

        EText_Max
    };

    enum {
        EFlag_Show = 1 << 0,     //!< The layout should be visible
        EFlag_Open = 1 << 1,     //!< The in animation has started
        EFlag_Finished = 1 << 2, //!< The in/out animation has finished
        EFlag_Decided = 1 << 3,  //!< A button was pressed
        EFlag_NameWait = 1 << 4, //!< The character names stay on screen
        EFlag_NameShow = 1 << 5, //!< The character names are on screen
    };

    /**
     * @brief Something that a cursor can select
     */
    struct Button {
        enum EState {
            EState_Off,   //!< No cursor points at the button
            EState_Focus, //!< A cursor points at the button
            EState_Push,  //!< The button was pressed

            EState_Max
        };

        enum EResult {
            EResult_None, //!< Nothing happened
            EResult_Push, //!< The push animation has started or is running
            EResult_End,  //!< The push animation has finished
        };

        Button()
            : mpRight(NULL),
              mpLeft(NULL),
              mpUp(NULL),
              mpDown(NULL),
              mPos(RPUtlDirMath::VEC2_ZERO),
              mState(EState_Off),
              mIsForce(FALSE) {}

        int Update(BOOL isHover, BOOL isPush);

        void StartAnm() {
            if (mState == EState_Off) {
                mpAnms[mState]->playFromEnd();
                mpAnms[mState]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
                mpAnms[mState]->setRate(-1.0f);
            } else {
                mpAnms[mState]->play();
                mpAnms[mState]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
                mpAnms[mState]->setRate(1.0f);
            }
        }

        Button* mpRight;                    // at 0x0
        Button* mpLeft;                     // at 0x4
        Button* mpUp;                       // at 0x8
        Button* mpDown;                     // at 0xC
        nw4r::math::VEC2 mPos;              // at 0x10
        s32 mState;                         // at 0x18
        RPSysLytAnmObj* mpAnms[EState_Max]; // at 0x1C
        BOOL mIsForce;                      // at 0x28
    };

    /**
     * @brief Cursor of one controller
     */
    struct Cursor {
        enum EMode {
            EMode_Key,     //!< Moved from button to button with the keys
            EMode_Pointer, //!< Moved with the pointer
        };

        Cursor()
            : mMode(EMode_Pointer),
              mpButton(NULL),
              mChan(0),
              mPos(RPUtlDirMath::VEC2_ZERO),
              mStartPos(RPUtlDirMath::VEC2_ZERO),
              mDrawPos(RPUtlDirMath::VEC2_ZERO),
              mRatio(0.0f),
              mTimer(0),
              mpHover(NULL) {}

        s32 mMode;                  // at 0x0
        Button* mpButton;           // at 0x4
        s32 mChan;                  // at 0x8
        nw4r::math::VEC2 mPos;      // at 0xC
        nw4r::math::VEC2 mStartPos; // at 0x14
        nw4r::math::VEC2 mDrawPos;  // at 0x1C
        f32 mRatio;                 // at 0x24
        s32 mTimer;                 // at 0x28
        Button* mpHover;            // at 0x2C
        BOOL mIsValid;              // at 0x30
    };

    /**
     * @brief Name and skill level above one character
     */
    class Name : public RPTnsLytBase {
    public:
        explicit Name(int player) : mFlags(0) {
            mPlayer = player;
        }
        virtual ~Name(); // at 0x8

        virtual void OnLoadResource() override; // at 0xC
        virtual void OnReset() override;        // at 0x10
        virtual void OnUpdate() override;       // at 0x18
        virtual void OnDraw() override;         // at 0x1C

        void SetPos(const nw4r::math::VEC2& rPos) {
            mPos = rPos;
        }

        void StartOut() {
            if (!(mFlags & EFlag_Out)) {
                mpAnms[EAnm_Out]->setRate(1.0f);
                mpAnms[EAnm_Out]->play();
                mFlags |= EFlag_Out;
            }
        }

        BOOL IsFinishedOut() {
            return !(mFlags & EFlag_Out) ? FALSE
                                         : mpAnms[EAnm_Out]->isFinished();
        }

    private:
        enum EAnm {
            EAnm_IndiOff,
            EAnm_IndiOn,
            EAnm_Out,
            EAnm_IconCpu,
            EAnm_IconPlayer,

            EAnm_Max
        };

        enum EPane {
            EPane_Root,
            EPane_Indi0,
            EPane_Indi1,
            EPane_Indi2,
            EPane_Indi3,
            EPane_Skill,
            EPane_Name1,
            EPane_Name2,
            EPane_IndiRoot,

            EPane_Max
        };

        enum EText {
            EText_Name0,
            EText_Name1,

            EText_Max
        };

        enum {
            EFlag_Out = 1 << 0, //!< The out animation has started
        };

        void BindAnm(EAnm anm, int pane) {
            mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[pane]);
        }

    private:
        s32 mPlayer;                         // at 0x8
        RPSysLayout* mpLayout;               // at 0xC
        RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0x10
        nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x24
        RPSysLytTextBox* mpTexts[EText_Max]; // at 0x48
        nw4r::math::VEC2 mPos;               // at 0x50
        RPSysLytWindow* mpWindow;            // at 0x58
        u32 mFlags;                          // at 0x5C
        wchar_t mSkillStr[128];              // at 0x60
    };

    /**
     * @brief Question mark above a character that nobody controls
     */
    class Question : public RPTnsLytBase {
    public:
        explicit Question(int player) : mPlayer(player) {}
        virtual ~Question(); // at 0x8

        virtual void OnLoadResource() override; // at 0xC
        virtual void OnReset() override;        // at 0x10
        virtual void OnUpdate() override;       // at 0x18
        virtual void OnDraw() override;         // at 0x1C

        void SetPos(const nw4r::math::VEC2& rPos) {
            mPos = rPos;
        }

    private:
        enum EAnm {
            EAnm_Wait,
            EAnm_Out,

            EAnm_Max
        };

        enum EPane {
            EPane_Root,
            EPane_Question,

            EPane_Max
        };

        void BindAnm(EAnm anm) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObjToPane(mpAnms[anm], mpPanes[EPane_Question]);
        }

    private:
        s32 mPlayer;                         // at 0x8
        RPSysLayout* mpLayout;               // at 0xC
        RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0x10
        nw4r::lyt::Pane* mpPanes[EPane_Max]; // at 0x18
        nw4r::math::VEC2 mPos;               // at 0x20
        BOOL mIsShow;                        // at 0x28
    };

private:
    // Not const: MWCC would then load the flags again in OnUpdate
    bool IsLayoutClosed() {
        return !(mFlags & EFlag_Open) && (mFlags & EFlag_Finished);
    }
    bool IsClosed() {
        return IsLayoutClosed() && !(mFlags & EFlag_NameShow);
    }

    /**
     * @brief Creates the animations of one button
     */
    void CreateButtonAnm(int button, RPSysLytResAccessor* pAccessor,
                         const char* pActiveName, const char* pPushName) {
        mButtons[button].mpAnms[Button::EState_Focus] =
            mpLayout->createAnmObj(NULL, pAccessor, pActiveName);
        mButtons[button].mpAnms[Button::EState_Off] =
            mpLayout->createAnmObj(NULL, pAccessor, pActiveName);
        mButtons[button].mpAnms[Button::EState_Push] =
            mpLayout->createAnmObj(NULL, pAccessor, pPushName);
    }


    /**
     * @brief Selects the characters that the cursors point at
     */
    void UpdatePlayers();
    /**
     * @brief Selects the buttons that the cursors point at
     */
    void UpdateButtons();
    /**
     * @brief Moves the cursors
     */
    void UpdateCursors();

private:
    RPSysLayout* mpLayout;                  // at 0x8
    nw4r::lyt::Pane* mpPanes[EPane_Max];    // at 0xC
    RPSysLytTextBox* mpTexts[EText_Max];    // at 0x2C
    u32 mFlags;                             // at 0x58
    Name* mpNames[PLAYER_MAX];              // at 0x5C
    Question* mpQuestions[PLAYER_MAX];      // at 0x6C
    Cursor mCursors[PLAYER_MAX];            // at 0x7C
    s32 mCursorNum;                         // at 0x14C
    Button mButtons[EButton_Max];           // at 0x150
    nw4r::math::VEC2 mPlayerPos[PLAYER_MAX]; // at 0x2B0
    s32 mPushButton;                        // at 0x2D0
    s32 mEndButton;                         // at 0x2D4
};

//! @}

#endif
