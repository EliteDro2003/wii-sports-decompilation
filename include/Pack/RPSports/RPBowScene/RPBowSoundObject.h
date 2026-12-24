#ifndef RP_SPORTS_BOW_SOUND_OBJECT_H
#define RP_SPORTS_BOW_SOUND_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>
#include <Pack/RPAudio/RPSndStopObject.h>
#include <Pack/RPAudio/RPSndUtility.h>

//! @addtogroup rp_bow
//! @{

// RPBowSound.cpp
extern "C" f32 gBowSoundLastPinStrength;
extern "C" u8 gBowSoundIsMuted;

/**
 * @brief Sound object of Bowling, for the sounds at a position in the scene
 * @details The functions in RPBowSound.cpp play the sounds of a throw on it.
 */
class RPBowSoundObject : public RPSndStopObject {
public:
    RPBowSoundObject() {
        stepCount = 0;
        isOddStepAlt = FALSE;
        isEvenStepAlt = FALSE;
        gBowSoundLastPinStrength = 0.0f;
        gBowSoundIsMuted = 0;
    }

    int stepCount; // at 0x84, footsteps so far
    //! Whether the last odd footstep had the alternative sound
    BOOL isOddStepAlt; // at 0x88
    //! Whether the last even footstep had the alternative sound
    BOOL isEvenStepAlt; // at 0x8C
};

//! @}

#endif
