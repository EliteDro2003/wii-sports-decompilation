#ifndef RP_SPORTS_BOW_SOUND_OBJECT_H
#define RP_SPORTS_BOW_SOUND_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>

//! @addtogroup rp_bow
//! @{

extern "C" f32 lbl_804BF9A0;
extern "C" u8 lbl_804BF9A4;

/**
 * @brief The Bowling sound object
 *
 * NOTE: RPBowSequenceStandard.cpp still has its own copy of this class.
 */
class RPBowSoundObject : public TRPSndObject<4> {
public:
    RPBowSoundObject()
        : TRPSndObject<4>(RPSndAudioMgr::GetInstance()->getPlayer(),
                          *smCommon3DManager[0]) {
        field_0x84 = 0;
        field_0x88 = 0;
        field_0x8C = 0;
        lbl_804BF9A0 = 0.0f;
        lbl_804BF9A4 = 0;
    }
    virtual ~RPBowSoundObject();

private:
    int field_0x84; // at 0x84
    int field_0x88; // at 0x88
    int field_0x8C; // at 0x8C
};

//! @}

#endif
