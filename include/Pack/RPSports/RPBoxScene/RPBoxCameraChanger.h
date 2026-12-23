#ifndef RP_SPORTS_BOX_CAMERA_CHANGER_H
#define RP_SPORTS_BOX_CAMERA_CHANGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_3.h>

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
 */
class RPBoxCameraChanger {
public:
    /**
     * @brief Which views are drawn
     */
    enum ESplit {
        ESplit_Capture, //!< Only the first capture
        ESplit_None,    //!< Only the layouts
        ESplit_Manager, //!< Two halves, with cameras of RPBoxCameraManager
        ESplit_Whole,   //!< One view
        ESplit_Half,    //!< Two halves
        ESplit_5,       //!< One view, does not differ from ESplit_Whole here
    };

    /**
     * @brief What the cameras show
     */
    enum EState {
        EState_Normal,
        EState_1,
        EState_2,
        EState_3,
        EState_4,
        EState_5,
        EState_6,
        EState_7,
        EState_Result,
        EState_9,
        EState_10,
        EState_Replay,
        EState_12,
        EState_13,
    };

    //! Views that can change between two cameras
    static const int VIEW_MAX = 2;

private:
    /**
     * @brief View that changes from one camera to another
     */
    struct View {
        f32 ratio;              // at 0x0
        RPGrpCamera* pCamera;   // at 0x4, camera that is attached to the view
        RPGrpScreen* pScreen;   // at 0x8
        RPBoxCameraBase* pFrom; // at 0xC
        RPBoxCameraBase* pTo;   // at 0x10
    };

private:
    ESplit mSplit;                   // at 0x0
    RPBoxStateMgr<EState> mStateMgr; // at 0x4
    RP_DEBUG_STUB_3 mPhase;          // at 0x24
    f32 mTime;                       // at 0x38
    View mViews[VIEW_MAX];           // at 0x3C
    int unk64;                       // at 0x64
    GXColor mColor;                  // at 0x68
    bool mIsBusy;                    // at 0x6C
    u16 mIntroFrame;                 // at 0x6E

public:
    RPBoxCameraChanger();

    void Reset();
    void Calc();
    /**
     * @brief Updates the cameras after everything else has moved
     */
    void CalcCamera();
    void UserDraw();

    void SetState(EState state);

    EState GetState() const {
        return mStateMgr.GetState();
    }
    ESplit GetSplit() const {
        return mSplit;
    }
    // NOTE: Name is a guess (RPBoxMain).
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
