#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLifeRing.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>

#include <nw4r/math.h>

// NOTE: The names of the inline functions and the static variables are
// guesses.

//! Size of the ring at a scale of 1, on the screen
static const f32 RING_SIZE = 110.0f;
//! Scale of a ring on the right of its point
static const f32 RIGHT_SCALE = 0.85f;

/**
 * @brief Frame counts
 */
enum {
    UP_START_FRAMES = 12, //!< Pause before the first sound
    UP_LIGHT_FRAMES = 10, //!< Time from there to each light
    UP_END_FRAMES = 30,   //!< Pause after the last light
    DOWN_END_FRAMES = 16, //!< Pause after a loss of life
    FADE_FRAMES = 25,     //!< Time to fade out
};

/**
 * @brief Numbers for RPBoxSound::PlayRingSe
 *
 * L, R and C are left, right and center. "Own" is the ring of a boxer in its
 * own view, on the left of its point.
 */
enum ERingSe {
    ERingSe_DownL,
    ERingSe_DownR,
    ERingSe_DownC,
    ERingSe_DownOwnL,
    ERingSe_DownOwnR,
    ERingSe_DownOwnC,
    ERingSe_UpL,
    ERingSe_UpR,
    ERingSe_UpC,
};

/**
 * @brief Names of the two effects of a light
 */
struct EffectNames {
    const char* names[2];
};

static const EffectNames RED_NAMES = {"Box_life_ring_red",
                                      "Box_life_ring_blink_red"};
static const EffectNames RED_SWITCH_NAMES = {"Box_turnon_red",
                                             "Box_turnoff_red"};
static const EffectNames BLUE_NAMES = {"Box_life_ring_blue",
                                       "Box_life_ring_blink_blue"};
static const EffectNames BLUE_SWITCH_NAMES = {"Box_turnon_blue",
                                              "Box_turnoff_blue"};

inline f32 DegToRad(f32 deg) {
    return deg * 0.017453292f;
}

/**
 * @brief Changes the state
 *
 * @param state New state
 * @param isSwitch Whether to play the effect of the change
 */
inline void RPBoxLifeRingLight::ChangeState(EState state, BOOL isSwitch) {
    if (mState == state) {
        return;
    }

    if (mState != EState_Off) {
        mppEffects[mState]->forceKill();
    }

    if (state != EState_Off) {
        mppEffects[state]->create();
    }

    if (isSwitch) {
        mppSwitchEffects[state == EState_On ? ESwitch_On : ESwitch_Off]
            ->create();
    }

    mState = state;
}

inline void RPBoxLifeRingLight::SetAlpha(u8 alpha) {
    mAlpha = alpha;

    for (u8 i = 0; i < ESwitch_Max; i++) {
        mppSwitchEffects[i]->setColor(255, 255, 255, alpha);
    }
}

inline void RPBoxLifeRingLight::SetDraw(BOOL enable) {
    for (u8 i = 0; i < EState_EffectMax; i++) {
        mppEffects[i]->setDisableDraw(!(enable * mIsVisible * (mState == i)));
    }

    for (u8 i = 0; i < ESwitch_Max; i++) {
        mppSwitchEffects[i]->setDisableDraw(!(enable * mIsVisible));
    }
}

/**
 * @brief Updates the effect of the current state
 */
inline void RPBoxLifeRingLight::CalcState() {
    u8 i = mState;

    if (mState == EState_Off) {
        return;
    }

    f32 scale = RING_SIZE * mScale;

    mppEffects[i]->setScale(nw4r::math::VEC3(scale, scale, scale));
    mppEffects[i]->setParticleRotate(mRotate);
    mppEffects[i]->setMtx(mMtx);
    mppEffects[i]->setColor(255, 255, 255, mAlpha);
    mppEffects[i]->setDisableDraw(!(mIsVisible * (mState == i)));
    mppEffects[i]->update();
}

inline void RPBoxLifeRing::SetAlpha(u8 alpha) {
    mpEffect->setColor(alpha);

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetAlpha(alpha);
    }
}

inline void RPBoxLifeRing::SetVisible(bool visible) {
    mIsVisible = visible;
    mpEffect->setDisableDraw(!mIsVisible);

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetVisible(visible);
    }
}

/**
 * @brief Sets all lights at once
 *
 * @param last Last light that is on, or -1 for none
 */
inline void RPBoxLifeRing::SetLastLight(s8 last) {
    if (last >= LIGHT_MAX) {
        last = LIGHT_MAX - 1;
    }

    for (u8 i = 0; i < LIGHT_MAX; i++) {
        if (i <= last) {
            mpLights[i]->ChangeState(RPBoxLifeRingLight::EState_On, FALSE);
        } else {
            mpLights[i]->ChangeState(RPBoxLifeRingLight::EState_Off, FALSE);
        }
    }
}

/**
 * @brief Plays the sound for a loss of life
 */
inline void RPBoxLifeRing::PlayDownSound() {
    switch (mSound) {
    case ESound_Split: {
        // The view of boxer 0 is on the left. A ring on the right of its point
        // is in the view of the opponent.
        if (mSide == 0) {
            if (mIsRight) {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(
                    ERingSe_DownR);
            } else {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(
                    ERingSe_DownOwnL);
            }
        } else {
            if (mIsRight) {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(
                    ERingSe_DownL);
            } else {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(
                    ERingSe_DownOwnR);
            }
        }
        break;
    }

    case ESound_Center: {
        if (mIsRight) {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_DownC);
        } else {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(
                ERingSe_DownOwnC);
        }
        break;
    }

    case ESound_None: {
        break;
    }

    case ESound_Left: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_DownL);
        break;
    }

    case ESound_Right: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_DownR);
        break;
    }
    }
}

/**
 * @brief Gets the last light that is on
 *
 * @param life Life, from 0 to 1
 * @return Index of the light. A started tenth counts as a light, and a life of
 * 0 also gives light 0.
 */
inline s8 RPBoxLifeRing::GetLightIndex(f32 life) {
    f32 light = 10.0f * life;
    s8 index = static_cast<int>(light);

    // Exactly n tenths are n lights, so the last one is n - 1
    if (light == static_cast<int>(light) && index > 0) {
        index = index - 1;
    }

    if (index >= LIGHT_MAX) {
        index = LIGHT_MAX - 1;
    }

    return index;
}

inline void RPBoxLifeRing::CalcFade() {
    if (mTimer > 0) {
        SetAlpha(mTimer * 255 / FADE_FRAMES);
    } else {
        SetAlpha(255);
        SetVisible(false);
        mState = EState_None;
    }
}

/**
 * @brief Updates the change of the life, and places the effects
 *
 * @param sound Side that the sounds come from, see ESound
 */
void RPBoxLifeRing::Calc(int sound) {
    mSound = sound;

    if (mTimer > 0) {
        mTimer--;
    }

    switch (mState) {
    case EState_None: {
        break;
    }

    case EState_Wait: {
        if (mTimer == 0) {
            mState = EState_None;
        }
        break;
    }

    case EState_Down: {
        CalcDown();
        break;
    }

    case EState_Up: {
        CalcUp();
        break;
    }

    case EState_Fade: {
        CalcFade();
        break;
    }
    }

    // Place the base, turned to the camera
    nw4r::math::MTX34 mtx;
    f32 scale = 1.0f;

    if (mIsVisible) {
        mCameraMtx = mpCamera->GetWorldMtx();
        nw4r::math::MTX34Copy(&mCameraMtx, &mpCamera->GetWorldMtx());
        nw4r::math::MTX34Copy(&mtx, &mCameraMtx);

        mtx._03 = mPos.x;
        mtx._13 = mPos.y;
        mtx._23 = mPos.z;
        mpEffect->setMtx(mtx);

        if (mIsRight) {
            scale = RIGHT_SCALE * mScale;
            f32 size = RING_SIZE * scale;
            mpEffect->setScale(nw4r::math::VEC3(size, size, size));
        } else {
            scale = mScale;
            f32 size = RING_SIZE * scale;
            mpEffect->setScale(nw4r::math::VEC3(size, size, size));
        }

        mpEffect->update();
    }

    // Place the lights. While the ring is hidden, only the position of mtx is
    // set.
    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetScale(scale);

        // Each light has 36 degrees. The first is just left of the top, and the
        // others follow counterclockwise.
        nw4r::math::VEC3 rotate(0.0f, 0.0f, 360.0f - 36.0f * i - 18.0f);
        rotate.z *= 0.017453292f;

        mtx._03 = mPos.x;
        mtx._13 = mPos.y;
        mtx._23 = mPos.z;
        mpLights[i]->SetRotate(rotate);

        // The effects of a change need the position of the light itself
        nw4r::math::VEC3 offPos(
            RING_SIZE * (scale * (0.185f * nw4r::math::SinRad(rotate.z))),
            RING_SIZE * (scale * (0.185f * nw4r::math::CosRad(rotate.z))),
            0.0f);
        nw4r::math::VEC3 onPos(
            RING_SIZE * (scale * (0.25f * nw4r::math::SinRad(rotate.z))),
            RING_SIZE * (scale * (0.25f * nw4r::math::CosRad(rotate.z))), 0.0f);

        mpLights[i]->SetMtx(mtx);

        nw4r::math::VEC3TransformNormal(&offPos, &mCameraMtx, &offPos);
        nw4r::math::VEC3TransformNormal(&onPos, &mCameraMtx, &onPos);

        mpLights[i]->SetSwitchPos(mPos + onPos, mPos + offPos);
    }

    // Update the effects
    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->CalcState();
    }

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->CalcSwitch();
    }
}

/**
 * @brief Turns the next light on, with a sound
 *
 * The first call only plays the sound: the light before the first new one is
 * already on.
 */
void RPBoxLifeRing::CalcUp() {
    if (mTimer != 0) {
        return;
    }

    if (mLight >= 0) {
        mpLights[mLight]->ChangeState(RPBoxLifeRingLight::EState_On, TRUE);
    }

    mLight++;

    switch (mSound) {
    case ESound_Split: {
        // Unlike PlayDownSound, this does not look at mSide. The rings of boxer
        // 0 have their sides swapped. The two rings of a boxer fill at the same
        // time, so both sounds play in any case.
        if (mIsRight) {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_UpL);
        } else {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_UpR);
        }
        break;
    }

    case ESound_Center: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_UpC);
        break;
    }

    case ESound_None: {
        break;
    }

    case ESound_Left: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_UpL);
        break;
    }

    case ESound_Right: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(ERingSe_UpR);
        break;
    }
    }

    if (mLight > mLightEnd) {
        mState = EState_Wait;
        mTimer = UP_END_FRAMES;
    } else {
        mTimer = UP_LIGHT_FRAMES;
    }
}

/**
 * @brief Turns the last light off
 *
 * Not reached, because nothing sets EState_Down. SetLife turns all lights off
 * at once.
 */
void RPBoxLifeRing::CalcDown() {
    if (mTimer != 0) {
        return;
    }

    if (mLight < LIGHT_MAX * 0.5) {
        PlayDownSound();
    }

    mpLights[mLight]->ChangeState(RPBoxLifeRingLight::EState_Off, TRUE);
    mLight--;

    if (mLight <= mLightEnd) {
        mState = EState_Wait;
        mTimer = DOWN_END_FRAMES;
    } else {
        mTimer = 0;
    }
}

void RPBoxLifeRing::SetScale(f32 scale) {
    mScale = scale;

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetScale(scale);
    }
}

/**
 * @brief Starts a change of the life
 *
 * A gain turns the lights on one by one. After a loss the lights go off at
 * once, and the last one that stays on blinks.
 *
 * @param from Old life, from 0 to 1
 * @param to New life, from 0 to 1
 */
void RPBoxLifeRing::SetLife(f32 from, f32 to) {
    s8 fromLight = GetLightIndex(from);
    s8 toLight = GetLightIndex(to);

    if (from < to) {
        // A ring that already fills goes on
        if (mState != EState_Up) {
            // The last light goes off too, so that it comes on again
            fromLight--;
            SetLastLight(fromLight);

            mState = EState_Up;
            mTimer = UP_START_FRAMES;
            mLight = fromLight;
            mLightEnd = toLight;
        }
    } else {
        if (to == from && 0.0f == to) {
            SetLastLight(-1);
        } else {
            SetLastLight(fromLight);
        }

        mState = EState_Wait;
        mTimer = DOWN_END_FRAMES;

        if (to > 0.0f) {
            mLightEnd = toLight;
            mpLights[toLight]->ChangeState(RPBoxLifeRingLight::EState_Blink,
                                           FALSE);
        } else {
            mLightEnd = -1;
        }

        if (to != from || 0.0f != to) {
            // Sound only when less than half of the lights stay on
            if (mLightEnd + 1 < LIGHT_MAX * 0.5f && mLightEnd != fromLight) {
                PlayDownSound();
            }

            for (int i = mLightEnd + 1; i <= fromLight; i++) {
                mpLights[i]->ChangeState(RPBoxLifeRingLight::EState_Off, TRUE);
            }
        }
    }
}

/**
 * @brief Keeps the ring on the screen
 *
 * @param[in,out] pPos Position on the screen, from the center
 * @param rSize Size of the ring
 * @param rHalf Half of the screen size
 * @return Whether the position changed
 */
bool RPBoxLifeRing::Clip(nw4r::math::VEC2* pPos, const nw4r::math::VEC2& rSize,
                         const nw4r::math::VEC2& rHalf) {
    // The bottom has the widest margin
    f32 left = 10.0f + -rHalf.x + 0.5f * rSize.x;
    f32 top = rHalf.y - 3.0f - 0.5f * rSize.y;
    f32 bottom = 60.0f + -rHalf.y + 0.5f * rSize.y;
    bool isClip;

    if (pPos->x > -1.0f * left) {
        pPos->x = -1.0f * left;
        isClip = true;
    } else if (pPos->x < left) {
        pPos->x = left;
        isClip = true;
    } else {
        isClip = false;
    }

    if (pPos->y > top) {
        pPos->y = top;
        isClip = true;
    } else if (pPos->y < bottom) {
        pPos->y = bottom;
        isClip = true;
    }

    return isClip;
}

/**
 * @brief Moves the ring next to a point on the screen
 *
 * @param pView View that the ring belongs to
 * @param rPos Position on the screen, from the center
 * @param offset Distance from the point to the edge of the ring. The ring is on
 * the right of the point when it is above 0, otherwise on the left.
 */
void RPBoxLifeRing::SetPos(const RPGrpView* pView, const nw4r::math::VEC2& rPos,
                           f32 offset) {
    nw4r::math::VEC2 pos = rPos;
    nw4r::math::VEC2 size;

    mpCamera = pView->GetEnableCamera();
    mCameraMtx = pView->GetEnableCamera()->GetWorldMtx();

    if (offset > 0.0f) {
        mIsRight = true;
        size.x = RIGHT_SCALE * (RING_SIZE * (1.1f * mScale));
        size.y = RIGHT_SCALE * (RING_SIZE * (1.1f * mScale));
        pos.x += offset + 0.5f * size.x;
    } else {
        mIsRight = false;
        size.x = RING_SIZE * 1.1f * mScale;
        size.y = RING_SIZE * 1.1f * mScale;
        pos.x += offset - 0.5f * size.x;
    }

    const RPGrpScreen* pScreen = pView->GetEnableScreen();
    nw4r::math::VEC2 half;
    half.x = 0.5f * pScreen->GetWidth();
    half.y = 0.5f * pScreen->GetHeight();

    mIsClip = Clip(&pos, size, half);
    pView->GetScreenToWorld(&mPos, pos);
}

/**
 * @brief Hides the ring and stops a change of the life
 *
 * @param isFade Whether to fade out. If not, the ring is gone at once.
 */
void RPBoxLifeRing::Hide(BOOL isFade) {
    mState = EState_None;

    if (isFade == TRUE) {
        if (mIsVisible) {
            mState = EState_Fade;
            mTimer = FADE_FRAMES;
        }
    } else if (mIsVisible) {
        SetVisible(false);
    }
}

/**
 * @brief Shows the ring and starts a change of the life
 *
 * @param from Old life, from 0 to 1
 * @param to New life, from 0 to 1
 */
void RPBoxLifeRing::Show(f32 from, f32 to) {
    SetAlpha(255);
    SetLife(from, to);

    if (!mIsVisible) {
        mpEffect->create();
        SetVisible(true);
    }
}

/**
 * @brief Turns the drawing of the lights on or off, but not of the base
 */
void RPBoxLifeRing::SetDraw(BOOL enable) {
    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetDraw(enable);
    }
}

void RPBoxLifeRing::Exit() {}

/**
 * @brief Hides the ring and turns all lights off
 */
void RPBoxLifeRing::Reset() {
    nw4r::math::MTX34Identity(&mCameraMtx);
    mTimer = -1;
    mState = EState_None;
    SetVisible(false);
    mIsClip = false;
    mIsRight = false;
    mIsVisible = false;

    mpEffect->forceKill();
    mpEffect->create();
    mpEffect->setDisableDraw(!mIsVisible);

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->Reset();
    }
}

/**
 * @brief Creates the effect of the base and the lights
 *
 * @param drawSceneID Scene that the effects are drawn in
 * @param side 1 for red, others are blue
 */
void RPBoxLifeRing::LoadResource(u32 drawSceneID, int side) {
    mSide = side;
    mpEffect = new RPSysEffect("Box_life_base02", drawSceneID, 0);

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i] = new RPBoxLifeRingLight();
        mpLights[i]->LoadResource(drawSceneID, side);
    }
}

/**
 * @brief Updates the effects of a change
 */
void RPBoxLifeRingLight::CalcSwitch() {
    for (u8 i = 0; i < ESwitch_Max; i++) {
        if (i == ESwitch_On) {
            f32 scale = 55.0f * mScale;
            mppSwitchEffects[i]->setScale(
                nw4r::math::VEC3(scale, scale, scale));
        } else {
            f32 scale = 50.0f * mScale;
            mppSwitchEffects[i]->setScale(
                nw4r::math::VEC3(scale, scale, scale));
        }

        if (i == ESwitch_On) {
            mppSwitchEffects[i]->setPos(mOnPos);
        } else {
            mppSwitchEffects[i]->setPos(mOffPos);
        }

        mppSwitchEffects[i]->setDisableDraw(!mIsVisible);
        mppSwitchEffects[i]->update();
    }
}

/**
 * @brief Turns the light off
 */
void RPBoxLifeRingLight::Reset() {
    mOnPos.x = 0.0f;
    mOnPos.y = 0.0f;
    mOnPos.z = 0.0f;
    mRotate.x = 0.0f;
    mRotate.y = 0.0f;
    mRotate.z = 0.0f;
    mAlpha = 255;
    mState = EState_Off;
    mScale = 1.0f;
    mIsVisible = false;
    nw4r::math::MTX34Identity(&mMtx);

    for (u8 i = 0; i < EState_EffectMax; i++) {
        mppEffects[i]->forceKill();
    }
}

/**
 * @brief Creates the effects
 *
 * @param drawSceneID Scene that the effects are drawn in
 * @param side 1 for red, others are blue
 */
void RPBoxLifeRingLight::LoadResource(u32 drawSceneID, int side) {
    mppEffects = new RPSysEffect*[EState_EffectMax];
    mppSwitchEffects = new RPSysEffect*[ESwitch_Max];

    if (side == 1) {
        EffectNames effects = RED_NAMES;
        for (int i = 0; i < EState_EffectMax; i++) {
            mppEffects[i] = new RPSysEffect(effects.names[i], drawSceneID, 0);
        }

        EffectNames switches = RED_SWITCH_NAMES;
        for (int i = 0; i < ESwitch_Max; i++) {
            mppSwitchEffects[i] =
                new RPSysEffect(switches.names[i], drawSceneID, 0);
        }
    } else {
        EffectNames effects = BLUE_NAMES;
        for (int i = 0; i < EState_EffectMax; i++) {
            mppEffects[i] = new RPSysEffect(effects.names[i], drawSceneID, 0);
        }

        EffectNames switches = BLUE_SWITCH_NAMES;
        for (int i = 0; i < ESwitch_Max; i++) {
            mppSwitchEffects[i] =
                new RPSysEffect(switches.names[i], drawSceneID, 0);
        }
    }
}
