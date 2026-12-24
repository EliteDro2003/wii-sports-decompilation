#include <Pack/RPSports/RPBowScene/RPBowLytPerfect.h>

//! Message "Perfect!"
static const int MSG_PERFECT = 0x6784;

/**
 * @brief Builds the layout, its animations and the effect that goes on
 */
void RPBowLytPerfect::Init(RPSysLytResAccessor* pAccessor,
                           RPSysMessage* pMessage) {
    mpLayout = RPSysLayout::create(0, pAccessor, "bwgText_05.brlyt");
    mpAnmIn = mpLayout->createAnmObj(0, pAccessor, "bwgText_05_in_00.brlan");
    mpAnmOut = mpLayout->createAnmObj(0, pAccessor, "bwgText_05_out_00.brlan");

    for (int i = 0; i < 5; i++) {
        char buf[256];
        std::sprintf(buf, "T_perfect_%02d", i);
        RPSysLytTextBox* pTextBox = mpLayout->findTextBox(buf);
        pTextBox->setMessage(pMessage, MSG_PERFECT, 0, 0);
    }

    mpHubukiEffect = new RPSysEffect("Bow_perfect_hubuki", mEffectScene, 0);

    mpRootPane = mpLayout->findPane("N_perfect_00");
}

void RPBowLytPerfect::Reset() {
    mState = EState_Closed;
}

/**
 * @brief Opens and closes the banner as requested, with its effects
 */
void RPBowLytPerfect::Calc(const RPSportsLayoutArg*) {
    bool isOpened = false;

    if (mState == EState_Closed) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnmIn);

            RPSysLytAnmObj* pIn = mpAnmIn;
            s16 frame = pIn->getStartFrame();
            pIn->setFrame(frame);
            pIn->setFlags(0);
            pIn->setEnabled(1);

            mState = EState_In;
            isOpened = true;
        }
    }

    if (mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpAnmOut);

            RPSysLytAnmObj* pOut = mpAnmOut;
            s16 frame = pOut->getStartFrame();
            pOut->setFrame(frame);
            pOut->setFlags(0);
            pOut->setEnabled(1);

            mpHubukiEffect->fade();
            mState = EState_Out;
        }
    }

    if (mState == EState_In) {
        if (mpAnmIn->isFinished()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mpAnmOut->isFinished()) {
            mState = EState_Closed;
        }
    }

    mpLayout->calc();

    nw4r::math::MTX34 mtx = mpRootPane->GetGlobalMtx();

    // Start the effects when the banner opens
    if (isOpened) {
        RPSysEffect kiraEffect("Bow_perfect_kira", mEffectScene, 0);
        kiraEffect.create();

        nw4r::math::VEC3 pos(mtx[0][3], mtx[1][3], mtx[2][3]);
        kiraEffect.setPos(pos);
        kiraEffect.update();

        mpHubukiEffect->forceKill();
        mpHubukiEffect->create();
    }

    nw4r::math::VEC3 pos2(mtx[0][3], mtx[1][3], mtx[2][3]);
    mpHubukiEffect->setPos(pos2);
    mpHubukiEffect->update();
}

void RPBowLytPerfect::Draw() {
    mpLayout->draw();
}

bool RPBowLytPerfect::IsClosed() {
    return mState == EState_Closed;
}
