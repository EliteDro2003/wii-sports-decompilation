#ifndef RP_SPORTS_BOX_LAYOUT_ARG_H
#define RP_SPORTS_BOX_LAYOUT_ARG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

// Forward declarations
class RPSysKokeshiIcon;

/**
 * @brief Command for RPBoxLayoutManager
 */
struct RPBoxLayoutArg {
    /**
     * @brief Layout that receives the command
     */
    enum ELayout {
        ELayout_None,
        ELayout_Gauge,
        ELayout_Judge,
        ELayout_FTest,
        ELayout_Explain,
    };

    RPBoxLayoutArg();
    // Needed for the way that copies are made
    ~RPBoxLayoutArg() {}

    int layout;                 // at 0x0, see ELayout
    u8 command;                 // at 0x4, meaning depends on the layout
    int frame;                  // at 0x8, delay in frames (Explain)
    f32 unkC[2];                // at 0xC
    int results[3];             // at 0x14, winner of each round (Judge)
    int round;                  // at 0x20
    f32 scale;                  // at 0x24 (FTest)
    int score;                  // at 0x28 (FTest)
    int unk2C;                  // at 0x2C
    // An array here changes the way that copies are made
    RPSysKokeshiIcon* icon0;    // at 0x30
    RPSysKokeshiIcon* icon1;    // at 0x34
    const wchar_t* names[2];    // at 0x38
    int unk40;                  // at 0x40
    int unk44;                  // at 0x44, 2 for one player (guess)
};

//! @}

#endif
