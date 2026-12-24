#ifndef RP_SPORTS_BOW_LYT_BASE_H
#define RP_SPORTS_BOW_LYT_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutBase.h>

//! @addtogroup rp_bow
//! @{

// The Bowling layouts derive from RPSportsLayoutBase: their vtables use its
// weak Configure, DrawOver, DrawFrontView, SetOpen and VF_0x2C. Layouts with a host
// I/O socket add IRPSysHostIOSocket as a second base at 0xC.

//! @}

#endif
