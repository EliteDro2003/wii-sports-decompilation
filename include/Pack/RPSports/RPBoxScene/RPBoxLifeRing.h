#ifndef RP_SPORTS_BOX_LIFE_RING_H
#define RP_SPORTS_BOX_LIFE_RING_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>
#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxLifeRingLight;
class RPGrpCamera;
class RPGrpView;
class RPSysEffect;

// NOTE: Only the name RPBoxLifeRing is official (from the unit name). The rest
// are guesses.

/**
 * @brief Ring of ten lights that shows how much life is left
 *
 * RPBoxEffect has two for each boxer: one next to the boxer in its own view and
 * one in the view of the opponent. RPBoxSandbag has one for the sandbags. Blue
 * is boxer 0, red is boxer 1 and the sandbags.
 *
 * The lights run counterclockwise from the top, and the last one goes off
 * first. The owner calls Show for each change of the life, Hide when the ring
 * is no longer needed, and SetPos and Calc once per frame.
 */
class RPBoxLifeRing : public RP_DEBUG_STUB_1, public IRPSysHostIOSocket {
public:
    //! Number of lights
    static const int LIGHT_MAX = 10;

    /**
     * @brief States of the ring
     */
    enum EState {
        EState_None, //!< Nothing changes. The ring may be on the screen.
        EState_Wait, //!< Short pause after a change
        EState_Down, //!< Turns the lights off one by one, nothing sets it
        EState_Up,   //!< Turns the lights on one by one
        EState_Fade, //!< Fades out
    };

    /**
     * @brief Side that the sounds come from
     *
     * The game only uses the first two.
     */
    enum ESound {
        ESound_Split,  //!< Side of the view, for two players
        ESound_Center, //!< Center
        ESound_None,   //!< No sounds
        ESound_Left,   //!< Left
        ESound_Right,  //!< Right
    };

public:
    // Implicit destructor, at 0x8

    virtual void LoadResource(u32 drawSceneID, int side); // at 0x20
    virtual void Reset();                                 // at 0x24
    virtual void Calc(int sound);                         // at 0x28
    virtual void Exit();                                  // at 0x2C

    virtual void SetPos(const RPGrpView* pView, const nw4r::math::VEC2& rPos,
                        f32 offset); // at 0x30

    void SetScale(f32 scale);

    void SetLife(f32 from, f32 to);

    void Show(f32 from, f32 to);
    void Hide(BOOL isFade);

    void SetDraw(BOOL enable);

    EState GetState() const {
        return mState;
    }

private:
    void CalcUp();
    void CalcDown();
    void CalcFade();

    bool Clip(nw4r::math::VEC2* pPos, const nw4r::math::VEC2& rSize,
              const nw4r::math::VEC2& rHalf);

    void SetAlpha(u8 alpha);
    void SetVisible(bool visible);
    void SetLastLight(s8 last);
    void PlayDownSound();

    static s8 GetLightIndex(f32 life);

private:
    RPSysEffect* mpEffect;                   // at 0x8, base below the lights
    RPBoxLifeRingLight* mpLights[LIGHT_MAX]; // at 0xC
    bool mIsVisible;                         // at 0x34
    bool mIsClip;      // at 0x35, stopped at the edge of the screen, not read
    nw4r::math::VEC3 mPos;        // at 0x38, center in the world
    f32 mScale;                   // at 0x44
    bool mIsRight;                // at 0x48, right of its point, and smaller
    EState mState;                // at 0x4C
    nw4r::math::MTX34 mCameraMtx; // at 0x50, turns the ring to the camera
    const RPGrpCamera* mpCamera;  // at 0x80
    int mSide;                    // at 0x84, 0 is blue, 1 is red
    int mTimer;                   // at 0x88, frames until the next step
    int mLight;                   // at 0x8C, next light to change
    int mLightEnd;                // at 0x90, last light that is on at the end
    int mSound;                   // at 0x94, see ESound
};

/**
 * @brief One of the lights of RPBoxLifeRing
 *
 * It has an effect for each state in which it shines, and one for each change.
 * The effects of the states lie at the center of the ring, and the angle turns
 * them to the place of the light. The effects of a change have a position.
 */
class RPBoxLifeRingLight : public RP_DEBUG_STUB_1 {
public:
    /**
     * @brief States of the light, the first two are also effect indices
     */
    enum EState {
        EState_On,
        EState_Blink, //!< The last light that is on, after a loss of life
        EState_Off,

        EState_EffectMax = EState_Off
    };

    /**
     * @brief Effects of a change
     */
    enum ESwitch {
        ESwitch_On,
        ESwitch_Off, //!< Also for a change to EState_Blink

        ESwitch_Max
    };

public:
    // Implicit destructor, at 0x8
    virtual void LoadResource(u32 drawSceneID, int side); // at 0xC

    void Reset();
    void CalcSwitch();
    void CalcState();

    void ChangeState(EState state, BOOL isSwitch);

    void SetAlpha(u8 alpha);
    void SetDraw(BOOL enable);

    void SetVisible(bool visible) {
        mIsVisible = visible;
    }
    void SetScale(f32 scale) {
        mScale = scale;
    }
    void SetMtx(const nw4r::math::MTX34& rMtx) {
        mMtx = rMtx;
    }
    void SetSwitchPos(nw4r::math::VEC3 onPos, nw4r::math::VEC3 offPos) {
        mOnPos.x = onPos.x;
        mOnPos.y = onPos.y;
        mOnPos.z = onPos.z;
        mOffPos.x = offPos.x;
        mOffPos.y = offPos.y;
        mOffPos.z = offPos.z;
    }
    void SetRotate(nw4r::math::VEC3 rotate) {
        mRotate.x = rotate.x;
        mRotate.y = rotate.y;
        mRotate.z = rotate.z;
    }

private:
    nw4r::math::MTX34 mMtx;         // at 0x4
    bool mIsVisible;                // at 0x34
    nw4r::math::VEC3 mOnPos;        // at 0x38, of the "turn on" effect
    nw4r::math::VEC3 mRotate;       // at 0x44, z is the place in the ring
    u8 mAlpha;                      // at 0x50
    f32 mScale;                     // at 0x54
    EState mState;                  // at 0x58
    char unk5C[0x60 - 0x5C];        // unknown, not used by this class
    nw4r::math::VEC3 mOffPos;       // at 0x60, of the "turn off" effect
    RPSysEffect** mppEffects;       // at 0x6C, see EState
    RPSysEffect** mppSwitchEffects; // at 0x70, see ESwitch
};

//! @}

#endif
