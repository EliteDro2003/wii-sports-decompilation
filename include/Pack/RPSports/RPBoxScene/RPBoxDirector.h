#ifndef RP_SPORTS_BOX_DIRECTOR_H
#define RP_SPORTS_BOX_DIRECTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Watches the boxers and starts slow motion and camera events
 */
class RPBoxDirector {
public:
    /**
     * @brief What the director stages
     */
    enum EEvent {
        EEvent_None,
        EEvent_1,
        EEvent_2,
        EEvent_3,
        EEvent_4,
        EEvent_5,
        EEvent_6,
        EEvent_7,
        EEvent_8,
        EEvent_9,

        EEvent_Max
    };

    /**
     * @brief Flags
     */
    enum {
        EFlag_Stamina = 1 << 0, //!< Actions cost stamina
        EFlag_3 = 1 << 3,
        EFlag_4 = 1 << 4,
    };

    /**
     * @brief Status bits, only meaningful for one frame
     */
    enum {
        EStatus_0 = 1 << 0,
        EStatus_Last0 = 1 << 1, //!< EStatus_0 of the last frame
        EStatus_2 = 1 << 2,
        EStatus_Idle = 1 << 3,   //!< Nothing happened for a while (guess)
        EStatus_Event1 = 1 << 4, //!< EEvent_1 is active
        EStatus_5 = 1 << 5,
        EStatus_Last5 = 1 << 6, //!< EStatus_5 of the last frame
        EStatus_7 = 1 << 7,
        EStatus_8 = 1 << 8, //!< EEvent_5 or EEvent_9 is active
        EStatus_9 = 1 << 9,
    };

    /**
     * @brief What the boxers do, one bit per boxer in each byte
     * @details The names give the argument of RPBoxBoxer::IsAction.
     */
    struct Actions {
        u8 action0;    // at 0x0
        u8 action2;    // at 0x1
        u8 action4;    // at 0x2
        u8 action20;   // at 0x3
        u8 action21;   // at 0x4
        u8 action25;   // at 0x5
        u8 action22;   // at 0x6
        u8 action23;   // at 0x7
        u8 action24;   // at 0x8
        u8 action16;   // at 0x9
        u8 action13;   // at 0xA
        u8 action8;    // at 0xB
        u8 action7;    // at 0xC
        u8 action9;    // at 0xD
        u8 unkE;       // at 0xE
        u8 action26;   // at 0xF
        u8 unk10;      // at 0x10, last action26 that was not zero
        u8 action30;   // at 0x11
        u8 action27;   // at 0x12
        u8 unk13;      // at 0x13
        u8 action7Num; // at 0x14
        int unk18;     // at 0x18, frames since action16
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
     * @brief Tests whether a boxer does action 2
     */
    bool IsAction2(u8 boxer) const {
        return mActions.action2 & (1 << boxer);
    }
    /**
     * @brief Tests whether EEvent_7 is about a boxer (guess)
     */
    bool IsEvent7(u8 boxer) const {
        return mStateMgr.GetState() == EEvent_7 &&
               (mActions.unk10 & (1 << boxer));
    }
    /**
     * @brief Tests whether a boxer does action 30 or EEvent_7 is about it
     */
    bool IsAction30(u8 boxer) const {
        return (mActions.action30 & (1 << boxer)) || IsEvent7(boxer);
    }

    /**
     * @brief Tests whether both boxers do action 0
     */
    BOOL IsAction0Both() const {
        return (mActions.action0 & 1) && (mActions.action0 & 2);
    }

    /**
     * @brief Sets EStatus_0, and EStatus_2 if the last frame did not have it
     * @note The names of these setters are guesses.
     */
    void SetStatus0() {
        if (!(mStatus & EStatus_Last0)) {
            mStatus |= EStatus_2;
        }
        mStatus |= EStatus_0;
    }
    /**
     * @brief Sets EStatus_5, and EStatus_7 if the last frame did not have it
     */
    void SetStatus5() {
        if (!(mStatus & EStatus_Last5)) {
            mStatus |= EStatus_7;
        }
        mStatus |= EStatus_5;
    }
    void SetStatus9() {
        mStatus |= EStatus_9;
    }

    /**
     * @brief Tests a flag of the scene mode
     */
    bool IsFlag(u16 flag) const {
        return mFlags & flag;
    }

private:
    void CalcActions();

    void Event0(f32 frame);
    void Event1(f32 frame);
    void Event2(f32 frame);
    void Event3(f32 frame);
    void Event4(f32 frame);
    void Event5(f32 frame);
    void Event6(f32 frame);
    void Event7(f32 frame);
    void Event8(f32 frame);
    void Event9(f32 frame);

    //! Functions of each event
    static void (RPBoxDirector::*const EVENT_FUNCS[EEvent_Max])(f32 frame);

public:
    int unk0;                         // at 0x0
    RPBoxStateMgr<EEvent> mStateMgr;  // at 0x4
    f32 unk24;                        // at 0x24
    Actions mActions;                 // at 0x28
    u32 mStatus;                      // at 0x44
    u16 unk48;                        // at 0x48
    u16 mFlags;                       // at 0x4A
};

//! @}

#endif
