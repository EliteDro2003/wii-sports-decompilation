#ifndef RP_SPORTS_BOW_SOUND_OBJECT_H
#define RP_SPORTS_BOW_SOUND_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>
#include <Pack/RPAudio/RPSndStopObject.h>
#include <Pack/RPAudio/RPSndUtility.h>

//! @addtogroup rp_bow
//! @{

extern "C" f32 lbl_804BF9A0;
extern "C" u8 lbl_804BF9A4;

/**
 * @brief The Bowling sound object
 */
class RPBowSoundObject : public RPSndStopObject {
public:
    RPBowSoundObject() {
        field_0x84 = 0;
        field_0x88 = 0;
        field_0x8C = 0;
        lbl_804BF9A0 = 0.0f;
        lbl_804BF9A4 = 0;
    }

    int field_0x84; // at 0x84
    int field_0x88; // at 0x88
    int field_0x8C; // at 0x8C
};

//! @}

#endif
