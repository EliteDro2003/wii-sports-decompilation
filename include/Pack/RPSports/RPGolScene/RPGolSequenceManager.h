#ifndef RP_SPORTS_GOL_SEQUENCE_MANAGER_H
#define RP_SPORTS_GOL_SEQUENCE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolPhaseBase;
class RPGolSequenceDebug;
class RPGolSequenceNearpin;
class RPGolSequenceOnepat;
class RPGolSequenceStroke;
class RPGolSequenceTarget;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the sequence of every golf mode
 *
 * A sequence is the flow of a game. It consists of phases (RPGolPhaseBase),
 * such as the intro, the shot and the result. Reset selects the first phase for
 * the mode. After that, the phases select the next one with SetNext.
 *
 * The class also runs the guide, a message that explains how to hit the ball.
 */
class RPGolSequenceManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolSequenceManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void Calc();

    static void SetNext(RPGolPhaseBase* pPhase);
    static void HitTarget(const RPGolVec3& rPos, int score, int target);

    /**
     * @name Guide
     * @details Message that says how to hit the ball and what the buttons do.
     * It opens at once when StartGuide asks for it. Otherwise it is a help for
     * players with a low skill level: after a while without a button, the A
     * button icon appears. When the player then holds and releases A twice
     * without a shot, the message opens.
     */
    /**@{*/
    // MATCH: The compiler would inline this into Reset
    static void StartGuide(bool open) DECOMP_DONT_INLINE;
    static void CalcGuide();
    static BOOL IsGuideEnd();
    static BOOL IsGuideIdle();
    /**@}*/

    /**
     * @name Frame counter
     * @details It counts the frames since Reset or ResetFrame. The stroke
     * sequence calls ResetFrame at the end of each shot.
     */
    /**@{*/
    static void ResetFrame();
    static int GetFrame();
    /**@}*/

    // NOTE: The accessors have no symbols. Names are guesses.
    RPGolSequenceDebug* GetDebug() const {
        return mpDebug;
    }
    RPGolSequenceStroke* GetStroke() const {
        return mpStroke;
    }
    RPGolSequenceOnepat* GetOnepat() const {
        return mpOnepat;
    }
    RPGolSequenceNearpin* GetNearpin() const {
        return mpNearpin;
    }
    RPGolSequenceTarget* GetTarget() const {
        return mpTarget;
    }

private:
    /**
     * @brief State of the guide
     */
    enum EGuide {
        EGuide_Idle,    //!< Counts the frames without a button
        EGuide_AButton, //!< The A button icon is shown
        EGuide_Release, //!< The player released A once
        EGuide_Open,    //!< The message opens on this frame
        EGuide_Message, //!< The message is open
        EGuide_End,     //!< The message closes, then EGuide_Idle follows
    };

private:
    virtual ~RPGolSequenceManager(); // at 0x8

    RPGolSequenceManager();

    RPGolSequenceDebug* mpDebug;     // at 0x4
    RPGolSequenceStroke* mpStroke;   // at 0x8
    RPGolSequenceOnepat* mpOnepat;   // at 0xC
    RPGolSequenceNearpin* mpNearpin; // at 0x10
    RPGolSequenceTarget* mpTarget;   // at 0x14
    RPGolPhaseBase* mpCurrent;       // at 0x18, active phase
    RPGolPhaseBase* mpNext;          // at 0x1C, phase of the next frame or NULL
    int mFrame;                      // at 0x20, see ResetFrame
    int mGuideTimer;                 // at 0x24, frames without a button
    bool mIsGuideOpen;               // at 0x28, argument of StartGuide
    int mGuideState;                 // at 0x2C, see EGuide

    static RPGolSequenceManager* spInstance;
};

//! @}

#endif
