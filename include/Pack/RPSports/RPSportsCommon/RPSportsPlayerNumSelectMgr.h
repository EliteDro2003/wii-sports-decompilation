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
 * @details RPSysPlayerSelectScene creates the only instance and starts it when
 * every player has a Mii. The manager shows the list of the players with the
 * buttons "Change" and "OK". The player moves with the pointer or with the
 * +Control Pad. The last one used counts (mIsCursor).
 *
 * After "OK" come the play advice and the A and B Button check, if Arg asks for
 * them. After "Change" or the back button the list disappears. Both ways lead
 * to EState_End, and GetResult tells what was chosen.
 */
class RPSportsPlayerNumSelectMgr : public IRPSysHostIOSocket {
public:
    static const int PLAYER_MAX = 4;

    /**
     * @brief Result of the selection
     */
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
        int num;                           // at 0x0, number of players
        RPSysAvatar* pAvatars[PLAYER_MAX]; // at 0x4, Mii of each player
        s32 controllers[PLAYER_MAX];       // at 0x14, remote of each player
        s32 advice;     // at 0x24, RPSportsLytPlayAdvice::EAdvice or -1 (none)
        bool isABPress; // at 0x28, allows the A and B Button check

        Arg();
    };

public:
    static void CreateInstance(int mode);
    static void DestroyInstance();

    /**
     * @brief Accesses the instance
     */
    static RPSportsPlayerNumSelectMgr* GetInstance() {
        return spInstance;
    }

    void Load();
    void Reset(RPSportsLytMenuFrame* pMenuFrame);
    void Calc();
    void Draw();
    void DrawCursor();
    void DrawFront();
    void Start(const Arg& rArg);
    nw4r::lyt::Pane* Get3DPane(int player);

    /**
     * @brief Tests whether the selection is over or the list is disappearing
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
     * @brief Gets the current pack (RPSysSceneCreator::EPackID)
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
    /**
     * @brief State of the manager
     */
    enum EState {
        EState_Hidden,  //!< Nothing is shown
        EState_In,      //!< Player list is appearing
        EState_Select,  //!< Accepting input
        EState_Decide,  //!< Button is pushed
        EState_Back,    //!< Back button of the menu frame is pushed
        EState_Advice,  //!< Play advice is shown
        EState_ABPress, //!< A and B Button check is shown
        EState_Out,     //!< Player list is disappearing
        EState_End,     //!< Selection is over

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

    int mMode; // at 0x4, current pack (RPSysSceneCreator::EPackID)
    Arg mArg;  // at 0x8
    //! States (EState)
    RPSportsMgrStateMachine<RPSportsPlayerNumSelectMgr>*
        mpStateMachine; // at 0x34
    int mResult;        // at 0x38, EResult

    // Buttons are RPSportsLytPlayerNumSelect::EButton
    int mButton;              // at 0x3C, highlighted button
    int mPrevButton;          // at 0x40, last button that was not EButton_None
    int unk44;                // at 0x44, not used
    int mPointedButton;       // at 0x48, button under the pointer
    int mPrevPointedButton;   // at 0x4C, the same in the last frame
    bool mIsCursor;           // at 0x50, whether the +Control Pad selects
    EGG::Vector2f mCursorPos; // at 0x54, position of the pointer
    //! Whether the pointer was on the back button in the last frame
    bool mIsBackPointed; // at 0x5C

    RPSportsLytPlayerNumSelect* mpLayout; // at 0x60
    RPSportsLytPlayAdvice* mpPlayAdvice;  // at 0x64
    RPSportsLytMenuFrame* mpMenuFrame;    // at 0x68, owned by the scene
    RPUtlLytFrameCursor* mpFrameCursor;   // at 0x6C
    RPSportsLytABPress* mpABPress;        // at 0x70, only in the Sports Pack
    RPSysMessage* mpMessage;              // at 0x74, common messages
};

//! @}

#endif
