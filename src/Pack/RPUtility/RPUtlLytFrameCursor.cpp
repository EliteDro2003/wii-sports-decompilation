#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <cstring>

extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);



static nw4r::math::VEC2 sDefaultVec2A(1000.0f, 1000.0f);
static nw4r::math::VEC2 sDefaultVec2B(1.0f, 1.0f);
static nw4r::math::VEC3 sDefaultVec3(100.0f, 100.0f, 0.0f);

// Not in the final game (stripped by the linker), but needed to put 1.0f before
// 1000.0f in .sdata2. The name and body are guesses.
void RPUtlLytFrameCursorStripped(nw4r::math::VEC2* pScale) {
    pScale->x = 1.0f;
    pScale->y = 1.0f;
}


const char* sTargetPaneNames[] = {
    "P_cPadCuTL_00", "P_cPadCuTR_00", "P_cPadCuBL_00", "P_cPadCuBR_00",
    "P_cPadCuTL_01", "P_cPadCuTR_01", "P_cPadCuBL_01", "P_cPadCuBR_01",
    "P_cPadCuTL_02", "P_cPadCuTR_02", "P_cPadCuBL_02", "P_cPadCuBR_02",
};

inline bool RPUtlLytFrameCursor::IsPaneMissing() const {
    for (int i = 0; i < 3; i++) {
        if (mpFramePanes[i] == NULL) {
            return true;
        }
    }
    return false;
}

void RPUtlLytFrameCursor::Load(EGG::Archive* pArchive) {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() == 2) {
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

void RPUtlLytFrameCursor::Load(EGG::Archive* pArchive, EGG::Heap* pHeap) {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() == 2) {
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

void RPUtlLytFrameCursor::Reset() {
    if (IsPaneMissing()) {
        return;
    }

    SetEnable(false);
    SetFrame(0);

    mCurrent.mSize.width = sDefaultVec2A.x;
    mCurrent.mSize.height = sDefaultVec2A.y;
    mCurrent.mScale = sDefaultVec2B;
    mCurrent.mTrans = sDefaultVec3;
    unk24C = 0;
    unk250 = 35;
    mPrevEnable = 0;
    unk14 = 1;

    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "");
    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "");

    mState = EState_1;
    mTimer = 0;
    mTargets[1].mIsValid = false;
    std::strcpy(mTargets[1].mName, "");

    mTargets[0].mIsValid = false;
    std::strcpy(mTargets[0].mName, "");
    mTargets[2].mIsValid = false;
    std::strcpy(mTargets[2].mName, "");
}

void RPUtlLytFrameCursor::Calc() {
    if (IsPaneMissing()) {
        return;
    }

    if (unk14 == 1) {
        if (mPrevEnable == 1 && mEnable == 0) {
            mState = EState_Appear;
            mTimer = 60;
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

void RPUtlLytFrameCursor::Draw() {
    if (IsPaneMissing()) {
        return;
    }

    if (mEnable == 1 || mState == EState_Appear) {
        mpLayout->draw();
    }
}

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

void RPUtlLytFrameCursor::SetFrame(int idx) {
    mFrame = idx;
    mpFramePanes[0]->SetVisible(false);
    mpFramePanes[1]->SetVisible(false);
    mpFramePanes[2]->SetVisible(false);
    mpFramePanes[mFrame]->SetVisible(true);
}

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

    if (mEnable != 1 && mState != EState_Appear) {
        return;
    }

    if (unk14 == 1) {
        Target cur = GetTarget(1);
        if (cur.mIsValid && mState == EState_Appear) {
            mTargets[2].Set(pPane);
            Target prev = GetTarget(1);
            mCurrent.Copy(prev);
            return;
        }

        Target cur2 = GetTarget(1);
        if (cur2.mIsValid) {
            if (!IsSamePane(mTargets[1], pPane)) {
                mTimer = 0;
                Target old = GetTarget(1);
                mTargets[0].Copy(old);
                mTargets[1].Set(pPane);
                Target from = GetTarget(0);
                mCurrent.Copy(from);
                mState = EState_1;
                return;
            }
        }

        if (mState == EState_1) {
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

        Target cur3 = GetTarget(1);
        if (cur3.mIsValid && mState == EState_Disappear) {
            mCurrent.Set(pPane);
            mTargets[1].Set(pPane);
            mTargets[2].Set(pPane);
            return;
        }
    }

    mCurrent.Set(pPane);
}

void RPUtlLytFrameCursor::UpdateFrame(int idx) {
    if (++unk24C < 0 || unk24C > unk250) {
        unk24C = 0;
    }

    int half = unk250 / 2;
    int count = unk24C;
    if (count > half) {
        count = unk250 - count;
    }

    f32 offset = 2.0f * (FRAME_AMPLITUDE * (static_cast<f32>(count) / half)) + -FRAME_AMPLITUDE;

    nw4r::math::VEC3 pos;
    nw4r::math::VEC2 base;
    if (mCurrent.mAlignH == 0) {
        base.x = mCurrent.mSize.width / 2.0f * mCurrent.mScale.x + mCurrent.mTrans.x;
    } else if (mCurrent.mAlignH == 1) {
        base.x = mCurrent.mTrans.x;
    } else {
        base.x = mCurrent.mTrans.x + -(mCurrent.mSize.width / 2.0f * mCurrent.mScale.x);
    }

    if (mCurrent.mAlignV == 0) {
        base.y = mCurrent.mTrans.y + -(mCurrent.mSize.height / 2.0f * mCurrent.mScale.y);
    } else if (mCurrent.mAlignV == 1) {
        base.y = mCurrent.mTrans.y;
    } else {
        base.y = mCurrent.mSize.height / 2.0f * mCurrent.mScale.y + mCurrent.mTrans.y;
    }

    for (int i = 0; i < 4; i++) {
        nw4r::lyt::Pane* pPane =
            mpLayout->findPane(sTargetPaneNames[idx * 4 + i]);

        if (unk14 == 1) {
            pPane->SetAlpha(CalcAlpha());
        }

        if (i % 2 == 0) {
            pos.x = base.x + -(mCurrent.mSize.width / 2.0f * mCurrent.mScale.x + offset);
        } else {
            pos.x = base.x + (mCurrent.mSize.width / 2.0f * mCurrent.mScale.x + offset);
        }

        if (i / 2 == 0) {
            pos.y = base.y + (mCurrent.mSize.height / 2.0f * mCurrent.mScale.y + offset);
        } else {
            pos.y = base.y + -(mCurrent.mSize.height / 2.0f * mCurrent.mScale.y + offset);
        }

        pos.z = 0.0f;
        pPane->SetTranslate(pos);
    }
}

static inline u8 CalcFade(int num, int den) {
    u8 max = 255;
    int d = den;
    return max * (static_cast<f32>(num) / d);
}

u8 RPUtlLytFrameCursor::CalcAlpha() {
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
            alpha = CalcFade(mTimer, 60);
            mTimer--;
        } else {
            mState = EState_1;
            unk14 = 1;
            mTargets[0].mIsValid = false;
            std::strcpy(mTargets[0].mName, "");
            mTargets[1].mIsValid = false;
            std::strcpy(mTargets[1].mName, "");
        }

        return alpha;
    }

    if (mState == EState_Disappear) {
        u8 alpha = 255;

        if (mTimer < 120) {
            alpha = CalcFade(mTimer, 120);
            mTimer++;
        } else {
            mState = EState_1;
            mTimer = 0;
            Target target = mTargets[2];
            mTargets[1].Copy(target);
        }

        return alpha;
    }

    return 255;
}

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
