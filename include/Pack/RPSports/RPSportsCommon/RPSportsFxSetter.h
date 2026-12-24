#ifndef RP_SPORTS_COMMON_FX_SETTER_H
#define RP_SPORTS_COMMON_FX_SETTER_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <egg/core.h>

//! @addtogroup rp_sports_common
//! @{

// NOTE: Only the class name is known. The rest are guesses.

/**
 * @brief Base class for the 3D sound range and the audio effects of a sport
 * @details Each sport derives one, creates it with its scene and applies
 * setting 0, the only one that is used.
 */
class RPSportsFxSetter : public EGG::Disposer {
public:
    RPSportsFxSetter() {
        mpAudioMgr = RPSndAudioMgr::GetInstance();
        unk10 = -1;
    }
    virtual ~RPSportsFxSetter() {} // at 0x8

    /**
     * @brief Applies one of the settings
     *
     * @param type Number of the setting
     */
    virtual void Apply(int type) = 0; // at 0xC

protected:
    int unk10;                 // at 0x10, set but never read
    RPSndAudioMgr* mpAudioMgr; // at 0x14
};

//! @}

#endif
