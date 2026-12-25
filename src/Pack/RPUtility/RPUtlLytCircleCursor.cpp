#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursorCircle.h>

#include <cstring>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

// Size, scale and position of the cursor after a reset
static nw4r::math::VEC2 sDefaultSize(1000.0f, 1000.0f);
static nw4r::math::VEC2 sDefaultScale(1.0f, 1.0f);
static nw4r::math::VEC3 sDefaultTrans(100.0f, 100.0f, 0.0f);

// Not in the final game (stripped by the linker), but needed to put 1.0f before
// 1000.0f in .sdata2. The name and body are guesses.
void RPUtlLytFrameCursorCircleStripped(nw4r::math::VEC2* pScale) {
    pScale->x = 1.0f;
    pScale->y = 1.0f;
}

/**
 * @brief Loads the layout of the cursor
 *
 * @param pArchive Archive that contains cCursorCircle.arc
 */
void RPUtlLytFrameCursorCircle::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, "cCursorCircle.arc",
                                      mpAccessor);

    mpLayout = RPSysLayout::create(NULL, mpAccessor, "cCursorCircle_00.brlyt");
    mpFramePanes[0] = mpLayout->findWindow("W_cursor_00");

    if (!IsPaneMissing()) {
        mpLayout->findPane("N_cursor_00")->SetLocationAdjust(true);
    }
}

RPUtlLytFrameCursorCircle::RPUtlLytFrameCursorCircle() {
    mTargets[0].mSize.width = 0.0f;
    mTargets[0].mSize.height = 0.0f;
    mTargets[1].mSize.width = 0.0f;
    mTargets[1].mSize.height = 0.0f;
    mTargets[2].mSize.width = 0.0f;
    mTargets[2].mSize.height = 0.0f;
    mCurrent.mSize.width = 0.0f;
    mCurrent.mSize.height = 0.0f;
}

/**
 * @brief Turns the cursor off and forgets its targets
 */
void RPUtlLytFrameCursorCircle::Reset() {
    if (IsPaneMissing()) {
        return;
    }

    SetEnable(false);
    SetFrame(0);

    mCurrent.mSize.width = sDefaultSize.x;
    mCurrent.mSize.height = sDefaultSize.y;
    mCurrent.mScale.x = sDefaultScale.x;
    mCurrent.mScale.y = sDefaultScale.y;
    mCurrent.mTrans.x = sDefaultTrans.x;
    mCurrent.mTrans.y = sDefaultTrans.y;
    mCurrent.mTrans.z = sDefaultTrans.z;
    mPulseFrame = 0;
    mPulseEnd = 35;
    mPrevEnable = 0;
    mFadeEnable = 1;

    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "?????");
    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "?????");

    mState = EState_Steady;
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

/**
 * @brief Updates the state after the cursor was turned on or off, and then the
 * layout
 */
void RPUtlLytFrameCursorCircle::Calc() {
    if (IsPaneMissing()) {
        return;
    }

    if (mFadeEnable == 1) {
        if (mPrevEnable == 1 && mEnable == 0) {
            mState = EState_FadeOut;
            mTimer = 0;
        } else if (mEnable == 1 && mPrevEnable == 0) {
            mState = EState_FadeIn;
            mTimer = 0;
        }
    }

    if (mEnable == 1 || mState == EState_FadeOut ||
        mState == EState_FadeIn) {
        UpdateFrame(mFrame);
    }

    mpLayout->calc();
    mPrevEnable = mEnable;
}

/**
 * @brief Draws the cursor while it is on, and in EState_Appear, the state after
 * it was turned off
 */
void RPUtlLytFrameCursorCircle::Draw() {
    if (IsPaneMissing()) {
        return;
    }

    if (mEnable == 1 || mState == EState_FadeOut) {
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

//! Tests whether a target has the name of a pane
static inline bool IsSamePane(const RPUtlLytFrameCursor::Target& rCur,
                               const nw4r::lyt::Pane* pPane) {
    RPUtlLytFrameCursor::Target next;
    next.mSize.width = 0.0f;
    next.mSize.height = 0.0f;
    next.Set(pPane);
    return std::strcmp(pPane->GetName(), rCur.mName) == 0;
}

static inline bool IsTargetValid(const RPUtlLytFrameCursor::Target& rTarget) {
    RPUtlLytFrameCursor::Target target = rTarget;
    return target.mIsValid;
}

/**
 * @brief Puts the cursor around a pane
 * @details Target 1 is the current one and target 0 the one before it. Target 2
 * becomes the current one when EState_Disappear ends.
 *
 * @param pPane New target
 */
void RPUtlLytFrameCursorCircle::SetTarget(const nw4r::lyt::Pane* pPane) {
    if (IsPaneMissing()) {
        return;
    }
    Target x1;
    Target x2;
    x1.mSize.width = 0.0f;
    x1.mSize.height = 0.0f;
    x2.mSize.width = 0.0f;
    x2.mSize.height = 0.0f;
    x1.mIsValid = false;
    x2.mIsValid = false;

    if (mEnable != 1 && mState != EState_FadeOut) {
        return;
    }

    if (mFadeEnable == 1) {
        // The cursor was turned off: stay at the old target
        Target cur = GetTarget(1);
        if (cur.mIsValid && mState == EState_FadeOut) {
            mTargets[2].Set(pPane);
            Target prev = GetTarget(1);
            mCurrent.Copy(prev);
            return;
        }

        // A different pane: remember the old target
        Target cur2 = GetTarget(1);
        if (cur2.mIsValid) {
            if (!IsSamePane(mTargets[1], pPane)) {
                mTimer = 0;
                Target old = GetTarget(1);
                mTargets[0].Copy(old);
                mTargets[1].Set(pPane);
                Target from = GetTarget(0);
                mCurrent.Copy(from);
                mState = EState_Steady;
                return;
            }
        }

        // The same pane, or the first one: follow it
        if (mState == EState_Steady) {
            mTargets[1].Set(pPane);
            if (mTimer > 0) {
                if (IsTargetValid(mTargets[0])) {
                    mCurrent = mTargets[0];
                    return;
                }
            }
            mCurrent = mTargets[1];
            return;
        }

        // The cursor was just turned on: go straight to the pane
        Target cur3 = GetTarget(1);
        if (cur3.mIsValid && mState == EState_FadeIn) {
            mCurrent.Set(pPane);
            mTargets[1].Set(pPane);
            mTargets[2].Set(pPane);
            return;
        }
    }

    mCurrent.Set(pPane);
}

/**
 * @brief Moves a window pane to the current target and gives it the same size
 *
 * @param idx Index of the window pane
 */
void RPUtlLytFrameCursorCircle::UpdateFrame(int idx) {
    nw4r::math::VEC3 pos;
    nw4r::math::VEC2 scale;
    nw4r::lyt::Size size;
    nw4r::math::VEC2 base;

    // Count up to half of unk248 and back to 0
    if (++mPulseFrame < 0 || mPulseFrame > mPulseEnd) {
        mPulseFrame = 0;
    }

    int half = mPulseEnd / 2;
    int count = mPulseFrame;
    if (count > half) {
        count = mPulseEnd - count;
    }

    // Unused here, but the original still converts both values to float.
    f32 rate = static_cast<f32>(count) / half;
    (void)rate;

    if (mFadeEnable == 1) {
        mpFramePanes[idx]->SetAlpha(CalcAlpha());
    }

    // Shift the position by half of the target's size if the base position of
    // the target is not the center (0 is left or top, 1 is center)
    mCurrent.mTrans.z = -30.0f;
    pos = mCurrent.mTrans;
    scale.x = mpFramePanes[idx]->GetScale().x;
    scale.y = mpFramePanes[idx]->GetScale().y;

    if (mCurrent.mAlignH == 0) {
        pos.x = mCurrent.mTrans.x +
                -(mCurrent.mSize.width / 2.0f * mCurrent.mScale.x) / scale.x;
    } else if (mCurrent.mAlignH == 1) {
        base.x = mCurrent.mTrans.x;
    } else {
        pos.x = mCurrent.mTrans.x +
                (mCurrent.mSize.width / 2.0f * mCurrent.mScale.x) / scale.x;
    }

    if (mCurrent.mAlignV == 0) {
        pos.y = mCurrent.mTrans.y +
                -(mCurrent.mSize.height / 2.0f * mCurrent.mScale.y) / scale.y;
    } else if (mCurrent.mAlignV == 1) {
        base.y = mCurrent.mTrans.y;
    } else {
        pos.y = mCurrent.mTrans.y +
                (mCurrent.mSize.height / 2.0f * mCurrent.mScale.y) / scale.y;
    }

    mpFramePanes[idx]->SetTranslate(pos);

    // Same size as the target on the screen
    size = mpFramePanes[idx]->GetSize();
    size.width = mCurrent.mSize.width * mCurrent.mScale.x / scale.x;
    size.height = mCurrent.mSize.height * mCurrent.mScale.y / scale.y;
    mpFramePanes[idx]->SetSize(size);
}

//! Gets the alpha of a fade at num of den frames
static inline u8 CalcFade(int num, int den) {
    u8 max = 255;
    int d = den;
    return max * (static_cast<f32>(num) / d);
}

/**
 * @brief Gets the alpha of the cursor and moves on to the next state
 * @details The fades take 0 frames: mTimer is always 0 here. So the alpha is
 * always 255, and EState_Appear and EState_Disappear end at once.
 */
u8 RPUtlLytFrameCursorCircle::CalcAlpha() {
    if (mState == EState_Steady) {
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

    if (mState == EState_FadeOut) {
        u8 alpha = 255;

        if (mTimer > 0) {
            int den = 0;
            alpha = CalcFade(mTimer, den);
            mTimer--;
        } else {
            mState = EState_Steady;
            mFadeEnable = 1;
            mTargets[0].mIsValid = false;
            std::strcpy(mTargets[0].mName, "?????");
            mTargets[1].mIsValid = false;
            std::strcpy(mTargets[1].mName, "?????");
        }

        return alpha;
    }

    if (mState == EState_FadeIn) {
        u8 alpha = 255;

        if (mTimer < 0) {
            int den = 0;
            alpha = CalcFade(mTimer, den);
            mTimer++;
        } else {
            mState = EState_Steady;
            mTimer = 0;
            Target target = mTargets[2];
            mTargets[1].Copy(target);
        }

        return alpha;
    }

    return 255;
}

// Not in the final game (stripped by the linker), but needed to order the
// constants. The body is that of RPUtlLytFrameCursor::GetTargetScreenPos.
EGG::Vector2f RPUtlLytFrameCursorCircle::GetTargetScreenPos() {
    EGG::Vector2f pos(0.0f, 0.0f);

    Target target = mTargets[1];
    if (target.mIsValid) {
        pos.x = mTargets[1].mTrans.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
        pos.y = mTargets[1].mTrans.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    }

    return pos;
}
