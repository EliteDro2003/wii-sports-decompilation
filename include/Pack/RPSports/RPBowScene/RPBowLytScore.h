#ifndef RP_SPORTS_BOW_LYT_SCORE_H
#define RP_SPORTS_BOW_LYT_SCORE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLytBase.h>

//! @addtogroup rp_bow
//! @{

struct PlayerFrame {
    // total size: 0x40
    RPSysLayout* layout;            // offset 0x0, size 0x4
    nw4r::lyt::Pane* scoreBG;       // offset 0x4, size 0x4
    nw4r::lyt::Pane* rootPane;      // offset 0x8, size 0x4
    f32 rootX;                      // offset 0xC, size 0x4
    f32 rootY;                      // offset 0x10, size 0x4
    RPSysLytTextBox* throwT[3];     // offset 0x14, size 0xC
    RPSysLytTextBox* totalT;        // offset 0x20, size 0x4
    nw4r::lyt::Pane* strikeP[3];    // offset 0x24, size 0xC
    nw4r::lyt::Pane* spareP[3];     // offset 0x30, size 0xC
    u8 alpha;                       // offset 0x3C, size 0x1
    u8 pad3D[3];                    // offset 0x3D, size 0x3
};

/**
 * @brief Score card layout (score_00 to score_02)
 */
class RPBowLytScore : public RPSportsLayoutBase, public IRPSysHostIOSocket {
public:
    // total size: 0xBD0
    virtual ~RPBowLytScore();

    virtual void Configure(); // at 0x8: creates the player icons
    virtual void Init(RPSysLytResAccessor* pAccessor, RPSysMessage* pMessage); // at 0xC
    virtual void Reset();                              // at 0x10
    virtual void Calc(const RPSportsLayoutArg* pArg);  // at 0x14
    virtual void Draw();                               // at 0x18
    virtual void DrawOver();                            // at 0x1C: draws the frames
    virtual bool IsClosed();                           // at 0x28

    RPSysLayout* mpLayout;               // offset 0x10, size 0x4
    PlayerFrame mFrames[4][11];          // offset 0x14, size 0xB00

    nw4r::lyt::Pane* mpFrameBGP[11];     // offset 0xB14, size 0x2C
    RPSysLytTextBox* mpFrameT[11];       // offset 0xB40, size 0x2C
    RPSysLytPicture* mpPlayerBGP[4];     // offset 0xB6C, size 0x10

    RPSysMessage* mpMessage;             // offset 0xB7C, size 0x4
    RPSysKokeshiIcon* mpIcons[4];        // offset 0xB80, size 0x10
    nw4r::lyt::Pane* mpPlayerIconP[4];   // offset 0xB90, size 0x10

    s32 unkBA0;                          // offset 0xBA0, size 0x4
    s32 unkBA4;                          // offset 0xBA4, size 0x4
    s32 unkBA8;                          // offset 0xBA8, size 0x4

    nw4r::math::VEC3 mScoreRoot;         // offset 0xBAC, size 0xC

    nw4r::lyt::Pane* mpScoreRootP;       // offset 0xBB8, size 0x4
    nw4r::lyt::Pane* mpRootPane;         // offset 0xBBC, size 0x4

    f32 unkBC0;                          // offset 0xBC0, size 0x4
    f32 unkBC4;                          // offset 0xBC4, size 0x4

    f32 mDepth;                          // offset 0xBC8, size 0x4: depth of the captured screen quad
    s32 unkBCC;                          // offset 0xBCC, size 0x4
};

//! @}

#endif
