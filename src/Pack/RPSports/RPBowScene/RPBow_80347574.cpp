#include <Pack/RPKernel/RPSysController.h>
#include <egg/core/eggController.h>
#include <nw4r/math.h>

// NOTE: No official symbols exist for this unit. It wraps a player's Wii
// Remote. Names are guesses.

struct RPBowController {
    s32 playerNo; // at 0x0
    s32 chan;     // at 0x4
    u8 enabled;   // at 0x8
    u8 latched;   // at 0x9
};

struct RPBowControllerSet {
    u8 _00[0xC];
    s32 directions[4]; // at 0xC
};

struct RPBowUnk_80347CF8 {
    u32 field_0x0; // at 0x0
    u32 field_0x4; // at 0x4
};

extern "C" void* lbl_804BF740;
extern "C" s32 fn_801F93C4(void* pMgr, s32 playerNo);
extern "C" void* fn_801F9390(void* pMgr, s32 playerNo);
extern "C" void fn_801F8360(void* pPlayer, int arg);
extern "C" int fn_801F841C(void* pPlayer);

static inline EGG::CoreController* GetController(const RPBowController* pCtrl) {
    return EGG::CoreControllerMgr::instance()->getNthController(pCtrl->chan);
}

extern "C" {

void fn_80347D08() {}

void fn_80347CF8(RPBowUnk_80347CF8* pObj) {
    pObj->field_0x0 = 0;
    pObj->field_0x4 = 0;
}

void fn_80347C9C(RPBowController* pCtrl, s32 playerNo) {
    pCtrl->playerNo = playerNo;
    pCtrl->enabled = true;
    pCtrl->latched = false;

    if (lbl_804BF740 != NULL) {
        pCtrl->chan = fn_801F93C4(lbl_804BF740, playerNo);
    } else {
        pCtrl->chan = playerNo;
    }
}

void fn_80347BA8(RPBowControllerSet* pSet) {
    for (int i = 0; i < 4; i++) {
        s32 chan = fn_801F93C4(lbl_804BF740, i);
        pSet->directions[i] = i;

        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                0x8)) {
            pSet->directions[i] = 0;
        }
        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                0x1)) {
            pSet->directions[i] = 1;
        }
        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                0x4)) {
            pSet->directions[i] = 2;
        }
        if (EGG::CoreControllerMgr::instance()->getNthController(chan)->down(
                0x2)) {
            pSet->directions[i] = 3;
        }

        if (fn_801F841C(fn_801F9390(lbl_804BF740, i))) {
            pSet->directions[i] += 4;
        }
    }
}

void fn_80347B58(RPBowController* pCtrl) {
    if (lbl_804BF740 != NULL) {
        pCtrl->chan = fn_801F93C4(lbl_804BF740, pCtrl->playerNo);
    } else {
        pCtrl->chan = pCtrl->playerNo;
    }
}

s32 fn_80347B0C(RPBowController* pCtrl) {
    if (pCtrl->chan == 0) {
        return 1;
    }
    if (pCtrl->chan == 1) {
        return 2;
    }
    if (pCtrl->chan == 2) {
        return 4;
    }
    return pCtrl->chan == 3 ? 8 : 0;
}

bool fn_80347AC4(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->downTrigger(0x800);
}

bool fn_80347AB4() {
    return RPSysCoreController::getActiveController()->downTrigger(0x800);
}

void fn_80347A80(RPBowController* pCtrl) {
    fn_801F8360(fn_801F9390(lbl_804BF740, pCtrl->playerNo), 0);
}

bool fn_80347A38(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->downTrigger(0x800);
}

void fn_80347A2C(RPBowController* pCtrl) {
    pCtrl->latched = false;
}

bool fn_803479A8(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    if (!pCtrl->latched) {
        if (!GetController(pCtrl)->down(0x400)) {
            pCtrl->latched = true;
        }

        return false;
    }

    return GetController(pCtrl)->down(0x400);
}

bool fn_80347960(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->downTrigger(0x400);
}

bool fn_803478E0(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->downTrigger(0x200) ||
           GetController(pCtrl)->downTrigger(0x100);
}

bool fn_80347898(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->down(0x8);
}

bool fn_80347850(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->downTrigger(0x8);
}

bool fn_80347808(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->down(0x4);
}

bool fn_803477C0(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->down(0x1);
}

bool fn_80347778(RPBowController* pCtrl) {
    if (!pCtrl->enabled) {
        return false;
    }

    return GetController(pCtrl)->down(0x2);
}

void fn_8034771C(RPBowController* pCtrl, f32 playRadius, f32 sensitivity) {
    GetController(pCtrl)->setAccParam(playRadius, sensitivity);
}

s32 fn_803476EC(RPBowController* pCtrl) {
    return GetController(pCtrl)->getReadLength();
}

nw4r::math::VEC3 fn_80347638(RPBowController* pCtrl, int index) {
    return nw4r::math::VEC3(GetController(pCtrl)->getCoreStatus(index)->acc.x,
                            GetController(pCtrl)->getCoreStatus(index)->acc.y,
                            GetController(pCtrl)->getCoreStatus(index)->acc.z);
}

void fn_803475E4(RPBowController* pCtrl, f32 power, int frame) {
    GetController(pCtrl)->startPowerFrameRumble(power, frame);
}

} // extern "C"
