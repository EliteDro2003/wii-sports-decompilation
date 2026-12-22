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
 * @brief Sound object with a 3D position
 * @details The destructor of RPBowSoundObject shows this class: its vtable is
 * lbl_803C3E14, and its destructor stops every sound player. The name is a
 * guess.
 */
class RPSndObject3D : public TRPSndObject<4> {
public:
    RPSndObject3D(nw4r::snd::SoundArchivePlayer& rPlayer,
                  nw4r::snd::Sound3DManager& rManager)
        : TRPSndObject<4>(rPlayer, rManager) {}
};

/**
 * @brief The Bowling sound object
 */
class RPBowSoundObject : public RPSndObject3D {
public:
    RPBowSoundObject()
        : RPSndObject3D(RPSndAudioMgr::GetInstance()->getPlayer(),
                        *smCommon3DManager[0]) {
        field_0x84 = 0;
        field_0x88 = 0;
        field_0x8C = 0;
        lbl_804BF9A0 = 0.0f;
        lbl_804BF9A4 = 0;
    }
    virtual ~RPBowSoundObject();

    int field_0x84; // at 0x84
    int field_0x88; // at 0x88
    int field_0x8C; // at 0x8C
};

//! @}

#endif
