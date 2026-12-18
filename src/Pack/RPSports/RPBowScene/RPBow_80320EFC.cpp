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

// The second sound object at 0x530 of the aim state. Its vtable pointer
// sits at 0x78, after the data of its first base.
class RPBowAimSeObject {
public:
    u8 _00[0x78];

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
    virtual void SetPosition(const nw4r::math::VEC3& rPos) = 0; // at 0x48
    virtual void Slot4C() = 0;
    virtual void Slot50() = 0;
    virtual void Slot54() = 0;
    virtual void Slot58() = 0;
    virtual void Slot5C() = 0;
    virtual void StopSe(u32 id, int frames) = 0; // at 0x60

    u8 _7C[0x4];
    u32 playerFlag; // at 0x80
};

// The swing tracker at 0x518 of the aim state
struct RPBowAimSwing {
    u8 _00[0x10];
    u8 active;      // at 0x10
    u8 spinReady;   // at 0x11
    u8 speedReady;  // at 0x12
    u8 releasedNow; // at 0x13
    int speedMode;  // at 0x14
    u8 reversed;    // at 0x18
    u8 _19[0x3];
    int phase;      // at 0x1C
    u8 _20[0x4];
    f32 tilt;       // at 0x24
    f32 angle;      // at 0x28
    u8 _2C[0x20];
    f32 power;      // at 0x4C
    u8 _50[0x8];
    f32 speed;      // at 0x58
    f32 spin;       // at 0x5C
};

// The ball holder at 0x520 of the aim state
struct RPBowAimHolder {
    u8 _00[0x38];
    f32 power; // at 0x38
    u8 weak;   // at 0x3C
    u8 active; // at 0x3D
};

// The aim state of the throw (same layout as BowlerContext)
struct RPBowAimState {
    u8 _00[0x4];
    f32 curveScale;      // at 0x4
    f32 curveLow;        // at 0x8
    f32 curveHigh;       // at 0xC
    u8 _10[0x444];
    f32 moveStep;        // at 0x454
    f32 turnStep;        // at 0x458
    f32 fastMoveStep;    // at 0x45C
    f32 fastTurnStep;    // at 0x460
    f32 sensitivity;     // at 0x464
    f32 swingScale;      // at 0x468
    f32 moveLimit;       // at 0x46C
    f32 turnLimit;       // at 0x470
    u8 _474[0x4];
    f32 minSpeed;        // at 0x478
    f32 maxSpeedRatio;   // at 0x47C
    nw4r::math::VEC3 spinAxis; // at 0x480
    nw4r::math::VEC3 spinBase; // at 0x48C
    u8 _498[0x3C];
    f32 liftScale;       // at 0x4D4
    int holdFrames;      // at 0x4D8
    f32 speedBlend;      // at 0x4DC
    f32 laneHalfWidth;   // at 0x4E0
    f32 aimOffset;       // at 0x4E4
    f32 aimDepth;        // at 0x4E8
    f32 rotation;        // at 0x4EC
    f32 position;        // at 0x4F0
    int turnMode;        // at 0x4F4
    u8 locked;           // at 0x4F8
    u8 thrown;           // at 0x4F9
    u8 released;         // at 0x4FA
    u8 spinSet;          // at 0x4FB
    u8 _4FC;
    u8 speedSet;         // at 0x4FD
    u8 leftHanded;       // at 0x4FE
    u8 _4FF;
    f32 center;          // at 0x500
    u8 _504[0x4];
    int hitSide;         // at 0x508
    bool fast;           // at 0x50C
    u8 _50D[0x3];
    int idleFrames;      // at 0x510
    u8 blocked;          // at 0x514
    u8 curve;            // at 0x515
    u8 _516[0x2];
    RPBowAimSwing* pSwing;       // at 0x518
    LaneContext* pLane;          // at 0x51C
    RPBowAimHolder* pHolder;     // at 0x520
    void* pController;           // at 0x524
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
extern "C" bool fn_803479A8(void* pController);

extern "C" int fn_80324584(LaneContext* pLane, const nw4r::math::VEC3* pPos,
                           const nw4r::math::VEC3* pDir, f32 offset);
extern "C" void fn_8034771C(void* pController, f32 radius, f32 sensitivity);
extern "C" s32 fn_803476EC(void* pController);
extern "C" nw4r::math::VEC3 fn_80347638(void* pController, int index);
extern "C" bool fn_8031C3C0(RPBowAimSwing* pSwing);
extern "C" void fn_8031C3F8(RPBowAimSwing* pSwing, nw4r::math::VEC3* pPoints,
                            int count, BOOL held, u8 leftHanded, f32 scale);
extern "C" bool fn_8031C388(RPBowAimSwing* pSwing, f32* pPower, int* pFrame);
extern "C" void fn_803475E4(void* pController, f32 power, int frame);
extern "C" void fn_8031FDA8(RPBowAimHolder* pHolder);
extern "C" void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowAimHolder* pHolder);
extern "C" nw4r::math::VEC3 fn_8031FCB4(RPBowAimHolder* pHolder);
extern "C" f32 fn_80321F0C(const RPBowAngleMaps* pMaps, f32 rad);
extern "C" f32 fn_80321FB0(void* pThis, f32 column, f32 row);

// Speed values of the Bowling Excel file
struct RPBowExcelSpeeds {
    u8 _00[0x1BB4];
    f32 values[]; // at 0x1BB4
};

// The number of speed values
extern const s32 lbl_804C5DCC;

// Keeps an angle within -pi to pi
static inline f32 WrapAngle(f32 angle) {
    while (angle > 6.28318f) {
        angle -= 6.28318f;
    }
    while (angle < -6.28318f) {
        angle += 6.28318f;
    }
    if (angle > 3.14159f) {
        angle = -3.14159f + (angle - 3.14159f);
    }
    if (angle < -3.14159f) {
        angle = 3.14159f - (-angle - 3.14159f);
    }
    return angle;
}

// Turns a direction about the vertical axis
static inline nw4r::math::VEC3 RotateDir(nw4r::math::VEC3 dir, f32 angle) {
    nw4r::math::MTX34 rot;
    nw4r::math::MTX34RotXYZRad(&rot, 0.0f, angle, 0.0f);
    nw4r::math::VEC3TransformNormal(&dir, &rot, &dir);
    return dir;
}

// The ball velocity kept by the lane
static inline nw4r::math::VEC3 GetBallVelocity(LaneContext* pLane) {
    return *reinterpret_cast<nw4r::math::VEC3*>(
        &pLane->throwContext.pad_0x34[0xC]);
}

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

#pragma push
#pragma dont_inline on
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
#pragma pop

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
f32 fn_80321FB0(void* /* pThis */, f32 column, f32 row) {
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
 * @brief Tracks the swing and launches the ball when it is released
 *
 * TODO: Partial match. The logic follows the original, but the stack frame is
 * 0x10 larger and most local slots differ (the pos and dir vectors, the
 * fn_80347638 result and the swing points).
 */
void fn_8032212C(RPBowAimState* pState) {
    if (!pState->locked) {
        f32 c = -(f32)std::cos(pState->rotation);
        f32 sn = (f32)std::sin(pState->rotation);
        nw4r::math::VEC3 dir(sn, 0.0f, c);
        nw4r::math::VEC3 pos(pState->position, 0.0f, pState->aimDepth);
        pState->hitSide = fn_80324584(
            pState->pLane, &pos, &dir,
            pState->leftHanded ? -pState->aimOffset : pState->aimOffset);
    }

    fn_8034771C(pState->pController, 0.0f, pState->sensitivity);
    int count = fn_803476EC(pState->pController);
    if (count > 16) {
        count = 16;
    }

    nw4r::math::VEC3 points[16];
    for (int i = 0; i < count; i++) {
        points[i] = fn_80347638(pState->pController, count - i - 1);
    }

    fn_8031C3C0(pState->pSwing);
    BOOL held = FALSE;
    if (fn_803479A8(pState->pController) &&
        pState->idleFrames > pState->holdFrames) {
        held = TRUE;
    }
    fn_8031C3F8(pState->pSwing, points, count, held, pState->leftHanded,
                pState->swingScale);

    f32 power;
    int frame;
    if (fn_8031C388(pState->pSwing, &power, &frame)) {
        fn_803475E4(pState->pController, power, frame);
    }

    RPBowAimSwing* pSwing = pState->pSwing;
    u8 releasedNow = pSwing->releasedNow;
    pSwing->releasedNow = 0;
    if (releasedNow) {
        fn_8031FDA8(pState->pHolder);
        pState->locked = 1;
        StartAimSe(9, fn_80347B0C(pState->pController));
        StartAimSe(10, fn_80347B0C(pState->pController));
    }

    pSwing = pState->pSwing;
    RPBowAimHolder* pHolder = pState->pHolder;
    pHolder->power = pSwing->power;
    pHolder->weak = pSwing->phase <= 2;
    pHolder->active = pSwing->active;

    pSwing = pState->pSwing;
    if (pSwing->phase >= 4 && pSwing->tilt > -1.2217295f &&
        pSwing->tilt < 3.0543237f) {
        pState->curve = 1;
    }

    if (!pState->thrown) {
        nw4r::math::MTX34 mtx;
        fn_8031EFE4(&mtx, pState->pHolder);
        pState->pLane->throwContext.ballMtx = mtx;

        pSwing = pState->pSwing;
        if (pSwing->active) {
            if (pSwing->speed > pState->minSpeed) {
                f32 angle;
                if (pState->curve) {
                    angle = WrapAngle(pSwing->angle);
                } else {
                    angle = 3.0543237f;
                }

                f32 launch;
                if (angle > 1.570795f) {
                    angle = 1.570795f + angle;
                    launch = pState->curveHigh * (3.14159f - angle) + angle;
                } else if (angle < -1.570795f) {
                    launch = pState->curveLow;
                } else {
                    launch = -(1.570795f - angle) * pState->curveScale + 3.14159f;
                }

                f32 lc = (f32)std::cos(launch);
                f32 ls = (f32)std::sin(launch);
                nw4r::math::VEC3 vel(0.0f, ls, lc);
                if (pState->pSwing->reversed) {
                    pState->released = 1;
                    vel = -vel;
                }

                f32 speed = pState->pSwing->speed;
                int idx = (int)speed;
                f32 frac = speed - idx;
                if (idx < 0) {
                    idx = 0;
                }

                RPBowExcelSpeeds* pSpeeds = static_cast<RPBowExcelSpeeds*>(
                    RPBowExcelData::sInstance->pGlobalFile);
                f32 scale;
                if (idx >= lbl_804C5DCC - 1) {
                    scale = pSpeeds->values[lbl_804C5DCC - 1];
                } else {
                    scale = frac * (pSpeeds->values[idx + 1] - pSpeeds->values[idx]) +
                            pSpeeds->values[idx];
                }

                vel *= scale;
                nw4r::math::VEC3 out = RotateDir(
                    nw4r::math::VEC3(vel.x, vel.y * pState->liftScale, vel.z),
                    -pState->rotation);
                pState->pLane->fn_80324DD0(&out, pState->released);
            } else {
                nw4r::math::VEC3 tiny(0.0f, -0.0001f, 0.0f);
                pState->released = 1;
                nw4r::math::VEC3 out = tiny;
                pState->pLane->fn_80324DD0(&out, pState->released);
            }

            pState->pSeObject->StopSe(3, 0);
            pState->pSeObject->StopSe(4, 0);
            pState->thrown = 1;
        }
    }

    if (!pState->spinSet && pState->pSwing->spinReady) {
        pSwing = pState->pSwing;
        f32 speed = pSwing->speed;
        f32 spin = 10.0f * pSwing->spin;
        f32 angle = WrapAngle(pSwing->angle);
        f32 curve = fn_80321F0C(reinterpret_cast<RPBowAngleMaps*>(pState), angle);
        f32 amount = fn_80321FB0(pState, speed, spin) * curve;

        nw4r::math::VEC3 spinVec = pState->spinBase * amount;
        nw4r::math::VEC3 axis = pState->spinAxis;
        if (!pState->leftHanded) {
            axis.x *= -1.0f;
            spinVec.x *= -1.0f;
        }
        if ((pState->leftHanded && pState->hitSide) ||
            (!pState->leftHanded && !pState->hitSide)) {
            axis.x *= -1.0f;
            spinVec.x *= -1.0f;
        }

        nw4r::math::MTX34 rot;
        nw4r::math::MTX34RotXYZRad(&rot, 0.0f, -pState->rotation, 0.0f);
        nw4r::math::VEC3TransformNormal(&spinVec, &rot, &spinVec);
        nw4r::math::VEC3TransformNormal(&axis, &rot, &axis);
        pState->pLane->fn_80324B50(&axis, &spinVec);
        pState->spinSet = 1;
    }

    pSwing = pState->pSwing;
    if (pSwing->speedReady && !pState->speedSet) {
        if (pSwing->speedMode == 2) {
            nw4r::math::VEC3 vel = GetBallVelocity(pState->pLane);
            f32 len = nw4r::math::VEC3Len(&vel);
            if (len / pState->pSwing->speed > pState->maxSpeedRatio) {
                nw4r::math::VEC3Normalize(&vel, &vel);
                vel *= pState->speedBlend *
                           (pState->maxSpeedRatio * pState->pSwing->speed - len) +
                       len;

                f32 x = 10.0f * pState->pSwing->spin;
                int idx = (int)x;
                f32 frac = x - idx;
                if (idx < 0) {
                    idx = 0;
                }

                RPBowExcelTable* pTable = static_cast<RPBowExcelTable*>(
                    RPBowExcelData::sInstance->pGlobalFile);
                f32 blend;
                if (idx >= lbl_804C5DC8 - 1) {
                    blend = pTable->rows[lbl_804C5DC8 - 1][7];
                } else {
                    blend = frac * (pTable->rows[idx + 1][7] - pTable->rows[idx][7]) +
                            pTable->rows[idx][7];
                }

                vel = GetBallVelocity(pState->pLane) +
                      (vel - GetBallVelocity(pState->pLane)) * blend;
                pState->pLane->fn_80324B18(&vel);
            }
        }
        pState->speedSet = 1;
    }

    nw4r::math::VEC3 offset(0.0f, 4.0f, 0.0f);
    pState->pSeObject->SetPosition(fn_8031FCB4(pState->pHolder) + offset);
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
