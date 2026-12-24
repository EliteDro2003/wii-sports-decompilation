#include <Pack/RPAudio.h>

#include <nw4r/ut.h>

/******************************************************************************
 *
 * RPSndAudioActorBase
 *
 ******************************************************************************/

/**
 * @brief List of all sound actors
 */
nw4r::ut::List RPSndAudioActorBase::sActorList;

/******************************************************************************
 *
 * RPSndObjMgr
 *
 ******************************************************************************/

/**
 * @brief Fades out and stops the sounds of all sound actors
 *
 * The sounds that RPSndAudioMgr plays itself, like the BGM, go on.
 *
 * @param frames Fade out length
 */
void RPSndObjMgr::stopAllActorSound(int frames) {
    RP_NW4R_LIST_FOREACH (RPSndAudioActorBase, it,
                          RPSndAudioActorBase::sActorList) {
        it->stopAllSound(frames);
    }
}
