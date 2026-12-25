#ifndef RP_SPORTS_BOX_REPLAY_H
#define RP_SPORTS_BOX_REPLAY_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Records the boxers and the ring, and plays them back after a match
 * that ends with a knockout
 * @details RPBoxScene owns it. The boxers and the field keep the recorded
 * frames in ring buffers of FRAME_MAX entries. This class only decides which
 * entry they use.
 *
 * RPBoxMain sets EFlag_Record in each frame that counts, and starts the
 * playback. Calc runs before the boxers and the field move, Apply runs after
 * that and stores or loads their poses.
 */
class RPBoxReplay {
public:
    //! Number of entries in the ring buffers
    static const u16 FRAME_MAX;

    /**
     * @brief What the replay does
     */
    enum EState {
        EState_Record, //!< Stores new frames
        EState_Play,   //!< Plays the stored frames
        EState_End,    //!< Playback is over
    };

    /**
     * @brief Which part of the round to play
     */
    enum EKind {
        EKind_Down,   //!< Last 300 entries, slow near the end
        EKind_Finish, //!< Last 160 entries, all in slow motion

        EKind_Max
    };

    enum {
        // Apply clears these two, so they have to be set in each frame
        EFlag_Record = 1 << 0,  //!< Record this frame
        EFlag_KeepEnd = 1 << 1, //!< Stay on the last entry, do not end

        EFlag_NewFrame = 1 << 2, //!< mIndex has a new entry to store
    };

public:
    RPBoxReplay();

    void Reset();
    void Calc();
    void Apply();
    void Play(EKind kind);

    bool IsPlay() const {
        return mStateMgr.GetState() == EState_Play;
    }

    /**
     * @brief Gets the playback speed, in entries per frame
     */
    f32 GetSpeed() const {
        return mSpeed;
    }

    bool IsFlag(u16 flag) const {
        return mFlags & flag;
    }
    void SetFlag(u16 flag) {
        mFlags |= flag;
    }
    void ClearFlag(u16 flag) {
        mFlags &= ~flag;
    }

public:
    u16 mFlags;                      // at 0x0
    u16 mIndex;                      // at 0x2, latest entry
    f32 mRecordFrame;                // at 0x4, mIndex with a fraction
    f32 mPlayFrame;                  // at 0x8, entries since the start
    f32 mSpeed;                      // at 0xC, see GetSpeed
    u16 mLength;                     // at 0x10, entries to play
    f32 mPlayIndex;                  // at 0x14, entry to load
    EKind mKind;                     // at 0x18
    RPBoxStateMgr<EState> mStateMgr; // at 0x1C
};

//! @}

#endif
