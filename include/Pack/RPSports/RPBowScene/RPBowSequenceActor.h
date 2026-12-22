#ifndef RP_SPORTS_BOW_SEQUENCE_ACTOR_H
#define RP_SPORTS_BOW_SEQUENCE_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndObject.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief Sound actor with eight handles and no 3D position
 * @details Baseball has a class with the same functions. The name is a guess.
 */
class RPSndActor2D : public TRPSndAudioActorBaseWithHandles<4, 4> {
public:
    RPSndActor2D(UNKWORD arg0) : TRPSndAudioActorBaseWithHandles<4, 4>(arg0) {}

    virtual void stopSound(u32 id, int frames);            // at 0xC
    virtual void stopSound(unsigned int id, int frames);   // at 0x10
    virtual void stopSound(const char* pName, int frames); // at 0x14
    virtual void stopAllSound(int frames);                 // at 0x18

    virtual void setActorVolume(f32 volume, int frames); // at 0x1C
    virtual void update();                               // at 0x20

    virtual void VF_0x38();                                    // at 0x38
    virtual void VF_0x3C(u32 id);                              // at 0x3C
    virtual void VF_0x40(u32 id, u32 remoteFlag);              // at 0x40
    virtual void VF_0x44(u32 id, int handle);                  // at 0x44
    virtual void VF_0x48(unsigned int id);                     // at 0x48
    virtual void StartSound(u32 id);                           // at 0x4C
    virtual void VF_0x50(const char* pName);                   // at 0x50
    virtual void StartSoundWithRemote(u32 id, u32 remoteFlag); // at 0x54
    virtual void VF_0x58(const char* pName, u32 remoteFlag);   // at 0x58
    virtual void VF_0x5C(u32 id);                              // at 0x5C
    virtual void VF_0x60(u32 id, int handle);                  // at 0x60

    virtual f32 getOuterVolume(); // at 0x64
};

/**
 * @brief Sound actor of a game flow
 */
class RPBowSequenceActor : public RPSndActor2D {
public:
    RPBowSequenceActor() : RPSndActor2D(1) {}
    virtual ~RPBowSequenceActor(); // at 0x8

    u32 mRemoteFlag; // at 0x68
};

//! @}

#endif
