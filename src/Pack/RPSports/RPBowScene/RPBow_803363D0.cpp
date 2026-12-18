#include <Pack/RPSports/RPBowScene/bowling.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

// A second copy of the physics data, used by another lane context variant
extern "C" BowlingPhysicsData lbl_804BCE80;

// The scene parts the debug handler touches
struct RPBowDebugSceneA {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowSceneObjectManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCameraTransform* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    void* pLane;                         // at 0x1C
    u8 _20[0x14];
    int mode; // at 0x34
};

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, u32 state, f32 rate);
extern "C" void fn_803381DC(void* pLane);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

extern "C" {

/**
 * @brief Runs debug actions for the scene
 */
void fn_8033758C(RPBowDebugSceneA* pScene, u32 state, int action) {
    if (action == 2) {
        fn_8031641C(pScene->pObjMgr, state,
                    pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->UpdateAllEntities();
        fn_803381DC(pScene->pLane);
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pGameMode);
        fn_80320EFC(pScene->pLaneData);
    }
}

void fn_80337EA0() {}

f32 fn_80337E90() {
    return lbl_804BCE80.field_90;
}

} // extern "C"

// The score state of the current game
struct RPBowModeScore {
    u8 _00[0x4];
    s32 field_0x4;       // at 0x4
    s32 field_0x8;       // at 0x8
    u8 frames[0x380];    // at 0xC
    PinStatus pinsA;     // at 0x38C
    PinStatus pinsB;     // at 0x3A0
    PinStatus pinsC;     // at 0x3B4
    u8 flag_0x3C8;       // at 0x3C8
    u8 flag_0x3C9;       // at 0x3C9
    u8 field_0x3CA;      // at 0x3CA
    u8 _3CB[0x1];
    s32 level;           // at 0x3CC
    u8 _3D0[0x8];
    s32 player;          // at 0x3D8
    void* pPlayerData;   // at 0x3DC
};

// The players' data, one entry per player
struct RPBowModePlayers {
    u8 _00[0xC];
    void* entries[4]; // at 0xC
};

// A game mode that plays full games
struct RPBowGameModeA {
    u8 _00[0x4];
    void* pGameMode;                   // at 0x4
    RPBowSceneObjectManager* pObjMgr;  // at 0x8
    void* field_0xC;                   // at 0xC
    RPBowCameraTransform* pCamera;     // at 0x10
    RPBowModeScore* pScore;            // at 0x14
    void* pLaneData;                   // at 0x18
    LaneContextExt* pLane;             // at 0x1C
    void* field_0x20;                  // at 0x20
    RPBowModePlayers* pPlayers;        // at 0x24
    void* field_0x28;                  // at 0x28
    u8 _2C[0x8];
    s32 field_0x34;                    // at 0x34
    s32 field_0x38;                    // at 0x38
    u8 field_0x3C;                     // at 0x3C
    u8 _3D[0x3];
    bool* pLaneFlags;                  // at 0x40
    s32 field_0x44;                    // at 0x44
    s32 field_0x48;                    // at 0x48
    s32 field_0x4C;                    // at 0x4C
    u8 field_0x50;                     // at 0x50
    u8 field_0x51;                     // at 0x51
    u8 field_0x52;                     // at 0x52
    u8 _53[0x1];
    f32 field_0x54;                    // at 0x54
    f32 field_0x58;                    // at 0x58
    u8 _5C[0xC];
    s32 field_0x68;                    // at 0x68
};

extern "C" void* lbl_804BF740;
extern "C" int fn_801F93FC(void* pPlayerMgr);
extern "C" void fn_80347BA8(RPBowModePlayers* pPlayers);
extern "C" void fn_803305D8(void* pGameMode);
extern "C" void fn_8032F6DC(void* pGameMode, void* pArg, RPBowModeScore* pScore);
extern "C" void fn_803231A4(void* pLaneData, RPBowModePlayers* pPlayers,
                            void* pArg20, LaneContextExt* pLane, void* pArgC,
                            u8 flag, f32 value);
extern "C" void fn_80316B08(RPBowSceneObjectManager* pMgr, int idx, u8 value);

static inline void ResetPins(PinStatus& rPins) {
    rPins.pinBits[0] = -1;
    rPins.pinBits[1] = -1;
    rPins.pinBits[2] = -1;
    rPins.pinBits[3] = -1;
    rPins.pinCount = 10;
}

static inline void ResetScore(RPBowModeScore* pScore, u8 arg4, s32 level,
                              void* pPlayerData) {
    pScore->field_0x4 = 4;
    pScore->field_0x8 = 0;
    memset(pScore->frames, 0, sizeof(pScore->frames));
    pScore->field_0x3CA = arg4;
    pScore->pinsA.pinBits[3] = -1;
    pScore->pinsA.pinBits[2] = -1;
    pScore->pinsA.pinBits[1] = -1;
    pScore->pinsA.pinBits[0] = -1;
    pScore->pinsA.pinCount = 10;
    ResetPins(pScore->pinsC);
    pScore->flag_0x3C8 = 0;
    pScore->flag_0x3C9 = 0;
    ResetPins(pScore->pinsB);
    pScore->level = level;
    pScore->player = 0;
    pScore->pPlayerData = pPlayerData;
}

/**
 * @brief Starts a game in this mode
 */
extern "C" void fn_80337EA4(RPBowGameModeA* pMode, s32 /* arg1 */, u8 arg2,
                            bool* pLaneFlags, u8 arg4, s32 level,
                            s32 /* arg6 */, bool arg7) {
    if (fn_801F93FC(lbl_804BF740) == 0) {
        fn_80347BA8(pMode->pPlayers);
    }

    if (level >= 10) {
        level = 9;
    }

    if (arg7) {
        pMode->field_0x34 = 0;
        pMode->field_0x38 = -1;
    } else {
        pMode->field_0x34 = 1;
        pMode->field_0x38 = -1;
    }
    pMode->field_0x38 = 0;

    ResetScore(pMode->pScore, arg4, level,
               pMode->pPlayers->entries[fn_801F93FC(lbl_804BF740)]);

    pMode->pScore->player = fn_801F93FC(lbl_804BF740);
    pMode->pLane->field_0x294C = 3;
    pMode->pLane->fn_80327330(&pMode->pScore->pinsA);
    pMode->pLane->ResetPinSetterState(0);
    fn_803305D8(pMode->pGameMode);
    fn_8032F6DC(pMode->pGameMode, pMode->field_0x28, pMode->pScore);
    fn_803231A4(pMode->pLaneData, pMode->pPlayers, pMode->field_0x20,
                pMode->pLane, pMode->field_0xC, *pLaneFlags, 0.0f);
    pMode->pCamera->ResetCameraTransform();
    pMode->field_0x3C = arg2;

    for (int i = 0; i < 4; i++) {
        fn_80316B08(pMode->pObjMgr, i, pLaneFlags[i]);
    }

    pMode->pLaneFlags = pLaneFlags;
    pMode->field_0x44 = 3;
    pMode->field_0x48 = 0;
    pMode->field_0x4C = 0;
    pMode->pObjMgr->SetAlternateMode(1);
    pMode->pObjMgr->bDrawGroupB = 0;
    pMode->pObjMgr->entities.alleyModels->mSceneFlags = 2;
    pMode->field_0x51 = 0;
    pMode->field_0x52 = arg7;
    pMode->field_0x58 = 0.0f;
    pMode->field_0x54 = 0.0f;
    pMode->field_0x68 = 0;
    pMode->pLane->throwContext.flag_0xFB = 0;
    pMode->field_0x50 = 1;
}
