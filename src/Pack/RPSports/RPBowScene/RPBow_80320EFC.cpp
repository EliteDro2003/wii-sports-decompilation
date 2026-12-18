#include <Pack/RPSports/RPBowScene/bowling.h>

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

} // extern "C"
