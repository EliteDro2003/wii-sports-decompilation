#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: Only a few small functions are decompiled.

// A bit set that stores 30 flags per word
struct RPBowFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

// One frame of a player's score card
struct RPBowFrame {
    u8 _00[0x18];
    RPBowFlagSet throws[2]; // at 0x18
    u8 _40[0xC];
};

// The score state the game manager keeps
struct RPBowScoreState {
    u8 _00[0x8];
    int frame;                   // at 0x8
    int throwNum;                // at 0xC
    int player;                  // at 0x10
    u8 _14[0x4];
    int lastFrame;               // at 0x18
    u8 _1C[0x40];
    RPBowFrame frames[][11];     // at 0x5C
};

// The scene parts the debug handler touches
struct RPBowDebugSceneC {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowSceneObjectManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCameraTransform* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    RPBowGlobalLaneManager* pLanes;      // at 0x1C
    u8 _20[0x4];
    RPBowManagerContext* pContext;       // at 0x24
    u8 _28[0x14];
    int mode;                            // at 0x3C
};

// Gives the number of the player whose turn it is
class IRPBowTurnSource {
public:
    virtual void VF_0x8() = 0; // at 0x8
    virtual int GetPlayer() = 0; // at 0xC
};

// The parts of the game manager these functions touch
struct RPBowGameManagerC {
    u8 _00[0x8];
    RPBowSceneObjectManager* pObjMgr; // at 0x8
    u8 _0C[0x8];
    IRPBowTurnSource* pTurn;          // at 0x14
    u8 _18[0x5A];
    bool field_0x72;                  // at 0x72
};

extern u8 lbl_804BF9D8;

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, u32 state, f32 rate);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

extern "C" {

/**
 * @brief Runs debug actions for the scene
 */
void fn_8032EA58(RPBowDebugSceneC* pScene, u32 state, int action) {
    if (action == 2) {
        fn_8031641C(pScene->pObjMgr, state,
                    pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->UpdateAllEntities();
        pScene->pLanes->TickNpcLanes();
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pGameMode);
        fn_80320EFC(pScene->pLaneData);
        pScene->pContext->DebugPrintStates();
    }
}

/**
 * @brief Shows or hides the player lane NPCs and background NPCs
 */
void fn_8032B558(RPBowGameManagerC* pMgr, bool hide) {
    if (hide) {
        lbl_804BF9D8 = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[0]->isVisible = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[1]->isVisible = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[2]->isVisible = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[3]->isVisible = 0;
        pMgr->pObjMgr->entities.backgroundNpcs[0]->isVisible = false;
        pMgr->pObjMgr->entities.backgroundNpcs[1]->isVisible = false;
        pMgr->pObjMgr->entities.backgroundNpcs[2]->isVisible = false;
        pMgr->pObjMgr->entities.backgroundNpcs[3]->isVisible = false;
        pMgr->pObjMgr->bDrawGroupC = 1;
        pMgr->pObjMgr->entities.alleyModels->mSceneFlags = 5;
    } else {
        lbl_804BF9D8 = 1;
        for (int i = 0; i < 4; i++) {
            RPBowPlayerLaneNpc* pNpc = pMgr->pObjMgr->entities.playerLaneNpcs[i];
            if (i != pMgr->pTurn->GetPlayer()) {
                pNpc->isVisible = 1;
            }
        }
        pMgr->pObjMgr->entities.backgroundNpcs[0]->isVisible = true;
        pMgr->pObjMgr->entities.backgroundNpcs[1]->isVisible = true;
        pMgr->pObjMgr->entities.backgroundNpcs[2]->isVisible = true;
        pMgr->pObjMgr->entities.backgroundNpcs[3]->isVisible = true;
        pMgr->pObjMgr->bDrawGroupC = 0;
        pMgr->pObjMgr->entities.alleyModels->mSceneFlags = 8;
    }

    pMgr->field_0x72 = hide;
}

void fn_8032EFF8() {}

int fn_8032E4B4(const RPBowFlagSet* pSet);

/**
 * @brief Checks whether the current throw follows an earlier one in the frame.
 * In the last frame, it also needs flags set in the earlier throw.
 */
BOOL fn_8032E2C4(RPBowScoreState* pState) {
    if (pState->frame == pState->lastFrame) {
        if (pState->throwNum == 0) {
            return FALSE;
        }

        if (pState->throwNum == 1 &&
            fn_8032E4B4(&pState->frames[pState->player][pState->frame]
                             .throws[0]) == 0) {
            return FALSE;
        }

        if (pState->throwNum == 2 &&
            fn_8032E4B4(&pState->frames[pState->player][pState->frame]
                             .throws[1]) == 0) {
            return FALSE;
        }

        return TRUE;
    }

    return pState->throwNum == 1;
}

/**
 * @brief Counts the set flags
 */
int fn_8032E4B4(const RPBowFlagSet* pSet) {
    int num = 0;
    for (int i = 0; i < pSet->count; i++) {
        if (pSet->words[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

/**
 * @brief Counts the clear flags
 */
int fn_8032E43C(const RPBowFlagSet* pSet) {
    return pSet->count - fn_8032E4B4(pSet);
}

} // extern "C"
