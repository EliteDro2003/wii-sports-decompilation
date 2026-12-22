#ifndef RP_SPORTS_COMMON_PLAYER_NUM_SELECT_MGR_H
#define RP_SPORTS_COMMON_PLAYER_NUM_SELECT_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMgrStateMachine.h>

#include <egg/math.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsLytABPress;
class RPSportsLytMenuFrame;
class RPSportsLytPlayAdvice;
class RPSportsLytPlayerNumSelect;
class RPSysAvatar;
class RPSysMessage;
class RPUtlLytFrameCursor;
namespace nw4r {
namespace lyt {
class Pane;
}
} // namespace nw4r

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Confirms the chosen players on the player select screen
 * @details Runs the player list with its two buttons, then the play advice and
 * the A and B Button check.
 */
class RPSportsPlayerNumSelectMgr : public IRPSysHostIOSocket {
public:
    static const int PLAYER_MAX = 4;

    enum EResult {
        EResult_None = -1,
        EResult_Decide,   //!< Players were confirmed
        EResult_Cancel,   //!< Player selection starts over
        EResult_MenuBack, //!< Back button of the menu frame was pushed
    };

    /**
     * @brief Start arguments
     */
    struct Arg {
        int num;                          // at 0x0
        RPSysAvatar* pAvatars[PLAYER_MAX]; // at 0x4
        s32 controllers[PLAYER_MAX];      // at 0x14
        s32 advice;                       // at 0x24
        bool isABPress;                   // at 0x28

        Arg();
    };

public:
    /**
     * @brief Creates the instance
     *
     * @param mode Player select mode
     */
    static void CreateInstance(int mode);

    /**
     * @brief Destroys the instance
     */
    static void DestroyInstance();

    /**
     * @brief Accesses the instance
     */
    static RPSportsPlayerNumSelectMgr* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Loads the layouts
     */
    void Load();

    /**
     * @brief Hides everything
     *
     * @param pMenuFrame Menu frame that owns the back button
     */
    void Reset(RPSportsLytMenuFrame* pMenuFrame);

    /**
     * @brief Updates the state and the layouts
     */
    void Calc();

    /**
     * @brief Draws the player list
     */
    void Draw();

    /**
     * @brief Draws the frame cursor
     */
    void DrawCursor();

    /**
     * @brief Draws the play advice and the A and B Button check
     */
    void DrawFront();

    /**
     * @brief Starts the selection
     *
     * @param rArg Start arguments
     */
    void Start(const Arg& rArg);

    /**
     * @brief Gets the pane that marks where a player's Mii is drawn
     *
     * @param player Player index
     */
    nw4r::lyt::Pane* Get3DPane(int player);

    /**
     * @brief Tests whether the selection is over or the layout is disappearing
     */
    bool IsDecide() const {
        return mpStateMachine->IsState(EState_Out) || IsEnd();
    }

    /**
     * @brief Tests whether the selection is over
     */
    bool IsEnd() const {
        return mpStateMachine->IsState(EState_End);
    }

    /**
     * @brief Gets the result of the selection
     */
    int GetResult() const {
        return mResult;
    }

    /**
     * @brief Gets the player select mode
     */
    int GetMode() const {
        return mMode;
    }

    /**
     * @brief Gets the start arguments
     */
    Arg& GetArg() {
        return mArg;
    }

    /**
     * @brief Gets the common messages
     */
    RPSysMessage* GetMessage() const {
        return mpMessage;
    }

private:
    enum EState {
        EState_Hidden,
        EState_In,      //!< Player list is appearing
        EState_Select,  //!< Accepting input
        EState_Decide,  //!< Button is pushed
        EState_Back,    //!< Back button of the menu frame is pushed
        EState_Advice,  //!< Play advice is shown
        EState_ABPress, //!< A and B Button check is shown
        EState_Out,     //!< Player list is disappearing
        EState_End,

        EState_Max
    };

private:
    RPSportsPlayerNumSelectMgr(int mode);
    virtual ~RPSportsPlayerNumSelectMgr(); // at 0x8

    void EnterIn();
    void CalcIn();
    void EnterSelect();
    void CalcSelect();
    void EnterDecide();
    void CalcDecide();
    void EnterBack();
    void CalcBack();
    void EnterAdvice();
    void CalcAdvice();
    void EnterABPress();
    void CalcABPress();
    void EnterOut();
    void CalcOut();
    void EnterEnd();

private:
    static RPSportsPlayerNumSelectMgr* spInstance;

    int mMode;                                                        // at 0x4
    Arg mArg;                                                         // at 0x8
    RPSportsMgrStateMachine<RPSportsPlayerNumSelectMgr>* mpStateMachine; // at 0x34
    int mResult;                                                      // at 0x38
    int mButton;                                                      // at 0x3C
    int mPrevButton;                                                  // at 0x40
    int unk44;                                                        // at 0x44
    int mPointedButton;                                               // at 0x48
    int mPrevPointedButton;                                           // at 0x4C
    bool mIsCursor;                                                   // at 0x50
    EGG::Vector2f mCursorPos;                                         // at 0x54
    bool mIsBackPointed;                                              // at 0x5C
    RPSportsLytPlayerNumSelect* mpLayout;                             // at 0x60
    RPSportsLytPlayAdvice* mpPlayAdvice;                              // at 0x64
    RPSportsLytMenuFrame* mpMenuFrame;                                // at 0x68
    RPUtlLytFrameCursor* mpFrameCursor;                               // at 0x6C
    RPSportsLytABPress* mpABPress;                                    // at 0x70
    RPSysMessage* mpMessage;                                          // at 0x74
};

//! @}

#endif
