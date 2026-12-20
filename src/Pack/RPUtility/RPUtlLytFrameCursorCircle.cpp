#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursorCircle.h>

#include <cstring>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor);

static nw4r::math::VEC2 sDefaultVec2A(1000.0f, 1000.0f);
static nw4r::math::VEC2 sDefaultVec2B(1.0f, 1.0f);
static nw4r::math::VEC3 sDefaultVec3(100.0f, 100.0f, 0.0f);

void RPUtlLytFrameCursorCircle::Load(EGG::Archive* pArchive) {
    fn_801C4034(pArchive, "cCursorCircle.arc", mpAccessor);

    mpLayout = RPSysLayout::create(NULL, mpAccessor, "cCursorCircle_00.brlyt");
    mpFramePanes[0] = mpLayout->findWindow("W_cursor_00");

    if (!IsPaneMissing()) {
        mpLayout->findPane("N_cursor_00")->SetLocationAdjust(true);
    }
}

RPUtlLytFrameCursorCircle::RPUtlLytFrameCursorCircle() {
    mTargets[0].unk68 = 0.0f;
    mTargets[0].unk6C = 0.0f;
    mTargets[1].unk68 = 0.0f;
    mTargets[1].unk6C = 0.0f;
    mTargets[2].unk68 = 0.0f;
    mTargets[2].unk6C = 0.0f;
    mCurrent.unk68 = 0.0f;
    mCurrent.unk6C = 0.0f;
}

void RPUtlLytFrameCursorCircle::Reset() {
    if (IsPaneMissing()) {
        return;
    }

    SetEnable(false);
    SetFrame(0);

    mCurrent.unk68 = sDefaultVec2A.x;
    mCurrent.unk6C = sDefaultVec2A.y;
    mCurrent.unk70.unk0 = sDefaultVec2B.x;
    mCurrent.unk70.unk4 = sDefaultVec2B.y;
    mCurrent.unk70.x = sDefaultVec3.x;
    mCurrent.unk70.y = sDefaultVec3.y;
    mCurrent.unk70.unk10 = sDefaultVec3.z;
    unk244 = 0;
    unk248 = 35;
    mPrevEnable = 0;
    unk14 = 1;

    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "?????");
    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "?????");

    mState = EState_1;
    mTimer = 0;
    nw4r::ut::Color color;
    color.Set(255, 255, 255, 255);
    mpFramePanes[0]->SetVtxColor(0, color);

    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "?????");
    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "?????");
    mTargets[2].mIsValid = false;
    std::strcpy(mTargets[2].mName, "?????");
}

void RPUtlLytFrameCursorCircle::Calc() {
    if (IsPaneMissing()) {
        return;
    }

    if (unk14 == 1) {
        if (mPrevEnable == 1 && mEnable == 0) {
            mState = EState_Appear;
            mTimer = 0;
        } else if (mEnable == 1 && mPrevEnable == 0) {
            mState = EState_Disappear;
            mTimer = 0;
        }
    }

    if (mEnable == 1 || mState == EState_Appear ||
        mState == EState_Disappear) {
        UpdateFrame(mFrame);
    }

    mpLayout->calc();
    mPrevEnable = mEnable;
}

void RPUtlLytFrameCursorCircle::Draw() {
    if (IsPaneMissing()) {
        return;
    }

    if (mEnable == 1 || mState == EState_Appear) {
        mpLayout->draw();
    }
}

void RPUtlLytFrameCursorCircle::SetEnable(bool enable) {
    if (enable == true) {
        mEnable = 1;
    } else {
        mEnable = 0;
    }
}

void RPUtlLytFrameCursorCircle::UpdateFrame(int idx) {
    nw4r::math::VEC3 pos;
    nw4r::math::VEC2 scale;
    nw4r::lyt::Size size;
    nw4r::math::VEC2 base;

    if (++unk244 < 0 || unk244 > unk248) {
        unk244 = 0;
    }

    int half = unk248 / 2;
    int count = unk244;
    if (count > half) {
        count = unk248 - count;
    }

    // Unused here, but the original still converts both values to float.
    f32 offset = 2.0f * (2.0f * (static_cast<f32>(count) / half)) + -2.0f;
    (void)offset;

    if (unk14 == 1) {
        mpFramePanes[idx]->SetAlpha(CalcAlpha());
    }

    mCurrent.unk70.unk10 = -30.0f;
    // The original copies x, y and unk10 as one VEC3, so they are likely a
    // single VEC3 member in the real Target type.
    pos = *reinterpret_cast<nw4r::math::VEC3*>(&mCurrent.unk70.x);
    scale.x = mpFramePanes[idx]->GetScale().x;
    scale.y = mpFramePanes[idx]->GetScale().y;

    if (mCurrent.unk84 == 0) {
        pos.x = mCurrent.unk70.x +
                -(mCurrent.unk68 / 2.0f * mCurrent.unk70.unk0) / scale.x;
    } else if (mCurrent.unk84 == 1) {
        base.x = mCurrent.unk70.x;
    } else {
        pos.x = mCurrent.unk70.x +
                (mCurrent.unk68 / 2.0f * mCurrent.unk70.unk0) / scale.x;
    }

    if (mCurrent.unk85 == 0) {
        pos.y = mCurrent.unk70.y +
                -(mCurrent.unk6C / 2.0f * mCurrent.unk70.unk4) / scale.y;
    } else if (mCurrent.unk85 == 1) {
        base.y = mCurrent.unk70.y;
    } else {
        pos.y = mCurrent.unk70.y +
                (mCurrent.unk6C / 2.0f * mCurrent.unk70.unk4) / scale.y;
    }

    mpFramePanes[idx]->SetTranslate(pos);

    size = mpFramePanes[idx]->GetSize();
    size.width = mCurrent.unk68 * mCurrent.unk70.unk0 / scale.x;
    size.height = mCurrent.unk6C * mCurrent.unk70.unk4 / scale.y;
    mpFramePanes[idx]->SetSize(size);
}

static inline u8 CalcFade(int num, int den) {
    u8 max = 255;
    int d = den;
    return max * (static_cast<f32>(num) / d);
}

u8 RPUtlLytFrameCursorCircle::CalcAlpha() {
    if (mState == EState_1) {
        u8 alpha = 255;

        if (mTimer > 0) {
            f32 t = static_cast<f32>(mTimer);
            int n = static_cast<int>(t > 0.0f ? t : -t);
            int den = 0;
            alpha = CalcFade(n, den);
            mTimer--;
        }

        return alpha;
    }

    if (mState == EState_Appear) {
        u8 alpha = 255;

        if (mTimer > 0) {
            int den = 0;
            alpha = CalcFade(mTimer, den);
            mTimer--;
        } else {
            mState = EState_1;
            unk14 = 1;
            mTargets[0].mIsValid = false;
            std::strcpy(mTargets[0].mName, "?????");
            mTargets[1].mIsValid = false;
            std::strcpy(mTargets[1].mName, "?????");
        }

        return alpha;
    }

    if (mState == EState_Disappear) {
        u8 alpha = 255;

        if (mTimer < 0) {
            int den = 0;
            alpha = CalcFade(mTimer, den);
            mTimer++;
        } else {
            mState = EState_1;
            mTimer = 0;
            Target target = mTargets[2];
            mTargets[1] = target;
        }

        return alpha;
    }

    return 255;
}
