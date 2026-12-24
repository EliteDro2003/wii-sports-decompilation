#ifndef RP_SPORTS_COMMON_LINER_ANIM_S32_H
#define RP_SPORTS_COMMON_LINER_ANIM_S32_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Linear key frame animation of an integer
 * @details RPSportsPhysicalGraph uses it for the alpha of the triangle on the
 * fitness test result. Add the keys, call Play, and then call Calc once per
 * frame.
 */
class RPSportsLinerAnimS32 {
public:
    //! Largest number of keys
    static const int KEY_MAX = 100;

public:
    explicit RPSportsLinerAnimS32(s32 keyCapacity);

    void Calc();
    s32 GetValue();
    void AddKey(s32 frame, s32 value);
    void Play();

private:
    /**
     * @brief Animation key
     */
    struct Key {
        bool isUsed; // at 0x0
        s32 frame;   // at 0x4
        s32 value;   // at 0x8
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
