#ifndef RP_SPORTS_BOX_DIRECTOR_H
#define RP_SPORTS_BOX_DIRECTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Watches the two boxers and stages the special moments
 * @details RPBoxScene owns it and calls Calc late in each frame, after the
 * boxers have moved. Calc does three things:
 * - It asks both boxers what they do and keeps the answers (mActions).
 * - It runs one event at a time (EEvent). An event slows the game down, for
 *   example after a dodge or a hard hit.
 * - It updates the status bits (mStatus), for example whether the boxers
 *   fight. RPBoxMain sets some of them.
 *
 * RPBoxMain, the boxers, the CPU, the camera, the audience and the sound read
 * the results.
 *
 * mFlags turns on some rules. The constructor sets only EFlag_Dodge and nothing
 * changes it later, in any mode. So these rules never run:
 * - EFlag_Stamina: actions cost stamina. Without it the stamina stays full, no
 *   boxer gets tired and EEvent_Exhausted never starts.
 * - EFlag_KeepPunch: a punch goes on when its boxer is hit. Without it the hit
 *   stops the punch.
 * - EFlag_MeetPunch: two punches can meet and stop each other.
 * - EFlag_StrongHit: a strong hit starts EEvent_StrongHit.
 */
class RPBoxDirector {
public:
    /**
     * @brief What the director stages
     */
    enum EEvent {
        EEvent_None,
        EEvent_DodgeCamera,  //!< Camera turns around a dodge, never starts
        EEvent_DodgeWait,    //!< Waits for the counter after that, never starts
        EEvent_Counter,      //!< A counter landed, but not after a dodge
        EEvent_HardHit,      //!< A punch of high damage landed
        EEvent_Dodge,        //!< A boxer dodged a punch
        EEvent_DodgeCounter, //!< A counter after a dodge landed
        EEvent_Exhausted,    //!< A boxer has no stamina left, never starts
        EEvent_8,            //!< Same as EEvent_Exhausted, never starts
        EEvent_StrongHit,    //!< Waits for a fall after it, never starts

        EEvent_Max
    };

    /**
     * @brief Rules of the match, see mFlags
     */
    enum {
        EFlag_Stamina = 1 << 0,   //!< Actions cost stamina, never set
        EFlag_KeepPunch = 1 << 1, //!< A hit does not stop a punch, never set
        EFlag_MeetPunch = 1 << 2, //!< Two punches can meet, never set
        EFlag_Dodge = 1 << 3,     //!< RPBoxAvoid works
        EFlag_StrongHit = 1 << 4, //!< Allows EEvent_StrongHit, never set
    };

    /**
     * @brief Status bits, see mStatus
     * @details RPBoxMain sets Fight, FightStart, Explain, ExplainStart and
     * Training before the boxers move, and Calc clears them at the end of the
     * frame. The others stay until the next Calc.
     */
    enum {
        EStatus_Fight = 1 << 0,        //!< A round runs, no knockdown count
        EStatus_LastFight = 1 << 1,    //!< EStatus_Fight of the last frame
        EStatus_FightStart = 1 << 2,   //!< First frame of EStatus_Fight
        EStatus_Idle = 1 << 3,         //!< No event for 30 frames
        EStatus_DodgeCamera = 1 << 4,  //!< EEvent_DodgeCamera is active
        EStatus_Explain = 1 << 5,      //!< The game explains the controls
        EStatus_LastExplain = 1 << 6,  //!< EStatus_Explain of the last frame
        EStatus_ExplainStart = 1 << 7, //!< First frame of it, never read
        EStatus_SlowSound = 1 << 8,    //!< RPBoxSound lowers the pitch
        EStatus_Training = 1 << 9,     //!< A training runs, never read
    };

    /**
     * @brief What the boxers do
     * @details Each byte has one bit per boxer, except for the numbers at the
     * end. The names are the ones of RPBoxBoxer::EBoxerIs, see there.
     */
    struct Actions {
        u8 free;          // at 0x0
        u8 dodge;         // at 0x1
        u8 dodgeStart;    // at 0x2
        u8 counter;       // at 0x3
        u8 dodgeCounter;  // at 0x4
        u8 hardHit;       // at 0x5
        u8 knockDown;     // at 0x6
        u8 strongHit;     // at 0x7
        u8 meetPunch;     // at 0x8, always 0
        u8 punchStart;    // at 0x9
        u8 hit;           // at 0xA
        u8 down;          // at 0xB
        u8 downStart;     // at 0xC
        u8 onFloor;       // at 0xD
        u8 unkE;          // at 0xE, never used
        u8 exhausted;     // at 0xF, always 0
        u8 lastExhausted; // at 0x10, always 0 too
        u8 armTired;      // at 0x11, always 0
        u8 block;         // at 0x12
        u8 hitStrength;   // at 0x13, last hit, see RPBoxArm::GetHitStrength
        u8 downNum;       // at 0x14, knockdowns of both boxers since Reset
        int noPunchFrame; // at 0x18, at most 1, see CalcActions
    };

public:
    RPBoxDirector();

    void Reset();
    void Calc();

    EEvent GetEvent() const {
        return mStateMgr.GetState();
    }
    const Actions& GetActions() const {
        return mActions;
    }

    /**
     * @brief Tests whether a boxer has dodged a punch that still runs
     */
    bool IsDodge(u8 boxer) const {
        return mActions.dodge & (1 << boxer);
    }
    /**
     * @brief Tests whether EEvent_Exhausted runs for a boxer, never true
     */
    bool IsExhausted(u8 boxer) const {
        return mStateMgr.GetState() == EEvent_Exhausted &&
               (mActions.lastExhausted & (1 << boxer));
    }
    /**
     * @brief Tests whether an arm of a boxer is tired, or IsExhausted
     * @details Never true, because no boxer uses stamina.
     */
    bool IsTired(u8 boxer) const {
        return (mActions.armTired & (1 << boxer)) || IsExhausted(boxer);
    }

    /**
     * @brief Tests whether both boxers stand and can act
     */
    BOOL IsFreeBoth() const {
        return (mActions.free & 1) && (mActions.free & 2);
    }

    /**
     * @brief Tells the director that the boxers fight in this frame
     */
    void SetFight() {
        if (!(mStatus & EStatus_LastFight)) {
            mStatus |= EStatus_FightStart;
        }
        mStatus |= EStatus_Fight;
    }
    /**
     * @brief Tells the director that the game explains the controls
     */
    void SetExplain() {
        if (!(mStatus & EStatus_LastExplain)) {
            mStatus |= EStatus_ExplainStart;
        }
        mStatus |= EStatus_Explain;
    }
    /**
     * @brief Tells the director that a training runs in this frame
     */
    void SetTraining() {
        mStatus |= EStatus_Training;
    }

    /**
     * @brief Tests a rule of the match
     */
    bool IsFlag(u16 flag) const {
        return mFlags & flag;
    }

private:
    void CalcActions();

    void EventNone(f32 frame);
    void EventDodgeCamera(f32 frame);
    void EventDodgeWait(f32 frame);
    void EventCounter(f32 frame);
    void EventHardHit(f32 frame);
    void EventDodge(f32 frame);
    void EventDodgeCounter(f32 frame);
    void EventExhausted(f32 frame);
    void Event8(f32 frame);
    void EventStrongHit(f32 frame);

    //! Functions of each event
    static void (RPBoxDirector::*const EVENT_FUNCS[EEvent_Max])(f32 frame);

public:
    int unk0;                        // at 0x0, set to 0, never read
    RPBoxStateMgr<EEvent> mStateMgr; // at 0x4, its timer counts real frames
    //! Progress of EEvent_DodgeCamera, 1 in the other events
    f32 mEventRatio;                 // at 0x24
    Actions mActions;                // at 0x28
    u32 mStatus;                     // at 0x44, EStatus
    u16 unk48;                       // at 0x48, never used
    u16 mFlags;                      // at 0x4A, only EFlag_Dodge
};

//! @}

#endif
