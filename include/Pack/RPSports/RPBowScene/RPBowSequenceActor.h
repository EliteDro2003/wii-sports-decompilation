#ifndef RP_SPORTS_BOW_SEQUENCE_ACTOR_H
#define RP_SPORTS_BOW_SEQUENCE_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief Sound actor of a game flow
 */
class RPBowSequenceActor : public TRPSndActor2D<4, 4> {
public:
    RPBowSequenceActor() : TRPSndActor2D<4, 4>(1) {}
    virtual ~RPBowSequenceActor(); // at 0x8
};

//! @}

#endif
