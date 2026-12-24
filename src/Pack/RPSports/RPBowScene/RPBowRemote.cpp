#include <Pack/RPKernel/RPSysController.h>
#include <egg/core/eggController.h>
#include <nw4r/math.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// NOTE: No official symbols exist for this unit. It reads the buttons and the
// acceleration for the aim, and A to skip a demo. Names are guesses.
// "Hold" is true as long as a button is down, "Trigger" only in the frame in
// which it goes down.

/**
 * @brief The Wii Remote of the player whose turn it is
 * @details RPBowScene owns it. The game modes see it as
 * RPBowSequenceControllers.
 */
struct RPBowRemote {
    s32 playerNo;     // at 0x0
    s32 chan;         // at 0x4
    u8 enabled;       // at 0x8, off: no button counts
    u8 releasedB;     // at 0x9, B was up since RPBowRemoteResetHoldB
    s32 ballTypes[4]; // at 0xC, ball model of each player
};

static inline EGG::CoreController* GetController(const RPBowRemote* pRemote) {
    return EGG::CoreControllerMgr::instance()->getNthController(pRemote->chan);
}

extern "C" {

/**
 * @brief Clears the player and the channel. RPBowScene calls it after it
 * allocates the object.
 */
void RPBowRemoteInit(RPBowRemote* pRemote) {
    pRemote->playerNo = 0;
    pRemote->chan = 0;
}

/**
 * @brief Reads the Wii Remote of another player from now on
 */
void RPBowRemoteSetPlayer(RPBowRemote* pRemote, s32 playerNo) {
    pRemote->playerNo = playerNo;
    pRemote->enabled = true;
    pRemote->releasedB = false;

    if (RPSportsPlayerMgr::GetInstance() != NULL) {
        pRemote->chan = RPSportsPlayerMgr::GetInstance()->GetChannel(playerNo);
    } else {
        pRemote->chan = playerNo;
    }
}

/**
 * @brief Picks the ball of each player at the start of a game
 * @details The ball depends on the player number. Holding a direction of the
 * D-pad picks another color. Pros get the second set of four balls.
 */
void RPBowRemoteSelectBalls(RPBowRemote* pRemote) {
    for (int i = 0; i < 4; i++) {
        s32 chan = RPSportsPlayerMgr::GetInstance()->GetChannel(i);
        pRemote->ballTypes[i] = i;

        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                EGG::cCORE_BUTTON_UP)) {
            pRemote->ballTypes[i] = 0;
        }
        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                EGG::cCORE_BUTTON_LEFT)) {
            pRemote->ballTypes[i] = 1;
        }
        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                EGG::cCORE_BUTTON_DOWN)) {
            pRemote->ballTypes[i] = 2;
        }
        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                EGG::cCORE_BUTTON_RIGHT)) {
            pRemote->ballTypes[i] = 3;
        }

        if (RPSportsPlayerMgr::GetInstance()->GetPlayer(i)->IsPro()) {
            pRemote->ballTypes[i] += 4;
        }
    }
}

/**
 * @brief Gets the channel of the current player again. Runs every frame.
 */
void RPBowRemoteUpdateChannel(RPBowRemote* pRemote) {
    if (RPSportsPlayerMgr::GetInstance() != NULL) {
        pRemote->chan =
            RPSportsPlayerMgr::GetInstance()->GetChannel(pRemote->playerNo);
    } else {
        pRemote->chan = pRemote->playerNo;
    }
}

/**
 * @brief Gets the bit of the channel, as the sound functions take it to
 * choose the speaker of a Wii Remote
 */
s32 RPBowRemoteGetChannelFlag(RPBowRemote* pRemote) {
    if (pRemote->chan == 0) {
        return 1;
    }
    if (pRemote->chan == 1) {
        return 2;
    }
    if (pRemote->chan == 2) {
        return 4;
    }
    return pRemote->chan == 3 ? 8 : 0;
}

/**
 * @brief Tests A, which skips a demo or closes a message
 */
bool RPBowRemoteIsTriggerSkip(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->downTrigger(EGG::cCORE_BUTTON_A);
}

/**
 * @brief Tests A on the active Wii Remote, whoever's turn it is. It skips
 * the opening demo.
 */
bool RPBowRemoteIsTriggerSkipActive() {
    return RPSysCoreController::getActiveController()->downTrigger(
        EGG::cCORE_BUTTON_A);
}

/**
 * @brief Gets the skill level of the current player
 */
f32 RPBowRemoteGetSkillLevel(RPBowRemote* pRemote) {
    return RPSportsPlayerMgr::GetInstance()
        ->GetPlayer(pRemote->playerNo)
        ->GetSkillLevel(0);
}

/**
 * @brief Tests A, which switches the aim between moving and turning
 */
bool RPBowRemoteIsTriggerAimMode(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->downTrigger(EGG::cCORE_BUTTON_A);
}

/**
 * @brief Ignores B until the player lets go of it
 */
void RPBowRemoteResetHoldB(RPBowRemote* pRemote) {
    pRemote->releasedB = false;
}

/**
 * @brief Tests B, which starts the swing. A press from before the last
 * RPBowRemoteResetHoldB does not count.
 */
bool RPBowRemoteIsHoldB(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    if (!pRemote->releasedB) {
        if (!GetController(pRemote)->down(EGG::cCORE_BUTTON_B)) {
            pRemote->releasedB = true;
        }

        return false;
    }

    return GetController(pRemote)->down(EGG::cCORE_BUTTON_B);
}

bool RPBowRemoteIsTriggerB(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->downTrigger(EGG::cCORE_BUTTON_B);
}

bool RPBowRemoteIsTrigger1Or2(const RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->downTrigger(EGG::cCORE_BUTTON_1) ||
           GetController(pRemote)->downTrigger(EGG::cCORE_BUTTON_2);
}

bool RPBowRemoteIsHoldUp(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->down(EGG::cCORE_BUTTON_UP);
}

bool RPBowRemoteIsTriggerUp(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->downTrigger(EGG::cCORE_BUTTON_UP);
}

bool RPBowRemoteIsHoldDown(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->down(EGG::cCORE_BUTTON_DOWN);
}

bool RPBowRemoteIsHoldLeft(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->down(EGG::cCORE_BUTTON_LEFT);
}

bool RPBowRemoteIsHoldRight(RPBowRemote* pRemote) {
    if (!pRemote->enabled) {
        return false;
    }

    return GetController(pRemote)->down(EGG::cCORE_BUTTON_RIGHT);
}

/**
 * @brief Sets how KPAD filters the acceleration
 */
void RPBowRemoteSetAccParam(RPBowRemote* pRemote, f32 playRadius,
                            f32 sensitivity) {
    GetController(pRemote)->setAccParam(playRadius, sensitivity);
}

/**
 * @brief Gets the number of samples read this frame
 */
s32 RPBowRemoteGetReadLength(const RPBowRemote* pRemote) {
    return GetController(pRemote)->getReadLength();
}

/**
 * @brief Gets the acceleration of a sample
 *
 * @param index How many samples ago (0 = newest)
 */
nw4r::math::VEC3 RPBowRemoteGetAcc(const RPBowRemote* pRemote, int index) {
    return nw4r::math::VEC3(GetController(pRemote)->getCoreStatus(index)->acc.x,
                            GetController(pRemote)->getCoreStatus(index)->acc.y,
                            GetController(
                                pRemote)->getCoreStatus(index)->acc.z);
}

/**
 * @brief Rumbles for a number of frames
 *
 * @param power Strength of the rumble
 */
void RPBowRemoteStartRumble(RPBowRemote* pRemote, f32 power, int frame) {
    GetController(pRemote)->startPowerFrameRumble(power, frame);
}

} // extern "C"
