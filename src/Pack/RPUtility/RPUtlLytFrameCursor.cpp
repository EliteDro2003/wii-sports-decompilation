#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <cstring>

extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

// Values of the current target before there is one
static nw4r::math::VEC2 sDefaultSize(1000.0f, 1000.0f);
static nw4r::math::VEC2 sDefaultScale(1.0f, 1.0f);
static nw4r::math::VEC3 sDefaultTrans(100.0f, 100.0f, 0.0f);

// Not in the final game (stripped by the linker), but needed to put 1.0f before
// 1000.0f in .sdata2. The name and body are guesses.
void RPUtlLytFrameCursorStripped(nw4r::math::VEC2* pScale) {
    pScale->x = 1.0f;
    pScale->y = 1.0f;
}

//! Panes of the corners for each kind of frame, in the order TL, TR, BL, BR
const char* sTargetPaneNames[] = {
    "P_cPadCuTL_00", "P_cPadCuTR_00", "P_cPadCuBL_00", "P_cPadCuBR_00",
    "P_cPadCuTL_01", "P_cPadCuTR_01", "P_cPadCuBL_01", "P_cPadCuBR_01",
    "P_cPadCuTL_02", "P_cPadCuTR_02", "P_cPadCuBL_02", "P_cPadCuBR_02",
};

/**
 * @brief Whether the layout is not loaded, or lacks one of the frames
 */
inline bool RPUtlLytFrameCursor::IsPaneMissing() const {
    for (int i = 0; i < 3; i++) {
        if (mpFramePanes[i] == NULL) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Creates the layout of the cursor in the current heap
 *
 * @param pArchive Archive that holds the archive of the cursor
 */
void RPUtlLytFrameCursor::Load(EGG::Archive* pArchive) {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_HealthPack) {
        RPUtlLayoutSimpleBaseMountArchive(pArchive, "HealthCPadCursor.arc",
                                          mpAccessor);
    } else {
        RPUtlLayoutSimpleBaseMountArchive(pArchive, "cPadCursor.arc",
                                          mpAccessor);
    }

    mpLayout = RPSysLayout::create(NULL, mpAccessor, "cPadCursor_00.brlyt");
    mpFramePanes[0] = mpLayout->findPane("N_cPadCursor_00");
    mpFramePanes[1] = mpLayout->findPane("N_cPadCursor_01");
    mpFramePanes[2] = mpLayout->findPane("N_cPadCursor_02");

    if (!IsPaneMissing()) {
        mpFramePanes[0]->SetLocationAdjust(true);
        mpFramePanes[1]->SetLocationAdjust(true);
        mpFramePanes[2]->SetLocationAdjust(true);
    }
}

/**
 * @brief Creates a cursor without a layout, which shows nothing until Load
 */
RPUtlLytFrameCursor::RPUtlLytFrameCursor() {
    mTargets[0].mSize.width = 0.0f;
    mTargets[0].mSize.height = 0.0f;
    mTargets[1].mSize.width = 0.0f;
    mTargets[1].mSize.height = 0.0f;
    mTargets[2].mSize.width = 0.0f;
    mTargets[2].mSize.height = 0.0f;
    mCurrent.mSize.width = 0.0f;
    mCurrent.mSize.height = 0.0f;
    mpFramePanes[0] = NULL;
    mpFramePanes[1] = NULL;
    mpFramePanes[2] = NULL;
}

/**
 * @brief Creates the layout of the cursor in a heap
 *
 * @param pArchive Archive that holds the archive of the cursor
 * @param pHeap Heap for the layout
 */
void RPUtlLytFrameCursor::Load(EGG::Archive* pArchive, EGG::Heap* pHeap) {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_HealthPack) {
        RPUtlLayoutSimpleBaseMountArchive(pArchive, "HealthCPadCursor.arc",
                                          mpAccessor);
    } else {
        RPUtlLayoutSimpleBaseMountArchive(pArchive, "cPadCursor.arc",
                                          mpAccessor);
    }

    mpLayout = RPSysLayout::create(pHeap, mpAccessor, "cPadCursor_00.brlyt");
    mpFramePanes[0] = mpLayout->findPane("N_cPadCursor_00");
    mpFramePanes[1] = mpLayout->findPane("N_cPadCursor_01");
    mpFramePanes[2] = mpLayout->findPane("N_cPadCursor_02");

    if (!IsPaneMissing()) {
        mpFramePanes[0]->SetLocationAdjust(true);
        mpFramePanes[1]->SetLocationAdjust(true);
        mpFramePanes[2]->SetLocationAdjust(true);
    }
}

/**
 * @brief Turns the cursor off at once and forgets the targets
 */
void RPUtlLytFrameCursor::Reset() {
    if (IsPaneMissing()) {
        return;
    }

    SetEnable(false);
    SetFrame(0);

    mCurrent.mSize.width = sDefaultSize.x;
    mCurrent.mSize.height = sDefaultSize.y;
    mCurrent.mScale = sDefaultScale;
    mCurrent.mTrans = sDefaultTrans;
    mPulseFrame = 0;
    mPulseEnd = 35;
    mPrevEnable = 0;
    mFadeEnable = 1;

    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "");
    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "");

    mState = EState_Steady;
    mTimer = 0;
    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "");

    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "");
    mTargets[2].mIsValid = false;
    std::strcpy(mTargets[2].mName, "");
}

/**
 * @brief Starts the fades, moves the frame and updates the layout
 */
void RPUtlLytFrameCursor::Calc() {
    if (IsPaneMissing()) {
        return;
    }

    if (mFadeEnable == 1) {
        if (mPrevEnable == 1 && mEnable == 0) {
            mState = EState_FadeOut;
            mTimer = 60;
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
 * @brief Draws the frame while it is on or fades out
 */
void RPUtlLytFrameCursor::Draw() {
    if (IsPaneMissing()) {
        return;
    }

    if (mEnable == 1 || mState == EState_FadeOut) {
        mpLayout->draw();
    }
}

/**
 * @brief Turns the cursor on or off, the fade starts in the next Calc
 */
void RPUtlLytFrameCursor::SetEnable(bool enable) {
    if (IsPaneMissing()) {
        return;
    }

    if (enable == true) {
        mEnable = 1;
    } else {
        mEnable = 0;
    }
}

bool RPUtlLytFrameCursor::IsEnable() const {
    return mEnable == 1;
}

/**
 * @brief Selects the kind of frame
 *
 * @param idx Number of the pane N_cPadCursor_00 to N_cPadCursor_02
 */
void RPUtlLytFrameCursor::SetFrame(int idx) {
    mFrame = idx;
    mpFramePanes[0]->SetVisible(false);
    mpFramePanes[1]->SetVisible(false);
    mpFramePanes[2]->SetVisible(false);
    mpFramePanes[mFrame]->SetVisible(true);
}

/**
 * @brief Compares the names of the target and a pane
 */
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
 * @brief Sets the pane that the frame surrounds
 * @details Does nothing while the cursor is off. When the pane changes, the
 * frame stays at the old one for this call, and a running fade-in ends. The
 * next call moves the frame.
 */
void RPUtlLytFrameCursor::SetTarget(const nw4r::lyt::Pane* pPane) {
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
        // While it fades out, the frame stays at the last target
        Target cur = GetTarget(1);
        if (cur.mIsValid && mState == EState_FadeOut) {
            mTargets[2].Set(pPane);
            Target prev = GetTarget(1);
            mCurrent.Copy(prev);
            return;
        }

        // Another pane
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

        if (mState == EState_Steady) {
            mTargets[1].Set(pPane);
            // Never true: the timer is 0 in this state
            if (mTimer > 0) {
                if (IsTargetValid(mTargets[0])) {
                    mCurrent = mTargets[0];
                    return;
                }
            }
            mCurrent = mTargets[1];
            return;
        }

        // The same pane during the fade-in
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
 * @brief Moves the corners to the target and sets their alpha
 * @details The corners move from 2 units inside to 2 units outside of the
 * target and back in 36 frames.
 *
 * @param idx Kind of frame, see SetFrame
 */
void RPUtlLytFrameCursor::UpdateFrame(int idx) {
    if (++mPulseFrame < 0 || mPulseFrame > mPulseEnd) {
        mPulseFrame = 0;
    }

    // Goes up to half of the pulse and down again
    int half = mPulseEnd / 2;
    int count = mPulseFrame;
    if (count > half) {
        count = mPulseEnd - count;
    }

    f32 offset =
        2.0f * (FRAME_AMPLITUDE * (static_cast<f32>(count) / half)) +
        -FRAME_AMPLITUDE;

    nw4r::math::VEC3 pos;
    // Center of the target
    nw4r::math::VEC2 base;
    if (mCurrent.mAlignH == 0) {
        base.x = mCurrent.mSize.width / 2.0f * mCurrent.mScale.x +
                 mCurrent.mTrans.x;
    } else if (mCurrent.mAlignH == 1) {
        base.x = mCurrent.mTrans.x;
    } else {
        base.x = mCurrent.mTrans.x +
                 -(mCurrent.mSize.width / 2.0f * mCurrent.mScale.x);
    }

    if (mCurrent.mAlignV == 0) {
        base.y = mCurrent.mTrans.y +
                 -(mCurrent.mSize.height / 2.0f * mCurrent.mScale.y);
    } else if (mCurrent.mAlignV == 1) {
        base.y = mCurrent.mTrans.y;
    } else {
        base.y = mCurrent.mSize.height / 2.0f * mCurrent.mScale.y +
                 mCurrent.mTrans.y;
    }

    for (int i = 0; i < 4; i++) {
        nw4r::lyt::Pane* pPane =
            mpLayout->findPane(sTargetPaneNames[idx * 4 + i]);

        if (mFadeEnable == 1) {
            pPane->SetAlpha(CalcAlpha());
        }

        if (i % 2 == 0) {
            pos.x = base.x + -(mCurrent.mSize.width / 2.0f * mCurrent.mScale.x +
                               offset);
        } else {
            pos.x = base.x + (mCurrent.mSize.width / 2.0f * mCurrent.mScale.x +
                              offset);
        }

        if (i / 2 == 0) {
            pos.y = base.y + (mCurrent.mSize.height / 2.0f * mCurrent.mScale.y +
                              offset);
        } else {
            pos.y =
                base.y +
                -(mCurrent.mSize.height / 2.0f * mCurrent.mScale.y + offset);
        }

        pos.z = 0.0f;
        pPane->SetTranslate(pos);
    }
}

/**
 * @brief Gets the alpha of a fade: 255 * num / den
 */
static inline u8 CalcFade(int num, int den) {
    u8 max = 255;
    int d = den;
    return max * (static_cast<f32>(num) / d);
}

/**
 * @brief Gets the alpha of a corner and advances the fade
 * @details This runs for each of the four corners, so the fade-out takes 15
 * frames and the fade-in 30, and the corners differ a little.
 */
u8 RPUtlLytFrameCursor::CalcAlpha() {
    if (mState == EState_Steady) {
        u8 alpha = 255;

        // Never true: the timer is 0 in this state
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
            alpha = CalcFade(mTimer, 60);
            mTimer--;
        } else {
            mState = EState_Steady;
            mFadeEnable = 1;
            mTargets[0].mIsValid = false;
            std::strcpy(mTargets[0].mName, "");
            mTargets[1].mIsValid = false;
            std::strcpy(mTargets[1].mName, "");
        }

        return alpha;
    }

    if (mState == EState_FadeIn) {
        u8 alpha = 255;

        if (mTimer < 120) {
            alpha = CalcFade(mTimer, 120);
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

/**
 * @brief Gets the place of the target, for the panning of its sound
 *
 * @return -1 to 1 on both axes (0 is the center), or 0 without a target
 */
EGG::Vector2f RPUtlLytFrameCursor::GetTargetScreenPos() {
    EGG::Vector2f pos(0.0f, 0.0f);

    Target target = mTargets[1];
    if (target.mIsValid) {
        pos.x = mTargets[1].mTrans.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
        pos.y = mTargets[1].mTrans.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    }

    return pos;
}

const f32 RPUtlLytFrameCursor::FRAME_AMPLITUDE = 2.0f;
