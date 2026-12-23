#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLifeRing.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound.h>

#include <nw4r/math.h>

// NOTE: The names of the inline functions and the static variables are
// guesses.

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

inline void RPBoxLifeRingLight::CalcState() {
    u8 i = mState;

    if (mState == EState_Off) {
        return;
    }

    f32 scale = 110.0f * mScale;

    mppEffects[i]->setScale(nw4r::math::VEC3(scale, scale, scale));
    mppEffects[i]->setParticleRotate(mRotate);
    mppEffects[i]->setMtx(mMtx);
    mppEffects[i]->setColor(255, 255, 255, mAlpha);
    mppEffects[i]->setDisableDraw(!(mIsVisible * (mState == i)));
    mppEffects[i]->update();
}

// NOTE: Guessed helper, the registers of the second alpha loop in Calc need it
static inline void SetLightsAlpha(RPBoxLifeRingLight** ppLights, u8 alpha) {
    for (int i = 0; i < RPBoxLifeRing::LIGHT_MAX; i++) {
        ppLights[i]->SetAlpha(alpha);
    }
}

// NOTE: Guessed helper, the register of the alpha in Calc needs it
static inline u8 GetFadeAlpha(int timer) {
    return timer * 255 / 25;
}

inline void RPBoxLifeRing::SetAlpha(u8 alpha) {
    mpEffect->setColor(alpha);
    SetLightsAlpha(mpLights, alpha);
}

inline void RPBoxLifeRing::SetVisible(bool visible) {
    mIsVisible = visible;
    mpEffect->setDisableDraw(!mIsVisible);

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetVisible(visible);
    }
}

inline void RPBoxLifeRing::SetLightNum(s8 last) {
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

inline void RPBoxLifeRing::PlayDownSound() {
    switch (mSound) {
    case ESound_0: {
        if (mSide == 0) {
            if (mIsRight) {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(1);
            } else {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(3);
            }
        } else {
            if (mIsRight) {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(0);
            } else {
                RPBoxScene::GetInstance()->GetSound()->PlayRingSe(4);
            }
        }
        break;
    }

    case ESound_1: {
        if (mIsRight) {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(2);
        } else {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(5);
        }
        break;
    }

    case ESound_None: {
        break;
    }

    case ESound_3: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(0);
        break;
    }

    case ESound_4: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(1);
        break;
    }
    }
}

inline s8 RPBoxLifeRing::GetLightIndex(f32 life) {
    f32 light = 10.0f * life;
    s8 index = static_cast<int>(light);

    if (light == static_cast<int>(light) && index > 0) {
        index = index - 1;
    }

    if (index >= LIGHT_MAX) {
        index = LIGHT_MAX - 1;
    }

    return index;
}

// TODO: Not matching. In the loop of the fade, the counter and the light
// pointer have each other's register (6 instructions). Tried: SetAlpha in one
// or both branches, SetLightsAlpha in both, a shared or separate counter, the
// alpha as u8, int or function local, the branches swapped, a light local,
// getters and enum casts, and other forms of the loops and of the two helpers
// (about 200 forms, and three runs of match.py permute). A do loop that steps
// its own pointer, declared after the counter, gives the right registers, but
// it starts at mpLights and not at this.
// None better, about 650 combinations: typed getters for the lights, the switch
// effects, mpEffect and mTimer, with int, s32 or u32 counters in all loops, u8,
// int or u32 for the alpha, the fade loop in a second helper or a member, and the
// whole fade or the last loops in an inline member.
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
        if (mTimer > 0) {
            u8 alpha = GetFadeAlpha(mTimer);
            mpEffect->setColor(alpha);
            for (int i = 0; i < LIGHT_MAX; i++) {
                mpLights[i]->SetAlpha(alpha);
            }
        } else {
            SetAlpha(255);
            SetVisible(false);
            mState = EState_None;
        }
        break;
    }
    }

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
            scale = 0.85f * mScale;
            f32 size = 110.0f * scale;
            mpEffect->setScale(nw4r::math::VEC3(size, size, size));
        } else {
            scale = mScale;
            f32 size = 110.0f * scale;
            mpEffect->setScale(nw4r::math::VEC3(size, size, size));
        }

        mpEffect->update();
    }

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetScale(scale);

        nw4r::math::VEC3 rotate(0.0f, 0.0f, 360.0f - 36.0f * i - 18.0f);
        rotate.z *= 0.017453292f;

        mtx._03 = mPos.x;
        mtx._13 = mPos.y;
        mtx._23 = mPos.z;
        mpLights[i]->SetRotate(rotate);

        nw4r::math::VEC3 offPos(
            110.0f * (scale * (0.185f * nw4r::math::SinRad(rotate.z))),
            110.0f * (scale * (0.185f * nw4r::math::CosRad(rotate.z))), 0.0f);
        nw4r::math::VEC3 onPos(
            110.0f * (scale * (0.25f * nw4r::math::SinRad(rotate.z))),
            110.0f * (scale * (0.25f * nw4r::math::CosRad(rotate.z))), 0.0f);

        mpLights[i]->SetMtx(mtx);

        nw4r::math::VEC3TransformNormal(&offPos, &mCameraMtx, &offPos);
        nw4r::math::VEC3TransformNormal(&onPos, &mCameraMtx, &onPos);

        mpLights[i]->SetSwitchPos(mPos + onPos, mPos + offPos);
    }

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->CalcState();
    }

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->CalcSwitch();
    }
}

void RPBoxLifeRing::CalcUp() {
    if (mTimer != 0) {
        return;
    }

    if (mLight >= 0) {
        mpLights[mLight]->ChangeState(RPBoxLifeRingLight::EState_On, TRUE);
    }

    mLight++;

    switch (mSound) {
    case ESound_0: {
        if (mIsRight) {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(6);
        } else {
            RPBoxScene::GetInstance()->GetSound()->PlayRingSe(7);
        }
        break;
    }

    case ESound_1: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(8);
        break;
    }

    case ESound_None: {
        break;
    }

    case ESound_3: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(6);
        break;
    }

    case ESound_4: {
        RPBoxScene::GetInstance()->GetSound()->PlayRingSe(7);
        break;
    }
    }

    if (mLight > mLightEnd) {
        mState = EState_Wait;
        mTimer = 30;
    } else {
        mTimer = 10;
    }
}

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
        mTimer = 16;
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

void RPBoxLifeRing::SetLife(f32 from, f32 to) {
    s8 fromLight = GetLightIndex(from);
    s8 toLight = GetLightIndex(to);

    if (from < to) {
        if (mState != EState_Up) {
            fromLight--;
            SetLightNum(fromLight);

            mState = EState_Up;
            mTimer = 12;
            mLight = fromLight;
            mLightEnd = toLight;
        }
    } else {
        if (to == from && 0.0f == to) {
            SetLightNum(-1);
        } else {
            SetLightNum(fromLight);
        }

        mState = EState_Wait;
        mTimer = 16;

        if (to > 0.0f) {
            mLightEnd = toLight;
            mpLights[toLight]->ChangeState(RPBoxLifeRingLight::EState_Blink,
                                           FALSE);
        } else {
            mLightEnd = -1;
        }

        if (to != from || 0.0f != to) {
            if (mLightEnd + 1 < LIGHT_MAX * 0.5f && mLightEnd != fromLight) {
                PlayDownSound();
            }

            for (int i = mLightEnd + 1; i <= fromLight; i++) {
                mpLights[i]->ChangeState(RPBoxLifeRingLight::EState_Off, TRUE);
            }
        }
    }
}

bool RPBoxLifeRing::Clip(nw4r::math::VEC2* pPos, const nw4r::math::VEC2& rSize,
                         const nw4r::math::VEC2& rHalf) {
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

void RPBoxLifeRing::SetPos(const RPGrpView* pView, const nw4r::math::VEC2& rPos,
                           f32 offset) {
    nw4r::math::VEC2 pos = rPos;
    nw4r::math::VEC2 size;

    mpCamera = pView->GetEnableCamera();
    mCameraMtx = pView->GetEnableCamera()->GetWorldMtx();

    if (offset > 0.0f) {
        mIsRight = true;
        size.x = 0.85f * (110.0f * (1.1f * mScale));
        size.y = 0.85f * (110.0f * (1.1f * mScale));
        pos.x += offset + 0.5f * size.x;
    } else {
        mIsRight = false;
        size.x = 110.0f * 1.1f * mScale;
        size.y = 110.0f * 1.1f * mScale;
        pos.x += offset - 0.5f * size.x;
    }

    const RPGrpScreen* pScreen = pView->GetEnableScreen();
    nw4r::math::VEC2 half;
    half.x = 0.5f * pScreen->GetWidth();
    half.y = 0.5f * pScreen->GetHeight();

    mIsClip = Clip(&pos, size, half);
    pView->GetScreenToWorld(&mPos, pos);
}

void RPBoxLifeRing::Hide(BOOL isFade) {
    mState = EState_None;

    if (isFade == TRUE) {
        if (mIsVisible) {
            mState = EState_Fade;
            mTimer = 25;
        }
    } else if (mIsVisible) {
        SetVisible(false);
    }
}

void RPBoxLifeRing::Show(f32 from, f32 to) {
    SetAlpha(255);
    SetLife(from, to);

    if (!mIsVisible) {
        mpEffect->create();
        SetVisible(true);
    }
}

void RPBoxLifeRing::SetDraw(BOOL enable) {
    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i]->SetDraw(enable);
    }
}

void RPBoxLifeRing::Exit() {}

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

void RPBoxLifeRing::LoadResource(u32 drawSceneID, int side) {
    mSide = side;
    mpEffect = new RPSysEffect("Box_life_base02", drawSceneID, 0);

    for (int i = 0; i < LIGHT_MAX; i++) {
        mpLights[i] = new RPBoxLifeRingLight();
        mpLights[i]->LoadResource(drawSceneID, side);
    }
}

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
