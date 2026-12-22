#include <Pack/types_pack.h>
#include <Pack/RPKernel.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <cstring>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

struct RPBowTrFlags {
    u8 _00[0x7];
    bool field_0x7;  // at 0x7
    u8 _08[0xF];
    bool field_0x17; // at 0x17
    u8 _18[0x2];
    bool field_0x1A; // at 0x1A
    u8 _1B[0x3];
    bool field_0x1E; // at 0x1E
    u8 _1F[0x1];
    bool field_0x20; // at 0x20
    u8 _21[0x1];
    bool pressed;    // at 0x22
};

// The camera parts the demo step touches
struct RPBowTrCamera {
    u8 _00[0x234];
    int field_0x234; // at 0x234
    u8 _238[0xF0];
    int state;        // at 0x328
    int counter;      // at 0x32C
    u8 _330[0x4];
    bool animFinished; // at 0x334
};

// A set of flags packed 30 to a word
struct RPBowTrFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

// The score parts the demo step touches
class RPBowTrScore {
public:
    virtual void VF_0x8();
    virtual void VF_0xC();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual BOOL VF_0x18(); // at 0x18

    u8 _04[0x39C];
    RPBowTrFlagSet flags; // at 0x3A0
    u8 _3B4[0x14];
    bool field_0x3C8;     // at 0x3C8
    bool field_0x3C9;     // at 0x3C9
};

// The lane parts the demo step touches
struct RPBowTrLane {
    u8 _00[0x1F50];
    u8 field_0x1F50;  // at 0x1F50
    u8 _1F51[0x53];
    u8 field_0x1FA4;  // at 0x1FA4
    u8 _1FA5[0x4C];
    u8 field_0x1FF1;  // at 0x1FF1
    u8 _1FF2[0x1];
    u8 field_0x1FF3;  // at 0x1FF3
    u8 _1FF4[0x8];
    int field_0x1FFC; // at 0x1FFC
    u8 _2000[0x950];
    u8 field_0x2950;  // at 0x2950
    u8 field_0x2951;  // at 0x2951
    u8 _2952[0x86];
    u8 field_0x29D8;  // at 0x29D8
};

// The training scene parts the demo step touches
struct RPBowTrSceneC {
    u8 _00[0x4];
    RPBowTrFlags* pFlags;    // at 0x4
    u8 _08[0x8];
    RPBowTrCamera* pCamera;  // at 0x10
    RPBowTrScore* pScore;    // at 0x14
    u8 _18[0x4];
    RPBowLane* pLane;      // at 0x1C
    u8 _20[0x4];
    void* pController;       // at 0x24
    u8 _28[0xC];
    int mode;                // at 0x34
    int timer;               // at 0x38
    bool field_0x3C;         // at 0x3C
    u8 _3D[0xB];
    int field_0x48;          // at 0x48
    u8 _4C[0x5];
    bool field_0x51;         // at 0x51
    u8 _52[0xE];
    bool field_0x60;         // at 0x60
    bool field_0x61;         // at 0x61
    u8 _62[0x6];
    int field_0x68;          // at 0x68
};

static inline RPBowTrLane* GetTrLane(RPBowTrSceneC* pScene) {
    return reinterpret_cast<RPBowTrLane*>(pScene->pLane);
}

static inline void ResetTrLane(RPBowTrLane* pLane) {
    pLane->field_0x1FA4 = 1;
    pLane->field_0x1F50 = 0;
    pLane->field_0x1FFC = 0;
}

static inline void SetTrCameraState(RPBowTrCamera* pCamera, int state) {
    if (pCamera->state != state) {
        pCamera->state = state;
        pCamera->counter = -1;
        pCamera->animFinished = false;
    }
}

static inline int CountTrFlags(const RPBowTrFlagSet* pSet) {
    int i;
    int num = 0;
    for (i = 0; i < pSet->count; i++) {
        if (pSet->words[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

extern "C" {


bool fn_80347AC4(void* pController);
int fn_80347B0C(void* pController);

/**
 * @brief Steps the training demo and lets the player skip it
 */
void fn_80335DB0(RPBowTrSceneC* pScene) {
    if (pScene->timer == 0) {
        GetTrLane(pScene)->field_0x29D8 = 0;
        if (!pScene->field_0x61) {
            ResetTrLane(GetTrLane(pScene));
        }

        RPBowTrFlags* pFlags = pScene->pFlags;
        pFlags->field_0x7 = true;
        pFlags->pressed = false;
        pScene->field_0x60 = false;

        if (!pScene->pScore->VF_0x18()) {
            RPBowTrFlags* pFlags = pScene->pFlags;
            pFlags->field_0x20 = true;
            pFlags->pressed = false;
            pScene->field_0x60 = true;
        }

        RPBowTrLane* pLane = GetTrLane(pScene);
        pLane->field_0x2951 = 0;
        pLane->field_0x2950 = 0;
        pScene->field_0x68 = 0;
    }

    RPBowTrLane* pLane = GetTrLane(pScene);
    if ((pLane->field_0x1FF1 && pScene->timer != 0 && !pScene->field_0x60) ||
        pLane->field_0x1FFC > 90) {
        RPBowTrFlags* pFlags = pScene->pFlags;
        pFlags->field_0x20 = true;
        pFlags->pressed = false;

        if (pScene->field_0x51) {
            RPBowTrFlags* pFlags = pScene->pFlags;
            pFlags->field_0x1E = true;
            pFlags->pressed = false;
        }
    }

    pScene->pLane->resetPinSetterState(0);

    BOOL done = FALSE;
    if (pScene->field_0x61) {
        if (pScene->timer == 0) {
            RPBowTrFlags* pFlags = pScene->pFlags;
            pFlags->field_0x1A = true;
            pFlags->pressed = false;
            SetTrCameraState(pScene->pCamera, 6);
        }

        if (pScene->timer > 180) {
            pScene->field_0x68 = 180;
        }
    } else if (CountTrFlags(&pScene->pScore->flags) == 0) {
        if (pScene->timer == 0) {
            SetTrCameraState(pScene->pCamera, 14);
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            pScene->pCamera->field_0x234 = 0;
        }

        if (pScene->timer == 120) {
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            SetTrCameraState(pScene->pCamera, 15);
            pScene->pCamera->field_0x234 = 0;
        }

        if (pScene->timer == 240) {
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            SetTrCameraState(pScene->pCamera, 13);
            pScene->pCamera->field_0x234 = 0;
        }

        if (pScene->timer > 360 && pScene->pLane->fn_80324B10() &&
            pScene->field_0x68 == 0) {
            pScene->field_0x68 = 1;
        }
    } else {
        if (pScene->timer == 0) {
            SetTrCameraState(pScene->pCamera, 13);
            ResetTrLane(GetTrLane(pScene));
            RPBowTrLane* pLane = GetTrLane(pScene);
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
        }

        if (pScene->timer > 120 && pScene->pLane->fn_80324B10() &&
            pScene->field_0x68 == 0) {
            pScene->field_0x68 = 1;
        }
    }

    if (pScene->field_0x68 != 0) {
        if (++pScene->field_0x68 > 120) {
            done = TRUE;
        }
        GetTrLane(pScene)->field_0x1FF3 = 1;
    }

    if (pScene->field_0x3C) {
        done = FALSE;
    }

    if (pScene->timer > 5 && fn_80347AC4(pScene->pController)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pScene->pController));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pScene->pController));
        done = TRUE;
    }

    if (done) {
        if (pScene->pScore->field_0x3C8) {
            pScene->mode = 5;
            pScene->timer = -1;
        } else if (pScene->pScore->field_0x3C9) {
            pScene->mode = 1;
            pScene->timer = -1;
        } else {
            pScene->mode = 2;
            pScene->timer = -1;
        }

        pScene->field_0x48++;

        RPBowTrFlags* pFlags = pScene->pFlags;
        pFlags->field_0x7 = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x1E = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x17 = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x20 = false;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x1A = false;
        pFlags->pressed = false;
    }

    if (GetTrLane(pScene)->field_0x1FFC != 0) {
        RPBowTrCamera* pCamera = pScene->pCamera;
        if (pCamera->field_0x234 == 0) {
            pCamera->field_0x234 = 1;
        }
    }
}

} // extern "C"



// TODO: Only the small functions are decompiled.

// A second copy of the physics data, used by another lane context variant
extern "C" BowlingPhysicsData lbl_804BCE80;

// The scene parts the debug handler touches
struct RPBowDebugSceneA {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowObjManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCamera* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    void* pLane;                         // at 0x1C
    u8 _20[0x14];
    int mode; // at 0x34
};

extern "C" void fn_8031641C(RPBowObjManager* pMgr, u32 state, f32 rate);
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
        pScene->pObjMgr->updateAllEntities();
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
    RPBowObjManager* pObjMgr;  // at 0x8
    void* field_0xC;                   // at 0xC
    RPBowCamera* pCamera;     // at 0x10
    RPBowModeScore* pScore;            // at 0x14
    void* pLaneData;                   // at 0x18
    RPBowLaneNagitaoshi* pLane;             // at 0x1C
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

extern "C" void fn_80347BA8(RPBowModePlayers* pPlayers);
extern "C" void fn_803305D8(void* pGameMode);
extern "C" void fn_8032F6DC(void* pGameMode, void* pArg, RPBowModeScore* pScore);
extern "C" void fn_803231A4(void* pLaneData, RPBowModePlayers* pPlayers,
                            void* pArg20, RPBowLaneNagitaoshi* pLane, void* pArgC,
                            u8 flag, f32 value);
extern "C" void fn_80316B08(RPBowObjManager* pMgr, int idx, u8 value);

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
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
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
               pMode->pPlayers->entries[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()]);

    pMode->pScore->player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pMode->pLane->field_0x294C = 3;
    pMode->pLane->fn_80327330(&pMode->pScore->pinsA);
    pMode->pLane->resetPinSetterState(0);
    fn_803305D8(pMode->pGameMode);
    fn_8032F6DC(pMode->pGameMode, pMode->field_0x28, pMode->pScore);
    fn_803231A4(pMode->pLaneData, pMode->pPlayers, pMode->field_0x20,
                pMode->pLane, pMode->field_0xC, *pLaneFlags, 0.0f);
    pMode->pCamera->resetCameraTransform();
    pMode->field_0x3C = arg2;

    for (int i = 0; i < 4; i++) {
        fn_80316B08(pMode->pObjMgr, i, pLaneFlags[i]);
    }

    pMode->pLaneFlags = pLaneFlags;
    pMode->field_0x44 = 3;
    pMode->field_0x48 = 0;
    pMode->field_0x4C = 0;
    pMode->pObjMgr->setAlternateMode(1);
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
