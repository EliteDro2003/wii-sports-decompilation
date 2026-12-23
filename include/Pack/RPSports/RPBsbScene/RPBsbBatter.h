#ifndef RP_SPORTS_BSB_BATTER_H
#define RP_SPORTS_BSB_BATTER_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbPitcher;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Bat of a batter
 */
class RPBsbBat {
public:
    void SetVisible(bool visible);
};

/**
 * @brief Batter
 */
class RPBsbBatter : public RPBsbAvatar, public IRPGrpModelCallback {
public:
    RPBsbBatter();
    virtual ~RPBsbBatter(); // at 0x8

    /**
     * @brief Moves the batter for a part of a frame
     *
     * @param time Time since the start of the frame
     */
    /**
     * @brief Waits outside of the box
     */
    void StartStandby();

    void CalcSwing(bool unk, f32 step, f32 time);

    // TODO: The overrides, states and members are not known yet.

public:
    char UNK_0x15C[0x278 - 0x15C];
    f32 mSwingTiming;       // at 0x278
    char UNK_0x27C[0x280 - 0x27C];
    bool mIsSwing;          // at 0x280
    bool unk281;            // at 0x281
    bool unk282;            // at 0x282
    bool unk283;            // at 0x283
    bool unk284;            // at 0x284
    bool unk285;            // at 0x285
    bool unk286;            // at 0x286
    char UNK_0x287[0x28C - 0x287];
    f32 unk28C;             // at 0x28C
    f32 unk290;             // at 0x290
    f32 unk294;             // at 0x294
    f32 unk298;             // at 0x298
    f32 unk29C;             // at 0x29C
    char UNK_0x2A0[0x2A8 - 0x2A0];
    RPBsbBat* mpBat;        // at 0x2A8
    char UNK_0x2AC[0x2B4 - 0x2AC];
    RPBsbPitcher* mpPitcher; // at 0x2B4
    char UNK_0x2B8[0x4DC - 0x2B8];
    int unk4DC;             // at 0x4DC
    char UNK_0x4E0[0x4F0 - 0x4E0];
};

//! @}

#endif
