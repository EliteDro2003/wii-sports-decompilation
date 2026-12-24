#ifndef RP_SPORTS_BOW_LYT_SCORE_H
#define RP_SPORTS_BOW_LYT_SCORE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief One frame of one player on RPBowLytScore
 */
struct PlayerFrame {
    // total size: 0x40
    RPSysLayout* layout;          // offset 0x0, size 0x4
    nw4r::lyt::Pane* scoreBG;     // offset 0x4, size 0x4
    nw4r::lyt::Pane* rootPane;    // offset 0x8, size 0x4
    //! X of the frame header and Y of the player row, on the card
    f32 rootX;                    // offset 0xC, size 0x4
    f32 rootY;                    // offset 0x10, size 0x4
    // By throw. The panes that a layout does not have are NULL
    RPSysLytTextBox* throwT[3];   // offset 0x14, size 0xC
    RPSysLytTextBox* totalT;      // offset 0x20, size 0x4
    nw4r::lyt::Pane* strikeP[3];  // offset 0x24, size 0xC
    nw4r::lyt::Pane* spareP[3];   // offset 0x30, size 0xC
    u8 alpha;                     // offset 0x3C, size 0x1 (not read)
    u8 pad3D[3];                  // offset 0x3D, size 0x3
};

/**
 * @brief The score card of the standard game
 * @details The full card shows all ten frames, and the small card shows three
 * of them. score_00.brlyt is the card with the rows of the players and the
 * frame headers. Each frame of each player has a layout of its own on top of
 * it: score_01.brlyt, or score_02.brlyt with three throws for the tenth frame.
 *
 * Draw draws the card and DrawOver the frames. RPBowLayoutManager, which owns
 * the card, draws the frames of the full card into a texture and then only
 * draws the texture.
 */
class RPBowLytScore : public RPSportsLayoutBase, public IRPSysHostIOSocket {
public:
    // total size: 0xBD0

    enum EState {
        EState_Closed,
        EState_In,   //!< Playing the in animation
        EState_Wait, //!< Open
        EState_Out,  //!< Playing the out animation
    };

    static const int PLAYER_MAX = 4;
    //! Frames of the full card
    static const int FRAME_MAX = 10;
    //! Frames of the small card
    static const int SMALL_FRAME_NUM = 3;
    //! Index of the tenth frame of the small card. It has other panes than the
    //! tenth frame of the full card, because it is at another place.
    static const int FRAME_SMALL_LAST = 10;
    //! Frames with panes
    static const int FRAME_PANE_NUM = 11;

    virtual ~RPBowLytScore();

    virtual void Configure();                         // at 0x8
    virtual void Init(RPSysLytResAccessor* pAccessor,
                      RPSysMessage* pMessage);        // at 0xC
    virtual void Reset();                             // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg); // at 0x14
    virtual void Draw();                              // at 0x18
    virtual void DrawOver();                          // at 0x1C
    virtual bool IsClosed();                          // at 0x28

    RPSysLayout* mpLayout; // offset 0x10, size 0x4
    // offset 0x14, size 0xB00
    PlayerFrame mFrames[PLAYER_MAX][FRAME_PANE_NUM];

    nw4r::lyt::Pane* mpFrameBGP[FRAME_PANE_NUM]; // offset 0xB14, size 0x2C
    RPSysLytTextBox* mpFrameT[FRAME_PANE_NUM];   // offset 0xB40, size 0x2C
    RPSysLytPicture* mpPlayerBGP[PLAYER_MAX];    // offset 0xB6C, size 0x10

    RPSysMessage* mpMessage;                     // offset 0xB7C, size 0x4
    RPSysKokeshiIcon* mpIcons[PLAYER_MAX];       // offset 0xB80, size 0x10
    nw4r::lyt::Pane* mpPlayerIconP[PLAYER_MAX];  // offset 0xB90, size 0x10

    //! First frame that is shown, from 0
    s32 mFirstFrame;                     // offset 0xBA0, size 0x4
    //! Number of frames that are shown
    s32 mFrameNum;                       // offset 0xBA4, size 0x4
    s32 mPlayerNum;                      // offset 0xBA8, size 0x4

    //! Position of mpScoreRootP (not used after Init)
    nw4r::math::VEC3 mScoreRoot;         // offset 0xBAC, size 0xC
    nw4r::lyt::Pane* mpScoreRootP;       // offset 0xBB8, size 0x4
    nw4r::lyt::Pane* mpRootPane;         // offset 0xBBC, size 0x4

    // The frames of the full card go into the texture higher than they are on
    // the screen, and the texture is drawn lower by the same amount.
    f32 mCaptureFrameY;                  // offset 0xBC0, size 0x4
    f32 mCaptureShiftY;                  // offset 0xBC4, size 0x4
    //! Y at which RPBowLayoutManager draws the texture
    f32 mCaptureY;                       // offset 0xBC8, size 0x4
    s32 mAnimationState;                 // offset 0xBCC, size 0x4 (EState)
};

//! @}

#endif
