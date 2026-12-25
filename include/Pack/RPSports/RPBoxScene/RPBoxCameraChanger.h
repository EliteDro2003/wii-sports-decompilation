#ifndef RP_SPORTS_BOX_CAMERA_CHANGER_H
#define RP_SPORTS_BOX_CAMERA_CHANGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RPUtlDohStateMgr.h>

#include <revolution/GX.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxCameraBase;
class RPGrpCamera;
class RPGrpScreen;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Chooses the views to draw and the cameras that they show
 * @details RPBoxScene owns it. RPBoxMain sets a state for each part of a match.
 * The state picks one view or two halves, and starts a scene of a camera of
 * RPBoxCameraManager. In EState_Normal nothing changes any more. In a fight
 * each view shows the camera behind its boxer.
 */
class RPBoxCameraChanger {
public:
    /**
     * @brief Which views are drawn
     */
    enum ESplit {
        ESplit_Capture,  //!< Layouts, and the textures of the spectators
        ESplit_None,     //!< Only the layouts
        ESplit_Manager,  //!< Halves of RPSportsWipeText3D, with mpSplits
        ESplit_Whole,    //!< One view
        ESplit_Half,     //!< Two halves, for two players
        ESplit_Training, //!< One view, does not turn EView_HallScreen on
    };

    /**
     * @brief What the cameras show
     */
    enum EState {
        EState_Normal,        //!< Keeps the views as they are
        EState_Intro,         //!< The boxers against each other
        EState_RoundStart,    //!< The boxers walk in
        EState_3,             //!< Same as EState_RoundStart, never set
        EState_Ready,         //!< Cameras behind the boxers
        EState_5,             //!< Empty, never set
        EState_6,             //!< Empty, never set
        EState_Judge,         //!< The judges decide
        EState_Result,        //!< A win, a defeat or a draw
        EState_Winner,        //!< After the text of the result
        EState_ResultScreen,  //!< Behind the result screens, does not end
        EState_Replay,        //!< Each replay after a knockout
        EState_TrainingIntro, //!< The player before a training
        EState_Training,      //!< Camera behind the player
    };

    //! Views that can change between two cameras
    static const int VIEW_MAX = 2;

private:
    /**
     * @brief View that can blend between two cameras
     * @details The ratio is always 0 or 1 in this game, so it cuts instead.
     */
    struct View {
        f32 ratio;              // at 0x0, 0 shows pFrom, 1 shows pTo
        RPGrpCamera* pCamera;   // at 0x4, camera that is attached to the view
        RPGrpScreen* pScreen;   // at 0x8
        RPBoxCameraBase* pFrom; // at 0xC, camera behind the boxer
        RPBoxCameraBase* pTo;   // at 0x10, camera of a scene, only in view 0
    };

private:
    ESplit mSplit;                   // at 0x0
    RPBoxStateMgr<EState> mStateMgr; // at 0x4
    RPUtlDohStateMgr mPhase;         // at 0x24, never read
    f32 mTime;                       // at 0x38, 0 in the first frame of a state
    View mViews[VIEW_MAX];           // at 0x3C, whole view or left, right
    int unk64;                       // at 0x64, never read
    GXColor mColor;                  // at 0x68, never read
    bool mIsDone;                    // at 0x6C, the state has ended, never read
    u16 mExplainFrame;               // at 0x6E, moves the picture, see Calc

public:
    RPBoxCameraChanger();

    void Reset();
    void Calc();
    void CalcCamera();
    void UserDraw();

    void SetState(EState state);

    EState GetState() const {
        return mStateMgr.GetState();
    }
    ESplit GetSplit() const {
        return mSplit;
    }
    /**
     * @brief Tests whether the last state has ended, or ends in the next Calc
     */
    BOOL IsNormal() const {
        return mStateMgr.GetNextState() == EState_Normal ||
               mStateMgr.GetState() == EState_Normal;
    }

private:
    void SetSplit(ESplit split);
    void CalcResult();
    void CalcView(int view);
};

//! @}

#endif
