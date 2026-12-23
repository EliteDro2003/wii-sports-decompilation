#ifndef RP_SPORTS_BOX_LAYOUT_ARG_H
#define RP_SPORTS_BOX_LAYOUT_ARG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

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

    int layout;       // at 0x0, see ELayout
    u8 command;       // at 0x4, meaning depends on the layout
    int unk8;         // at 0x8
    f32 unkC[2];      // at 0xC
    int unk14[2];     // at 0x14
    int unk1C;        // at 0x1C
    int unk20;        // at 0x20
    f32 unk24;        // at 0x24
    int unk28;        // at 0x28
    int unk2C;        // at 0x2C
    int unk30;        // at 0x30
    int unk34;        // at 0x34
    int unk38[2];     // at 0x38
    int unk40;        // at 0x40
    int unk44;        // at 0x44
};

//! @}

#endif
