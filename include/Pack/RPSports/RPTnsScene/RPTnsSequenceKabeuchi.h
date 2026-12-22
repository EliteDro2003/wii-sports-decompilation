#ifndef RP_SPORTS_TNS_SEQUENCE_KABEUCHI_H
#define RP_SPORTS_TNS_SEQUENCE_KABEUCHI_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPhaseBase.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name RPTnsSequenceKabeuchi is official (from the unit
// name). The rest are guesses.

/**
 * @brief Phases of the training against the wall
 * @details RPTnsSequenceManager creates the sequence and puts its phases, in
 * order, in its own list.
 */
class RPTnsSequenceKabeuchi : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Index of each phase in RPTnsSequenceManager
     */
    enum EPhase {
        EPhase_Start = 24,
        EPhase_GameStart,
        EPhase_Play,
        EPhase_Result,
        EPhase_PhysicalResult,
    };

    /**
     * @brief Sets up the players
     */
    class Start : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the "Start" caption
     */
    class GameStart : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Waits for the end of the training
     */
    class Play : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the "Finish" caption and starts the results
     */
    class Result : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Ends this event of the fitness test
     */
    class PhysicalResult : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
    RPTnsSequenceKabeuchi() {}
    virtual ~RPTnsSequenceKabeuchi() {} // at 0x8

public:
    Start mStart;                   // at 0x4
    GameStart mGameStart;           // at 0x8
    Play mPlay;                     // at 0xC
    Result mResult;                 // at 0x10
    PhysicalResult mPhysicalResult; // at 0x14
};

//! @}

#endif
