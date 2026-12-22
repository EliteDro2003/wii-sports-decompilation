#ifndef RP_AUDIO_SND_STOP_OBJECT_H
#define RP_AUDIO_SND_STOP_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>
#include <Pack/RPAudio/RPSndUtility.h>

//! @addtogroup rp_audio
//! @{

/**
 * @brief Sound object that stops every sound when it is destroyed. Several
 * sports use it as a base class.
 *
 * NOTE: The names of the class and its functions are guesses.
 */
class RPSndStopObject : public TRPSndObject<4> {
public:
    RPSndStopObject()
        : TRPSndObject<4>(RPSndAudioMgr::GetInstance()->getPlayer(),
                          *smCommon3DManager[0]) {}

    virtual ~RPSndStopObject() {
        for (u32 i = 0; i < RPSndUtility::getPlayer()->GetSoundPlayerCount();
             i++) {
            RPSndUtility::getPlayer()->GetSoundPlayer(i).StopAllSound(0);
        }
    }

    /**
     * @brief Gets the ID of a sound that comes after another one
     */
    virtual u32 getSoundId(u32 id, int offset) { // at 0xD0
        return id + offset;
    }
    /**
     * @brief Gets the name of a sound that comes after another one
     */
    virtual const char* getSoundId(const char* pName, int offset) { // at 0xD4
        u32 id = RPSndUtility::getPlayer()
                     ->GetSoundArchive()
                     .ConvertLabelStringToSoundId(pName);
        if (id == nw4r::snd::SoundArchive::INVALID_ID) {
            return NULL;
        }
        return RPSndUtility::getPlayer()->GetSoundArchive().GetSoundLabelString(
            id + offset);
    }
    virtual u32 getSoundId(unsigned int id, int offset) { // at 0xD8
        return getSoundId(static_cast<u32>(id), offset);
    }
};

//! @}

#endif
