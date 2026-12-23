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
 * @brief Effects and sounds of a boxer
 * @details Calc looks at the state of the boxer, plays the sounds and stores
 * the effects of the frame. The effects are drawn when the effect system runs,
 * which can be less often than the frames. The replay stores them too.
 */
class RPBoxEffect {
public:
    //! Trails of a glove
    static const int TAIL_MAX = 2;
    //! Colors of the gloves
    static const int COLOR_MAX = 5;
    //! Number of gloves
    static const int SIDE_MAX = 2;
    //! Number of life rings, one per view
    static const int RING_MAX = 2;
    //! Number of frames between two updates of the effects
    static const int FRAME_MAX = 100;

public:
    RPBoxEffect(RPBoxBoxer* pBoxer);

    /**
     * @brief Tests whether the life rings are out of use
     */
    BOOL IsRingWait() const;

    void Exit();

    /**
     * @brief Shows only the life ring of a view
     */
    void UserDraw(int view);

    /**
     * @brief Updates the life rings
     */
    void CalcRing();

    /**
     * @brief Plays the sounds and creates the effects
     */
    void Calc();
    void Reset();
    void LoadResource();

private:
    /**
     * @brief States of the life rings
     */
    enum ERing {
        ERing_Wait,
        ERing_Show,
        ERing_Fade,
    };

    /**
     * @brief Effects of one frame
     */
    enum {
        EFlag_Sweat = 1 << 0,        //!< Drops of sweat from a hit
        EFlag_AfterImage = 1 << 1,   //!< Shadow of a fast move
        EFlag_AfterImage2 = 1 << 10, //!< The same for two players
        EFlag_Indistinct = 1 << 11,  //!< The boxer cannot see well
        EFlag_Replay = 1 << 12,      //!< The frame is from the replay
        EFlag_DamageLine = 1 << 13,  //!< Lines around the view
        EFlag_SweatLoop = 1 << 14,   //!< Drops of sweat from the head
    };

    /**
     * @brief What a glove hits, for the effect
     */
    enum EHit {
        EHit_None = -1,
        EHit_Weak,
        EHit_Middle,
        EHit_Strong,
        EHit_Guard,
        EHit_Mitt,
        EHit_Paling,
        EHit_Sandbag,
        EHit_SandbagCrash,

        EHit_Max
    };

    /**
     * @brief Effects of one frame
     */
    struct Frame {
        u32 flags;                        // at 0x0
        s8 hits[SIDE_MAX];                // at 0x4, see EHit
        nw4r::math::MTX34 mtxs[SIDE_MAX]; // at 0x8, places of the hits
        nw4r::math::VEC3 dir;             // at 0x68, of the sweat
        f32 sweatRatio;                   // at 0x74
        f32 sweatPower;                   // at 0x78

        Frame() {}

        void Reset() {
            flags = 0;
            hits[0] = hits[1] = EHit_None;
        }
    };

private:
    /**
     * @brief Creates the effects of a frame
     */
    void CalcEffect(const Frame& rFrame);
    /**
     * @brief Stores the effects of the last frames for the replay
     */
    void StoreReplay(int index);

    /**
     * @brief Gets the color of the effects
     */
    inline int GetHitColor() const;

private:
    //! Flags of the trails while the glove moves
    static const u32 TAIL_START_FLAGS[SIDE_MAX][TAIL_MAX];
    //! Flags of the trails that follow the glove
    static const u32 TAIL_FLAGS[SIDE_MAX][TAIL_MAX];

private:
    RPBoxBoxer* mpBoxer;                              // at 0x0
    RPSysEffect* mpTails[COLOR_MAX * SIDE_MAX][TAIL_MAX]; // at 0x4
    RPSysEffect* mpAfterImage;                        // at 0x54
    RPSysEffect* mpAfterImage2;                       // at 0x58
    RPSysEffect* mpSweat;                             // at 0x5C
    RPSysEffect* mpIndistinct;                        // at 0x60
    Frame mFrames[FRAME_MAX];                         // at 0x64
    Frame* mpReplay;                                  // at 0x30D4
    u16 mFrameNum;                                    // at 0x30D8
    nw4r::math::MTX34 unk30DC;                        // at 0x30DC
    nw4r::math::VEC3 unk310C;                         // at 0x310C
    u16 mSe;                                          // at 0x3118
    u16 mSeTimer;                                     // at 0x311A
    u16 mReplayIndex;                                 // at 0x311C
    RPBoxLifeRing* mpRings[RING_MAX];                 // at 0x3120
    u8 mRingViews[RING_MAX];                          // at 0x3128
    nw4r::math::VEC2 mRingPos[RING_MAX];              // at 0x312C
    u16 mRingTimer;                                   // at 0x313C
    u16 unk313E;                                      // at 0x313E
    bool mIsRingBusy;                                 // at 0x3140
    f32 mRingDist;                                    // at 0x3144
    RPBoxStateMgr<ERing> mRingMgr;                    // at 0x3148

public:
    virtual ~RPBoxEffect() {} // at 0x8
};

//! @}

#endif
