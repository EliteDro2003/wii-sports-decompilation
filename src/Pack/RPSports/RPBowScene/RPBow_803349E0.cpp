#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the relocation helper is decompiled. The large functions
// fn_803349E0, fn_80334EFC, fn_8033554C, fn_803358B4 and fn_80335DB0
// are left.

// A resource header whose first four words are offsets from its start
struct RPBowResHeader {
    u32 offset0;  // at 0x0
    u32 offset1;  // at 0x4
    u32 offset2;  // at 0x8
    u32 offset3;  // at 0xC
    f32 value10;  // at 0x10
    struct {
        u32 a, b;
    } pair14;     // at 0x14
    u32 word1C;   // at 0x1C
    u32 word20;   // at 0x20
    u32 word24;   // at 0x24
    u32 word28;   // at 0x28
    u32 word2C;   // at 0x2C
    u32 word30;   // at 0x30
    u32 word34;   // at 0x34
    f32 value38;  // at 0x38
};

// A resource and its resolved header
struct RPBowResHolder {
    RPBowResHeader* pHeader; // at 0x0
    RPBowResHeader header;   // at 0x4
};

extern "C" {

/**
 * @brief Copies a resource header once and turns its offsets into pointers
 */
void fn_80335CE4(RPBowResHolder* pHolder, RPBowResHeader* pSrc) {
    if (pSrc == NULL) {
        return;
    }

    if (pHolder->pHeader != NULL) {
        return;
    }

    RPBowResHeader* pDst = &pHolder->header;
    pHolder->pHeader = pSrc;
    *pDst = *pSrc;
    pHolder->pHeader = pDst;

    pHolder->header.offset0 = reinterpret_cast<u32>(pSrc) + pSrc->offset0;
    pHolder->header.offset1 = reinterpret_cast<u32>(pSrc) + pSrc->offset1;
    pHolder->header.offset2 = reinterpret_cast<u32>(pSrc) + pSrc->offset2;
    pHolder->header.offset3 = reinterpret_cast<u32>(pSrc) + pSrc->offset3;
}

} // extern "C"
