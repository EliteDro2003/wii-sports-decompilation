#include <Pack/RPSports/RPBowScene/RPBowLytPin.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

// Root pane position per TV mode (standard, wide) and layout type: x, y pairs
f32 lbl_803CAB88[2][4] = {
    {220.0f, 162.0f, -220.0f, 162.0f},
    {320.0f, 161.0f, -320.0f, 161.0f},
};

/**
 * @brief Gets the scene's pin state
 */
static inline const PinStatus* GetPins(const SceneContext* pContext) {
    return &pContext->pinStatus;
}

/**
 * @brief Destructor
 */
RPBowLytPin::~RPBowLytPin() {}

/**
 * @brief Initializes the normal pin layout
 *
 * @param pAcc Layout resource accessor
 */
void RPBowLytPin::Init(RPSysLytResAccessor* pAcc, RPSysMessage*) {
    mpLayout = RPSysLayout::create(NULL, pAcc, "pin_00.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    char buf[64];

    for (int i = 0; i < 10; i++) {
        sprintf(buf, "N_pin%02d_00", i + 1);
        mpPinPanes[i] = mpLayout->findPane(buf);
    }

    mAnimationState = 0;
}

/**
 * @brief Resets the layout and animation state
 */
void RPBowLytPin::Reset() {
    mpLayout->reset();
    mAnimationState = 0;
}

/**
 * @brief Updates the pin layout logic and animations for the current frame
 *
 * @param pArg Bowling scene context
 */
void RPBowLytPin::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    int typeIdx = pContext->isRightHand;

    if (pContext->isChallenge != 0) {
        typeIdx = 0;
    }

    bool revAnm = typeIdx == 0 || pContext->showAllFrames != 0;

    int playerIdx = -pContext->skipAnm;
    mpLayout->reverseDynAnmHDirection(revAnm);

    if (mAnimationState == 0 || mAnimationState == 3) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn((short)playerIdx);
            mAnimationState = 1;
        }
    }

    if (mAnimationState == 1 || mAnimationState == 2) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut((short)playerIdx);
            mAnimationState = 3;
        }
    }

    if (mAnimationState == 1) {
        if (mpLayout->isFinishedDynAnmIn()) {
            mAnimationState = 2;
        }
    }

    if (mAnimationState == 3) {
        if (mpLayout->isFinishedDynAnmOut()) {
            mAnimationState = 0;
        }
    }

    for (int i = 0; i < 10; i++) {
        if (GetPins(pContext)->isStanding(i)) {
            mpPinPanes[i]->SetVisible(true);
        } else {
            mpPinPanes[i]->SetVisible(false);
        }
    }

    int tvIdx = (EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD);
    f32* pFloats = (f32*)lbl_803CAB88[tvIdx];

    nw4r::math::VEC2 pos;
    pos.x = pFloats[typeIdx * 2];
    pos.y = pFloats[typeIdx * 2 + 1];
    nw4r::math::VEC3 trans(pos.x, pos.y, 0.0f);

    mpRootPane->SetTranslate(trans);
    mpLayout->calc();
}

/**
 * @brief Draws the layout
 */
void RPBowLytPin::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout animation has finished
 *
 * @return True if animation state is 0, false otherwise
 */
bool RPBowLytPin::IsClosed() {
    return mAnimationState == 0;
}
