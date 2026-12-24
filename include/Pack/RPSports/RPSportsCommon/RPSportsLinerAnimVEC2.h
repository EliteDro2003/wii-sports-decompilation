#ifndef RP_SPORTS_COMMON_LINER_ANIM_VEC2_H
#define RP_SPORTS_COMMON_LINER_ANIM_VEC2_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Linear key frame animation of a 2D vector
 * @details RPSportsPhysicalGraph moves the new point and the corners of the
 * triangle with it on the fitness test result. Add the keys, call Play, and
 * then call Calc once per frame.
 */
class RPSportsLinerAnimVEC2 {
public:
    //! Largest number of keys
    static const int KEY_MAX = 100;

public:
    explicit RPSportsLinerAnimVEC2(s32 keyCapacity);

    void Calc();
    nw4r::math::VEC2 GetValue();
    void AddKey(s32 frame, nw4r::math::VEC2 value);
    void Play();
    bool IsPlaying() const;

private:
    /**
     * @brief Animation key
     */
    struct Key {
        bool isUsed;            // at 0x0
        s32 frame;              // at 0x4
        nw4r::math::VEC2 value; // at 0x8
    };

    /**
     * @brief Play state
     */
    enum EState { EState_Stop, EState_Play };

    /**
     * @brief Behavior at the last frame
     * @details The constructor selects EPlayMode_Once. Nothing changes it.
     */
    enum EPlayMode { EPlayMode_Loop, EPlayMode_Once };

private:
    //! Number of added keys
    s32 mKeyNum; // at 0x0
    //! Frame of the last key
    s32 mLastFrame; // at 0x4
    //! Current frame. It stops one before mLastFrame
    s32 mFrame; // at 0x8
    //! Keys
    Key* mpKeys[KEY_MAX]; // at 0xC
    //! Play state
    s32 mState; // at 0x19C
    //! Behavior at the last frame
    s32 mPlayMode; // at 0x1A0
    //! Number of allocated keys
    s32 mKeyCapacity; // at 0x1A4
};

//! @}

#endif
