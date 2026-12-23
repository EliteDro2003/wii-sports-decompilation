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
template <int N, int M = N>
class TRPSndStopObject : public TRPSndObject<N, M> {
public:
    TRPSndStopObject()
        : TRPSndObject<N, M>(RPSndAudioMgr::GetInstance()->getPlayer(),
                             *TRPSndObject<N, M>::smCommon3DManager[0]) {}

    virtual ~TRPSndStopObject() {
        for (u32 i = 0; i < RPSndUtility::getPlayer()->GetSoundPlayerCount();
             i++) {
            RPSndUtility::getPlayer()->GetSoundPlayer(i).StopAllSound(0);
        }
    }

    // NOTE: getSoundId must use another member of the template, to match the
    // order of the functions. The name of this one is a guess.
    static u32 getOffsetId(u32 id, int offset) {
        return id + offset;
    }

    /**
     * @brief Gets the ID of a sound that comes after another one
     */
    virtual u32 getSoundId(u32 id, int offset) { // at 0xD0
        return getOffsetId(id, offset);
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

//! Shorthand for default specialization
typedef TRPSndStopObject<RP_MAX_CONTROLLERS> RPSndStopObject;

//! @}

#endif
