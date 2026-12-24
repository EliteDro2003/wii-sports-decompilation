#ifndef RP_SPORTS_BOX_EFFECT_H
#define RP_SPORTS_BOX_EFFECT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPBoxLifeRing;
class RPSysEffect;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Effects, sounds and life rings of a boxer
 * @details Each RPBoxBoxer owns one. Calc looks at the state of the boxer,
 * plays the sounds and notes the effects of the frame in a Frame. In slow
 * motion the system that updates these effects does not run in every frame. The
 * frames collect until it runs, and then their effects are created together.
 * The sweat, trails and hits are also stored for the replay, which creates them
 * again.
 *
 * The two life rings show the health of this boxer: one in its own view, one in
 * the view of its opponent. The trainer has none.
 */
class RPBoxEffect {
public:
    //! Trails of a glove: one for jabs (EKind_0), one for EKind_1 to EKind_4
    static const int TAIL_MAX = 2;
    //! Colors of the gloves
    static const int COLOR_MAX = 5;
    //! Number of gloves
    static const int SIDE_MAX = 2;
    //! Life rings: 0 in the view of this boxer, 1 in the view of the opponent
    static const int RING_MAX = 2;
    //! Number of frames that can collect until the effects are updated
    static const int FRAME_MAX = 100;

public:
    RPBoxEffect(RPBoxBoxer* pBoxer);

    BOOL IsRingWait() const;

    void Exit();
    void UserDraw(int view);
    void CalcRing();
    void Calc();
    void Reset();
    void LoadResource();

private:
    /**
     * @brief States of the life rings
     */
    enum ERing {
        ERing_Wait, //!< Not shown
        ERing_Show,
        ERing_Fade, //!< Filled again when the boxer gets up, goes away
    };

    /**
     * @brief Bits of Frame::flags
     * @details The bits 2 to 9 are the trails, see TAIL_START_FLAGS and
     * TAIL_FLAGS.
     */
    enum {
        EFlag_Sweat = 1 << 0,        //!< Drops of sweat from a hit
        EFlag_AfterImage = 1 << 1,   //!< The boxer has just dodged a punch
        EFlag_AfterImage2 = 1 << 10, //!< The same when both are players
        EFlag_Indistinct = 1 << 11,  //!< The boxer lies on the floor
        EFlag_Replay = 1 << 12,      //!< The frame is from the replay
        EFlag_DamageLine = 1 << 13,  //!< The boxer was hit, lines in its view
        EFlag_SweatLoop = 1 << 14,   //!< Drops of sweat from the head
    };

    /**
     * @brief Effect of a hit, also the index in sHitNames
     */
    enum EHit {
        EHit_None = -1,
        EHit_Weak,
        EHit_Middle,
        EHit_Strong, //!< Also creates one of sStrongHitNames
        EHit_Guard,
        EHit_Mitt,   //!< The mitt of this boxer (the trainer) was hit
        EHit_Paling, //!< Never happens, see RPBoxArm::EFlag2_Exhausted
        EHit_Sandbag,
        EHit_SandbagCrash, //!< The sandbag was knocked away

        EHit_Max
    };

    /**
     * @brief Effects of one frame
     */
    struct Frame {
        u32 flags;                        // at 0x0
        s8 hits[SIDE_MAX];                // at 0x4, by hand, see EHit
        nw4r::math::MTX34 mtxs[SIDE_MAX]; // at 0x8, places of the hits
        nw4r::math::VEC3 dir;             // at 0x68, of the sweat loop
        f32 sweatRatio;                   // at 0x74, lost health, 0 to 1
        f32 sweatPower;                   // at 0x78, for EFlag_Sweat

        Frame() {}

        void Reset() {
            flags = 0;
            hits[0] = hits[1] = EHit_None;
        }
    };

private:
    void CalcEffect(const Frame& rFrame);
    void StoreReplay(int index);
    inline int GetHitColor() const;

private:
    //! Flags of the trails in the first frame of a punch, by hand
    static const u32 TAIL_START_FLAGS[SIDE_MAX][TAIL_MAX];
    //! Flags of the trails while a punch is on its way, by hand
    static const u32 TAIL_FLAGS[SIDE_MAX][TAIL_MAX];

private:
    RPBoxBoxer* mpBoxer;                              // at 0x0
    //! Trails of the gloves, by color * SIDE_MAX + hand
    RPSysEffect* mpTails[COLOR_MAX * SIDE_MAX][TAIL_MAX]; // at 0x4
    RPSysEffect* mpAfterImage;                        // at 0x54
    RPSysEffect* mpAfterImage2;                       // at 0x58
    RPSysEffect* mpSweat;                             // at 0x5C, the sweat loop
    RPSysEffect* mpIndistinct;                        // at 0x60
    Frame mFrames[FRAME_MAX];                         // at 0x64
    Frame* mpReplay;                                  // at 0x30D4, ring buffer
    u16 mFrameNum;                                    // at 0x30D8, index now
    nw4r::math::MTX34 unk30DC;                        // at 0x30DC, not read
    nw4r::math::VEC3 unk310C;                         // at 0x310C, not read
    u16 mSe;                                          // at 0x3118, next voice
    u16 mSeTimer;                                     // at 0x311A, in frames
    u16 mReplayIndex;                                 // at 0x311C, not read
    RPBoxLifeRing* mpRings[RING_MAX];                 // at 0x3120
    u8 mRingViews[RING_MAX];                          // at 0x3128
    nw4r::math::VEC2 mRingPos[RING_MAX];              // at 0x312C
    u16 mRingTimer;                                   // at 0x313C, in frames
    u16 unk313E;                                      // at 0x313E, always 0
    bool mIsRingBusy;                                 // at 0x3140
    //! Distance of the last moved ring from its target, shared by both
    f32 mRingDist;                                    // at 0x3144
    RPBoxStateMgr<ERing> mRingMgr;                    // at 0x3148

public:
    virtual ~RPBoxEffect(); // at 0x8
};

//! @}

#endif
