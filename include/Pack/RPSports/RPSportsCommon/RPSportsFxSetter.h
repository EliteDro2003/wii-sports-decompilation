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
     */
    virtual void Apply(int type) = 0; // at 0xC

protected:
    int unk10;                 // at 0x10
    RPSndAudioMgr* mpAudioMgr; // at 0x14
};

//! @}

#endif
