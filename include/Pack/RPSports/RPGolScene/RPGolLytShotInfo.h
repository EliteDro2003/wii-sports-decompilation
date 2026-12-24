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
 * @details RPGolLayoutManager owns it. The club and the map exist two times,
 * and the hand of the player decides which pair is visible. The map and the
 * wind arrow are 3D views of their own, which lie over the layout. Draw
 * therefore leaves out the parts that belong on top of them, and DrawFront adds
 * these.
 */
class RPGolLytShotInfo : public RPSportsLayoutBase {
public:
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual bool IsClosed();                          // at 0x28

    void DrawFront();

    nw4r::math::MTX34 GetMapMtx(u8 side);
    nw4r::math::MTX34 GetWindMtx();

private:
    //! Nothing sets EState_OutShot or EState_InShot, so the three shot states
    //! are not in use
    enum EState {
        EState_Closed,
        EState_In,
        EState_Wait,
        EState_OutShot,
        EState_WaitShot,
        EState_InShot,
        EState_Out,
    };

    //! State of the A Button icon
    enum EButtonState {
        EButtonState_Closed,
        EButtonState_In,
        EButtonState_Wait,
        EButtonState_Out,
    };

    //! State of the legend for the height colors of the green. The values are
    //! those of EAnm_InContour and EAnm_OutContour
    enum EContourState {
        EContourState_In = 9,
        EContourState_Out,
    };

    enum EAnm {
        EAnm_In,
        EAnm_Out,
        EAnm_OutShot,
        EAnm_InShot,
        EAnm_ChangeText, //!< Shows the hole and the distance in turn
        EAnm_TextPin,    //!< Shows only the distance
        EAnm_InAButton,
        EAnm_OutAButton,
        EAnm_Wind, //!< Makes the text of the wind pulse
        EAnm_InContour,
        EAnm_OutContour,
        EAnm_Max
    };

    //! Pictures of a ball, with the names of the layout. The values are those
    //! of RPGolLayoutArg::EBall
    enum EBall {
        EBall_Normal, //!< Not played yet
        EBall_Miss,   //!< Used up
        EBall_Off,    //!< No points, or off the green
        EBall_Grade,  //!< Points, or on the green
        EBall_GradeH, //!< Full points, or in the cup
        EBall_Shot,   //!< Next ball, blinks. Same pane as EBall_Normal
        EBall_Max
    };

    //! Club, map and pad on one side of the screen
    struct Side {
        RPSysLytAnmObj* pClubAnm;       // at 0x0, has a frame for each club
        nw4r::lyt::Pane* pClubIcon;     // at 0x4
        nw4r::lyt::Pane* pMapWindow;    // at 0x8
        nw4r::lyt::Pane* pMapFrame;     // at 0xC
        nw4r::lyt::Pane* pClub;         // at 0x10
        RPSysLytTextBox* pClubTexts[2]; // at 0x14
        nw4r::lyt::Pane* pPad;          // at 0x1C, +Control Pad icon
        RPSysLytAnmObj* pPadAnm;        // at 0x20, its frame is the direction
    };

    //! One ball of the shot counter
    struct Ball {
        nw4r::lyt::Pane* pPanes[EBall_Max]; // at 0x0
        RPSysLytAnmObj* pAnms[EBall_Max];   // at 0x18
        int type; // at 0x30, EBall or -1 for none
    };

    static const int SIDE_MAX = 2;
    static const int BALL_MAX = 10;

    RPSysLayout* mpLayout;               // at 0xC
    int mState;                          // at 0x10
    RPSysLytAnmObj* mpAnms[EAnm_Max];    // at 0x14
    Side mSides[SIDE_MAX];               // at 0x40, 0 is left-handed
    Ball mBalls[BALL_MAX];               // at 0x88
    nw4r::lyt::Pane* mpBallsShortPane;   // at 0x290, has five balls
    nw4r::lyt::Pane* mpBallsPane;        // at 0x294, has ten balls
    nw4r::lyt::Pane* mpBallsTotalPane;   // at 0x298
    nw4r::lyt::Pane* mpWindArrowPane;    // at 0x29C, place of the 3D arrow
    nw4r::lyt::Pane* mpWindTextPane;     // at 0x2A0, speed and unit
    nw4r::lyt::Pane* mpWindLabelPane;    // at 0x2A4, the word "Wind"
    bool mIsWindAnm;                     // at 0x2A8
    nw4r::lyt::Pane* mpWindPane;         // at 0x2AC
    bool mIsWindVisible;                 // at 0x2B0
    nw4r::lyt::Pane* mpButtonPane;       // at 0x2B4
    int mButtonState;                    // at 0x2B8
    nw4r::lyt::Pane* mpContourPane;      // at 0x2BC
    int mContourState;                   // at 0x2C0
    nw4r::lyt::Pane* mpTextPanes[2];     // at 0x2C4, hole and distance
    RPSysLytTextBox* mpWindTexts[2];     // at 0x2CC
    RPSysLytTextBox* mpWindUnitTexts[2]; // at 0x2D4
    RPSysLytTextBox* mpTotalText;        // at 0x2DC
    RPSysLytTextBox* mpPinTexts[2];      // at 0x2E0
    RPSysLytTextBox* mpHoleTexts[2];     // at 0x2E8
    RPSysMessage* mpMessage;             // at 0x2F0
    u8 mSide;                            // at 0x2F4
    bool mIsShowInfo;                    // at 0x2F5
    bool mIsMapVisible;                  // at 0x2F6
};

//! @}

#endif
