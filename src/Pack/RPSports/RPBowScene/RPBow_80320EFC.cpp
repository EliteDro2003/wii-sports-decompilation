#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

struct RPBowZone {
    u8 _00[0x10];
    f32 minZ;  // at 0x10
    u8 _14[0x38];
    f32 minX;  // at 0x4C
    f32 maxX;  // at 0x50
    f32 innerMinZ; // at 0x54
    f32 innerMaxZ; // at 0x58
};

struct RPBowModeHolder {
    u8 _00[0x78];
    int mode; // at 0x78
};

struct RPBowModeOwner {
    u8 _00[0x4E8];
    u8 work[0x30];            // at 0x4E8 (overlaps the fields below)
    RPBowModeHolder* pHolder; // at 0x518
    void* field_0x51C;        // at 0x51C
    void* field_0x520;        // at 0x520
    void* pController;        // at 0x524
};

// Overlay of the work area at 0x4E8
struct RPBowModeWork {
    u8 _00[0x4F0];
    f32 field_0x4F0; // at 0x4F0
    u8 _4F4[0xA];
    u8 field_0x4FE;  // at 0x4FE
    u8 _4FF[0x1];
    f32 field_0x500; // at 0x500
    u8 _504[0xC];
    int field_0x510; // at 0x510
};

// Maps an input range onto an output range
struct RPBowRangeMap {
    f32 inMin;  // at 0x0
    f32 inMax;  // at 0x4
    f32 outMin; // at 0x8
    f32 outMax; // at 0xC
};

struct RPBowAngleMaps {
    u8 _00[0x4B4];
    RPBowRangeMap negative; // at 0x4B4
    RPBowRangeMap positive; // at 0x4C4
};

extern "C" void fn_8031EB18(void* pTrack);
extern "C" void fn_80347A2C(void* pController);

// The aim sound player at 0x52C of the aim state
class RPBowAimSePlayer {
public:
    virtual void Slot08() = 0;
    virtual void Slot0C() = 0;
    virtual void Slot10() = 0;
    virtual void Slot14() = 0;
    virtual void Slot18() = 0;
    virtual void Slot1C() = 0;
    virtual void Slot20() = 0;
    virtual void Slot24() = 0;
    virtual void Slot28() = 0;
    virtual void Slot2C() = 0;
    virtual void Slot30() = 0;
    virtual void Slot34() = 0;
    virtual void Slot38() = 0;
    virtual void Slot3C() = 0;
    virtual void Slot40() = 0;
    virtual void Slot44() = 0;
    virtual void Slot48() = 0;
    virtual void Slot4C() = 0;
    virtual void Slot50() = 0;
    virtual void StartSe(u32 id, u32 playerFlag) = 0; // at 0x54

    u8 _04[0x64];
    u32 playerFlag; // at 0x68
};

// The second sound object at 0x530 of the aim state
struct RPBowAimSeObject {
    u8 _00[0x80];
    u32 playerFlag; // at 0x80
};

// The aim state of the throw (same layout as BowlerContext)
struct RPBowAimState {
    u8 _00[0x454];
    f32 moveStep;        // at 0x454
    f32 turnStep;        // at 0x458
    f32 fastMoveStep;    // at 0x45C
    f32 fastTurnStep;    // at 0x460
    u8 _464[0x8];
    f32 moveLimit;       // at 0x46C
    f32 turnLimit;       // at 0x470
    u8 _474[0x6C];
    f32 laneHalfWidth;   // at 0x4E0
    u8 _4E4[0x8];
    f32 rotation;        // at 0x4EC
    f32 position;        // at 0x4F0
    int turnMode;        // at 0x4F4
    u8 locked;           // at 0x4F8
    u8 _4F9[0x7];
    f32 center;          // at 0x500
    u8 _504[0x8];
    bool fast;           // at 0x50C
    u8 _50D[0x3];
    int idleFrames;      // at 0x510
    u8 blocked;          // at 0x514
    u8 _515[0xF];
    void* pController;   // at 0x524
    u8 _528[0x4];
    RPBowAimSePlayer* pSePlayer; // at 0x52C
    RPBowAimSeObject* pSeObject; // at 0x530
};

extern "C" u32 fn_80347B0C(void* pController);

// Plays a system sound through the remote speakers. This uses the
// "unsigned int" startSound overload (at 0xB8), which the shared
// startSystemSeWithRemote does not, and the system handle is private, so it
// is reached by its offset.
static inline void StartAimSe(unsigned int id, u32 playerFlag) {
    RPSndAudioMgr* pMgr = RPSndAudioMgr::instance();
    nw4r::snd::SoundHandle* pHandle =
        reinterpret_cast<nw4r::snd::SoundHandle*>(
            reinterpret_cast<u8*>(pMgr) + 0x928);
    if (pMgr->startSound(pHandle, id)) {
        pMgr->setRemote(playerFlag);
    }
}
extern "C" bool fn_80347A38(void* pController);
extern "C" bool fn_803477C0(void* pController);
extern "C" bool fn_80347778(void* pController);
extern "C" bool fn_80347850(void* pController);
extern "C" bool fn_80347960(void* pController);

extern "C" {

/**
 * @brief Sets up the throw state with its helpers
 */
void fn_803231A4(RPBowModeOwner* pOwner, void* pController,
                 RPBowModeHolder* pHolder, void* p51C, void* p520, f32 value,
                 u8 flag) {
    pOwner->pController = pController;
    pOwner->pHolder = pHolder;
    pOwner->field_0x51C = p51C;
    pOwner->field_0x520 = p520;
    std::memset(pOwner->work, 0, sizeof(pOwner->work));

    RPBowModeWork* pWork = reinterpret_cast<RPBowModeWork*>(pOwner);
    pWork->field_0x4FE = flag;
    fn_8031EB18(pOwner->pHolder);
    pWork->field_0x500 = value;
    pWork->field_0x4F0 = value;
    pWork->field_0x510 = 1000;
    fn_80347A2C(pOwner->pController);
}

/**
 * @brief Tells whether a point is outside the zone's inner box
 */
bool fn_80323734(void* /* pThis */, const nw4r::math::VEC3* pPos,
                 const RPBowZone* pZone) {
    if (pPos->z < pZone->minZ) {
        return false;
    }

    if (pPos->x > pZone->minX && pPos->x < pZone->maxX &&
        pPos->z > pZone->innerMinZ && pPos->z < pZone->innerMaxZ) {
        return false;
    }

    return true;
}

/**
 * @brief Maps an angle through the range for its sign
 */
f32 fn_80321F0C(const RPBowAngleMaps* pMaps, f32 rad) {
    f32 deg = 180.0f * rad / 3.14159f;

    if (deg < 0.0f) {
        f32 t = (deg - pMaps->negative.inMin) /
                (pMaps->negative.inMax - pMaps->negative.inMin);
        if (t < 0.0f) {
            t = 0.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        return t * (pMaps->negative.outMax - pMaps->negative.outMin) +
               pMaps->negative.outMin;
    }

    f32 t = (deg - pMaps->positive.inMin) /
            (pMaps->positive.inMax - pMaps->positive.inMin);
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return t * (pMaps->positive.outMax - pMaps->positive.outMin) +
           pMaps->positive.outMin;
}

bool fn_80322114(RPBowModeOwner* pOwner) {
    return pOwner->pHolder->mode == 2;
}

// A table in the Bowling Excel file: one row of 16 values per entry
struct RPBowExcelTable {
    u8 _00[0x17B4];
    f32 rows[][16]; // at 0x17B4
};

// The number of rows in that table
extern const s32 lbl_804C5DC8;

/**
 * @brief Reads the Excel table at a fractional column and a fractional row,
 * interpolating linearly in both
 */
f32 fn_80321FB0(f32 column, f32 row) {
    f32 values[32];

    f32 col = column - 1.0f;
    int colIdx = (int)col;
    if (colIdx >= 14) {
        colIdx = 14;
    }

    f32 colFrac = col - colIdx;
    if (colIdx < 0) {
        colIdx = 0;
        colFrac = 0.0f;
    }

    for (int i = 0; i < lbl_804C5DC8; i++) {
        int idx0 = colIdx;
        int idx1 = colIdx + 1;
        if (idx0 >= 6) {
            idx0 = 6;
        }
        if (idx1 >= 6) {
            idx1 = 6;
        }

        RPBowExcelTable* pTable =
            static_cast<RPBowExcelTable*>(RPBowExcelData::sInstance->pGlobalFile);
        f32 v0 = pTable->rows[i][idx0];
        f32 v1 = pTable->rows[i][idx1];
        if (v0 < 0.0f) {
            v0 = 0.0f;
        }
        if (v1 < 0.0f) {
            v1 = 0.0f;
        }

        values[i] = colFrac * (v1 - v0) + v0;
    }

    int rowIdx = (int)row;
    f32 rowFrac = row - rowIdx;
    if (rowIdx < 0) {
        rowIdx = 0;
    }

    int last = lbl_804C5DC8 - 1;
    if (rowIdx >= last) {
        return values[last];
    }

    return rowFrac * (values[rowIdx + 1] - values[rowIdx]) + values[rowIdx];
}

/**
 * @brief Moves or turns the bowler from the D-pad before the throw
 *
 * TODO: Near-match. The lane width and the cosine swap f0 and f1 in the
 * lane check.
 */
void fn_80322B68(RPBowAimState* pState, BOOL checkLane, f32 moveLimit,
                 f32 turnLimit) {
    pState->pSePlayer->playerFlag = fn_80347B0C(pState->pController);
    pState->pSeObject->playerFlag = fn_80347B0C(pState->pController);

    if (moveLimit < 0.0f) {
        moveLimit = pState->moveLimit;
    }
    if (turnLimit < 0.0f) {
        turnLimit = pState->turnLimit;
    }

    if (pState->locked) {
        return;
    }

    if (fn_80347A38(pState->pController)) {
        pState->turnMode = 1 - pState->turnMode;
        StartAimSe(
            0xB, fn_80347B0C(pState->pController));
        StartAimSe(
            0xC, fn_80347B0C(pState->pController));
    }

    BOOL canLeft = TRUE;
    BOOL canRight = TRUE;
    if (checkLane) {
        f32 c = -(f32)std::cos(pState->rotation);
        f32 sn = (f32)std::sin(pState->rotation);
        nw4r::math::VEC3 dir(sn, 0.0f, c);
        f32 dist = 20.0f;
        f32 room = moveLimit - pState->laneHalfWidth;
        f32 slope = dir.x / dir.z;
        f32 x = -slope * dist + pState->position;
        if (x < -room) {
            canLeft = FALSE;
        }
        if (x > room) {
            canRight = FALSE;
        }
    }

    BOOL moved = FALSE;
    BOOL hitLimit = FALSE;
    if (pState->turnMode == 0) {
        f32 step = pState->fast ? pState->fastMoveStep : pState->moveStep;
        if (fn_803477C0(pState->pController)) {
            if (canLeft) {
                moved = TRUE;
                pState->position -= step;
            } else {
                hitLimit = TRUE;
            }
        }
        if (fn_80347778(pState->pController)) {
            if (canRight) {
                moved = TRUE;
                pState->position += step;
            } else {
                hitLimit = TRUE;
            }
        }
    } else {
        f32 step = pState->fast ? pState->fastTurnStep : pState->turnStep;
        if (fn_803477C0(pState->pController)) {
            if (canLeft) {
                moved = TRUE;
                pState->rotation -= step;
            } else {
                hitLimit = TRUE;
            }
        }
        if (fn_80347778(pState->pController) && canRight) {
            moved = TRUE;
            pState->rotation += step;
        }
    }

    if (pState->position < -moveLimit + pState->center) {
        pState->position = -moveLimit + pState->center;
        hitLimit = TRUE;
    }
    if (pState->position > moveLimit + pState->center) {
        pState->position = moveLimit + pState->center;
        hitLimit = TRUE;
    }
    if (pState->rotation < -turnLimit) {
        pState->rotation = -turnLimit;
        hitLimit = TRUE;
    }
    if (pState->rotation > turnLimit) {
        pState->rotation = turnLimit;
        hitLimit = TRUE;
    }

    u8 wasBlocked = pState->blocked;
    pState->blocked = FALSE;
    if (hitLimit) {
        if (!wasBlocked) {
            StartAimSe(
                0x29, fn_80347B0C(pState->pController));
            StartAimSe(
                0x2A, fn_80347B0C(pState->pController));
        }
        pState->blocked = TRUE;
    } else if (moved) {
        if (pState->turnMode == 0) {
            pState->pSePlayer->StartSe(5, fn_80347B0C(pState->pController));
            pState->pSePlayer->StartSe(6, fn_80347B0C(pState->pController));
        } else {
            pState->pSePlayer->StartSe(7, fn_80347B0C(pState->pController));
            pState->pSePlayer->StartSe(8, fn_80347B0C(pState->pController));
        }
    }

    BOOL toggle = FALSE;
    if (pState->fast && (fn_80347850(pState->pController) ||
                         fn_80347960(pState->pController))) {
        toggle = TRUE;
        if (fn_80347960(pState->pController)) {
            pState->idleFrames = 0;
        }
    }
    if (!pState->fast && fn_80347850(pState->pController)) {
        toggle = TRUE;
    }

    if (toggle) {
        pState->fast = !pState->fast;
        pState->idleFrames = 0;
        if (pState->fast) {
            StartAimSe(
                0xD, fn_80347B0C(pState->pController));
            StartAimSe(
                0xE, fn_80347B0C(pState->pController));
        } else {
            StartAimSe(
                0xF, fn_80347B0C(pState->pController));
            StartAimSe(
                0x10, fn_80347B0C(pState->pController));
        }
    }

    if (pState->fast) {
        pState->idleFrames = 0;
    } else {
        pState->idleFrames++;
    }
}

} // extern "C"
