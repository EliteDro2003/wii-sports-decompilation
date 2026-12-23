#ifndef RP_SPORTS_BOX_REPLAY_H
#define RP_SPORTS_BOX_REPLAY_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Records the boxers and the ring, and plays them back
 * @details The boxers and the field keep the recorded frames in ring buffers
 * of FRAME_MAX entries. This class only decides which entry they use.
 */
class RPBoxReplay {
public:
    //! Number of frames in the ring buffers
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
        EKind_Down,   //!< Long replay that slows down near its end (guess)
        EKind_Finish, //!< Short replay in slow motion (guess)

        EKind_Max
    };

    /**
     * @brief Flags
     */
    enum {
        EFlag_Record = 1 << 0,   //!< Record frames
        EFlag_Loop = 1 << 1,     //!< Do not end the playback (guess)
        EFlag_NewFrame = 1 << 2, //!< A new frame must be stored
    };

public:
    RPBoxReplay();

    void Reset();
    void Calc();
    void Apply();
    /**
     * @brief Starts the playback
     */
    void Play(EKind kind);

    bool IsPlay() const {
        return mStateMgr.GetState() == EState_Play;
    }

    /**
     * @brief Gets the playback speed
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
    u16 mIndex;                      // at 0x2, frame to store
    f32 mRecordFrame;                // at 0x4
    f32 mPlayFrame;                  // at 0x8
    f32 mSpeed;                      // at 0xC
    u16 mLength;                     // at 0x10
    f32 mPlayIndex;                  // at 0x14
    EKind mKind;                     // at 0x18
    RPBoxStateMgr<EState> mStateMgr; // at 0x1C
};

//! @}

#endif
