#ifndef RP_SPORTS_GOL_LYT_SHOT_INFO_H
#define RP_SPORTS_GOL_LYT_SHOT_INFO_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Club, map, wind, balls and distance during a shot (golf_00.brlyt)
 */
class RPGolLytShotInfo : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    /**
     * @brief Draws the parts that lie over the map and the wind arrow
     */
    void DrawFront();

    /**
     * @brief Gets the matrix of the map window
     *
     * @param side Side of the screen (0 or 1)
     */
    nw4r::math::MTX34 GetMapMtx(u8 side);
    /**
     * @brief Gets the matrix of the pane that holds the wind arrow
     */
    nw4r::math::MTX34 GetWindMtx();

private:
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_OutShot,
        EState_WaitShot,
        EState_InShot,
        EState_Out,
    };

    enum EButtonState {
        EButtonState_Closed,
        EButtonState_In,
        EButtonState_Wait,
        EButtonState_Out,
    };

    enum EContourState {
        EContourState_In = 9,
        EContourState_Out,
    };

    enum EAnm {
        EAnm_In,
        EAnm_Out,
        EAnm_OutShot,
        EAnm_InShot,
        EAnm_ChangeText,
        EAnm_TextPin,
        EAnm_InAButton,
        EAnm_OutAButton,
        EAnm_Wind,
        EAnm_InContour,
        EAnm_OutContour,
        EAnm_Max
    };

    enum EBall {
        EBall_Normal,
        EBall_Miss,
        EBall_Off,
        EBall_Grade,
        EBall_GradeH,
        EBall_Shot, //!< Same pane as EBall_Normal
        EBall_Max
    };

    //! Club, map and pad on one side of the screen
    struct Side {
        RPSysLytAnmObj* pClubAnm;     // at 0x0
        nw4r::lyt::Pane* pClubIcon;   // at 0x4
        nw4r::lyt::Pane* pMapWindow;  // at 0x8
        nw4r::lyt::Pane* pMapFrame;   // at 0xC
        nw4r::lyt::Pane* pClub;       // at 0x10
        RPSysLytTextBox* pClubTexts[2]; // at 0x14
        nw4r::lyt::Pane* pPad;        // at 0x1C
        RPSysLytAnmObj* pPadAnm;      // at 0x20
    };

    //! One ball of the shot counter
    struct Ball {
        nw4r::lyt::Pane* pPanes[EBall_Max]; // at 0x0
        RPSysLytAnmObj* pAnms[EBall_Max];   // at 0x18
        int type;                           // at 0x30, or -1
    };

    static const int SIDE_MAX = 2;
    static const int BALL_MAX = 10;

    RPSysLayout* mpLayout;               // at 0xC
    int mState;                          // at 0x10
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0x14
    Side mSides[SIDE_MAX];               // at 0x40
    Ball mBalls[BALL_MAX];               // at 0x88
    nw4r::lyt::Pane* mpBallsShortPane;   // at 0x290
    nw4r::lyt::Pane* mpBallsPane;        // at 0x294
    nw4r::lyt::Pane* mpBallsTotalPane;   // at 0x298
    nw4r::lyt::Pane* mpWindArrowPane;    // at 0x29C
    nw4r::lyt::Pane* mpWindTextPane;     // at 0x2A0
    nw4r::lyt::Pane* mpWindUnitPane;     // at 0x2A4
    bool mIsWindAnm;                     // at 0x2A8
    nw4r::lyt::Pane* mpWindPane;         // at 0x2AC
    bool mIsWindVisible;                 // at 0x2B0
    nw4r::lyt::Pane* mpButtonPane;       // at 0x2B4
    int mButtonState;                    // at 0x2B8
    nw4r::lyt::Pane* mpContourPane;      // at 0x2BC
    int mContourState;                   // at 0x2C0
    nw4r::lyt::Pane* mpTextPanes[2];     // at 0x2C4
    RPSysLytTextBox* mpWindTexts[2];     // at 0x2CC
    RPSysLytTextBox* mpWindUnitTexts[2]; // at 0x2D4
    RPSysLytTextBox* mpTotalText;        // at 0x2DC
    RPSysLytTextBox* mpPinTexts[2];      // at 0x2E0
    RPSysLytTextBox* mpHoleTexts[2];     // at 0x2E8
    RPSysMessage* mpMessage;             // at 0x2F0
    u8 mSide;                            // at 0x2F4
    bool mIsShowMap;                     // at 0x2F5
    bool mIsMapVisible;                  // at 0x2F6
};

//! @}

#endif
