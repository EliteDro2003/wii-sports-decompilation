#ifndef RP_SPORTS_TNS_SEQUENCE_SELECT_H
#define RP_SPORTS_TNS_SEQUENCE_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPhaseBase.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name RPTnsSequenceSelect is official (from the unit
// name). The rest are guesses.

/**
 * @brief Phases before a game: the position select and the introductions
 *
 * @details RPTnsSequenceManager creates the sequence and puts its phases, in
 * order, in its own list.
 *
 * A match runs PosSelect, Vs and VsStart. A training game runs Intro and
 * IntroEnd. An event of the fitness test only runs PhysicalStart.
 */
// MATCH: The destructors of the phases are in the unit of RPTnsSequenceManager
class RPTnsSequenceSelect : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Index of each phase in RPTnsSequenceManager
     */
    enum EPhase {
        EPhase_PosSelect,
        EPhase_Vs,
        EPhase_VsStart,
        EPhase_Intro,
        EPhase_IntroEnd,
        EPhase_PhysicalStart,
    };

    /**
     * @brief Position select screen of a match
     */
    class PosSelect : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Ends the position select and picks the CPU players
     */
    class Vs : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Moves from the position select to the court
     */
    class VsStart : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the player before a training game
     */
    class Intro : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Fades from the introduction to the training game
     */
    class IntroEnd : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Starts an event of the fitness test, without an introduction
     */
    class PhysicalStart : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
    RPTnsSequenceSelect() {}

public:
    PosSelect mPosSelect;         // at 0x4
    Vs mVs;                       // at 0x8
    VsStart mVsStart;             // at 0xC
    Intro mIntro;                 // at 0x10
    IntroEnd mIntroEnd;           // at 0x14
    PhysicalStart mPhysicalStart; // at 0x18
};

//! @}

#endif
