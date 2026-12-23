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
 * @brief Ring of lights that shows how much life is left
 */
class RPBoxLifeRing : public RP_DEBUG_STUB_1, public IRPSysHostIOSocket {
public:
    //! Number of lights
    static const int LIGHT_MAX = 10;

    /**
     * @brief States of the ring
     */
    enum EState {
        EState_None,
        EState_Wait,
        EState_Down, //!< Turns the lights off one by one
        EState_Up,   //!< Turns the lights on one by one
        EState_Fade,
    };

    /**
     * @brief Selects the sounds
     */
    enum ESound {
        ESound_0,
        ESound_1,
        ESound_None,
        ESound_3,
        ESound_4,
    };

public:
    // Implicit destructor, at 0x8

    virtual void LoadResource(u32 drawSceneID, int side); // at 0x20
    virtual void Reset();                                 // at 0x24
    virtual void Calc(int sound);                         // at 0x28
    virtual void Exit();                                  // at 0x2C

    /**
     * @brief Moves the ring to a point on the screen
     *
     * @param pView View
     * @param rPos Position on the screen
     * @param offset Distance to the point. The sign gives the side.
     */
    virtual void SetPos(const RPGrpView* pView, const nw4r::math::VEC2& rPos,
                        f32 offset); // at 0x30

    void SetScale(f32 scale);

    /**
     * @brief Starts a change of the life
     *
     * @param from Old life, from 0 to 1
     * @param to New life, from 0 to 1
     */
    void SetLife(f32 from, f32 to);

    /**
     * @brief Shows the ring and starts a change of the life
     */
    void Show(f32 from, f32 to);
    void Hide(BOOL isFade);

    /**
     * @brief Turns the drawing of the lights on or off
     */
    void SetDraw(BOOL enable);

    EState GetState() const {
        return mState;
    }

private:
    void CalcUp();
    void CalcDown();
    void CalcFade();

    /**
     * @brief Keeps the ring on the screen
     *
     * @param pPos Position on the screen
     * @param rSize Size of the ring
     * @param rHalf Half of the screen size
     * @return Whether the position changed
     */
    bool Clip(nw4r::math::VEC2* pPos, const nw4r::math::VEC2& rSize,
              const nw4r::math::VEC2& rHalf);

    void SetAlpha(u8 alpha);
    void SetVisible(bool visible);
    void SetLightNum(s8 last);
    void PlayDownSound();

    static s8 GetLightIndex(f32 life);

private:
    RPSysEffect* mpEffect;                  // at 0x8
    RPBoxLifeRingLight* mpLights[LIGHT_MAX]; // at 0xC
    bool mIsVisible;                        // at 0x34
    bool mIsClip;                           // at 0x35
    nw4r::math::VEC3 mPos;                  // at 0x38
    f32 mScale;                             // at 0x44
    bool mIsRight;                          // at 0x48, right of its point
    EState mState;                          // at 0x4C
    nw4r::math::MTX34 mCameraMtx;           // at 0x50
    const RPGrpCamera* mpCamera;            // at 0x80
    int mSide;                              // at 0x84, 1 is red
    int mTimer;                             // at 0x88
    int mLight;                             // at 0x8C, next light to change
    int mLightEnd;                          // at 0x90
    int mSound;                             // at 0x94, see ESound
};

/**
 * @brief One of the lights around the life ring
 */
class RPBoxLifeRingLight : public RP_DEBUG_STUB_1 {
public:
    /**
     * @brief States of the light, the first two are also effect indices
     */
    enum EState {
        EState_On,
        EState_Blink,
        EState_Off,

        EState_EffectMax = EState_Off
    };

    /**
     * @brief Effects of a change
     */
    enum ESwitch { ESwitch_On, ESwitch_Off, ESwitch_Max };

public:
    // Implicit destructor, at 0x8
    virtual void LoadResource(u32 drawSceneID, int side); // at 0xC

    void Reset();
    /**
     * @brief Updates the effects of a change
     */
    void CalcSwitch();
    /**
     * @brief Updates the effect of the current state
     */
    void CalcState();

    /**
     * @brief Changes the state
     *
     * @param state New state
     * @param isSwitch Whether to play the effect of the change
     */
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
    nw4r::math::VEC3 mRotate;       // at 0x44
    u8 mAlpha;                      // at 0x50
    f32 mScale;                     // at 0x54
    EState mState;                  // at 0x58
    char unk5C[0x60 - 0x5C];
    nw4r::math::VEC3 mOffPos;       // at 0x60, of the "turn off" effect
    RPSysEffect** mppEffects;       // at 0x6C, see EState
    RPSysEffect** mppSwitchEffects; // at 0x70, see ESwitch
};

//! @}

#endif
