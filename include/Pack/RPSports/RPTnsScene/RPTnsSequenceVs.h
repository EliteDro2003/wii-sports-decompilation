#ifndef RP_SPORTS_TNS_SEQUENCE_VS_H
#define RP_SPORTS_TNS_SEQUENCE_VS_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPhaseBase.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name RPTnsSequenceVs is official (from the unit name).
// The rest are guesses.

/**
 * @brief Phases of a match
 * @details RPTnsSequenceManager creates the sequence and puts its phases, in
 * order, in its own list. Their destructors are in that unit.
 */
class RPTnsSequenceVs : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Index of each phase in RPTnsSequenceManager
     */
    enum EPhase {
        EPhase_Start = 6,
        EPhase_GameStart,
        EPhase_Serve,
        EPhase_Rally,
        EPhase_Replay,
        EPhase_Next,
        EPhase_GameSet,
        EPhase_Result,
    };

    /**
     * @brief Puts the players on the court for the first point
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
     * @brief Waits for the serve, with the score on the screen
     */
    class Serve : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Waits for the end of the point
     */
    class Rally : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Updates the score and plays the replay of the point
     */
    class Replay : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Starts the next point, or ends the match
     */
    class Next : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the winners and the losers
     */
    class GameSet : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Updates the players and starts the results
     */
    class Result : public RPTnsPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
    RPTnsSequenceVs() {}
    virtual ~RPTnsSequenceVs() {} // at 0x8

    /**
     * @brief Plays the voice that calls the score
     */
    static void PlayScoreVoice();
    /**
     * @brief Updates the skill and the difficulty of the players after a game
     */
    static void UpdateSkill();

public:
    Start mStart;         // at 0x4
    GameStart mGameStart; // at 0x8
    Serve mServe;         // at 0xC
    Rally mRally;         // at 0x10
    Replay mReplay;       // at 0x14
    Next mNext;           // at 0x18
    GameSet mGameSet;     // at 0x1C
    Result mResult;       // at 0x20
};

//! @}

#endif
