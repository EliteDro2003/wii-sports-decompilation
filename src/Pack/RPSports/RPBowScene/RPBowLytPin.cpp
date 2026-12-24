#include <Pack/RPSports/RPBowScene/RPBowLytPin.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

//! Position by TV mode (standard, wide), then by hand (left, right): x, y pairs
f32 gBowPinPos[2][4] = {
    {220.0f, 162.0f, -220.0f, 162.0f},
    {320.0f, 161.0f, -320.0f, 161.0f},
};

static inline const PinStatus* GetPins(const SceneContext* pContext) {
    return &pContext->pinStatus;
}

RPBowLytPin::~RPBowLytPin() {}

/**
 * @brief Builds the layout and finds the panes of the pins
 */
void RPBowLytPin::Init(RPSysLytResAccessor* pAcc, RPSysMessage*) {
    mpLayout = RPSysLayout::create(NULL, pAcc, "pin_00.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    char buf[64];

    for (int i = 0; i < PIN_NUM; i++) {
        sprintf(buf, "N_pin%02d_00", i + 1);
        mpPinPanes[i] = mpLayout->findPane(buf);
    }

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowLytPin::Reset() {
    mpLayout->reset();
    mAnimationState = EState_Closed;
}

/**
 * @brief Opens and closes the layout as requested, and shows the standing pins
 *
 * @param pArg Really a SceneContext
 */
void RPBowLytPin::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    // Choose the side: 0 is the right side and 1 the left side
    int hand = pContext->isRightHand;

    if (pContext->isChallenge != 0) {
        hand = 0;
    }

    // The layout slides the other way on the right side, and with the full
    // score card
    bool revAnm = hand == 0 || pContext->showAllFrames != 0;

    // -1 starts at the last frame, so there is no animation
    int startFrame = -pContext->skipAnm;
    mpLayout->reverseDynAnmHDirection(revAnm);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn((short)startFrame);
            mAnimationState = EState_In;
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut((short)startFrame);
            mAnimationState = EState_Out;
        }
    }

    if (mAnimationState == EState_In) {
        if (mpLayout->isFinishedDynAnmIn()) {
            mAnimationState = EState_Wait;
        }
    }

    if (mAnimationState == EState_Out) {
        if (mpLayout->isFinishedDynAnmOut()) {
            mAnimationState = EState_Closed;
        }
    }

    for (int i = 0; i < PIN_NUM; i++) {
        if (GetPins(pContext)->isStanding(i)) {
            mpPinPanes[i]->SetVisible(true);
        } else {
            mpPinPanes[i]->SetVisible(false);
        }
    }

    int tvIdx = (EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD);
    f32* pFloats = (f32*)gBowPinPos[tvIdx];

    nw4r::math::VEC2 pos;
    pos.x = pFloats[hand * 2];
    pos.y = pFloats[hand * 2 + 1];
    nw4r::math::VEC3 trans(pos.x, pos.y, 0.0f);

    mpRootPane->SetTranslate(trans);
    mpLayout->calc();
}

void RPBowLytPin::Draw() {
    mpLayout->draw();
}

bool RPBowLytPin::IsClosed() {
    return mAnimationState == EState_Closed;
}
