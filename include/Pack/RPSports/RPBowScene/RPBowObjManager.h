#ifndef RP_SPORTS_BOW_OBJ_MANAGER_H
#define RP_SPORTS_BOW_OBJ_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

struct CameraProjection;
class RPBowAudience;
class RPBowBallModel;
class RPBowCamera;
class RPBowField;
class RPBowNPCBall;
class RPBowNPCPlayer;
class RPBowPinModel;
class RPBowPinsetter;
class RPBowPlayer;
class RPBowThrowLine;
class RPBowWaitPlayer;
class RPGrpProjectionObject;
class RPGrpShadowTexture;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Every object of the Bowling scene
 * @details All of them are RPBowDebugObjects. RPBowObjManager also goes through
 * them as one array of 120.
 */
struct SceneEntities {
    // total size: 0x1E0
    RPBowField* pField;                // offset 0x0, size 0x4
    RPBowPlayer* pPlayer;              // offset 0x4, size 0x4
    RPBowThrowLine* pThrowLine;        // offset 0x8, size 0x4
    void* pPins91;                     // offset 0xC, size 0x4, Power Throws
    RPBowPinModel* pPins[7];           // offset 0x10, size 0x1C
    RPBowBallModel* balls[7];          // offset 0x2C, size 0x1C, one per lane
    RPBowNPCPlayer* npcs[18];          // offset 0x48, size 0x48, three per lane
    RPBowWaitPlayer* pWaitPlayers[4];  // offset 0x90, size 0x10
    RPBowPinsetter* setters[7];        // offset 0xA0, size 0x1C, one per lane
    void* pGates[64];                  // offset 0xBC, size 0x100, RPBowGate
    RPBowNPCBall* pBallRacks[4];       // offset 0x1BC, size 0x10
    RPBowAudience* pAudiences[4];      // offset 0x1CC, size 0x10
    void* unkPtr_0x1DC;                // offset 0x1DC, size 0x4, stays NULL
};

/**
 * @brief Owns the models of the Bowling scene, and resets and draws them
 * @details RPBowScene creates one. RPBowObjManagerCreate makes the people with
 * their Miis and the pin setters. RPBowObjManagerLoadResource then makes the
 * other objects and loads all models. The current sequence sets the flags for
 * what its mode shows, and calls renderEntities each frame.
 */
class RPBowObjManager : public IRPSysHostIOSocket {
public:
    // total size: 0x218
    SceneEntities entities;            // offset 0x4, size 0x1E0

    // Set when created, and never changed
    u8 bDrawLane;                      // offset 0x1E4, size 0x1
    u8 pad_0x1E5;                      // offset 0x1E5, size 0x1, set, not read
    u8 bDrawNpcs;                      // offset 0x1E6, size 0x1
    u8 bDrawBalls;                     // offset 0x1E7, size 0x1
    u8 bDrawPins;                      // offset 0x1E8, size 0x1
    u8 bDrawPinSetters;                // offset 0x1E9, size 0x1
    u8 bDrawGates;                     // offset 0x1EA, size 0x1
    u8 bDrawBallRacks;                 // offset 0x1EB, size 0x1

    nw4r::math::MTX34* pClipper;       // offset 0x1EC, size 0x4, not a matrix:
                                       // see updateClipper

    // Set for the current mode
    u8 isPowerThrows;                  // offset 0x1F0, size 0x1, 91 pins
    u8 bShowLanePins;                  // offset 0x1F1, size 0x1, pPins
    u8 bShowPeople;                    // offset 0x1F2, size 0x1, and ball racks
    u8 bShowPinSetters;                // offset 0x1F3, size 0x1
    u8 bShowPins;                      // offset 0x1F4, size 0x1, any pins
    u8 pad_0x1F5[0x3];                 // offset 0x1F5, size 0x3

    // The cameras that project textures onto the two fields
    RPGrpProjectionObject* pProjection;    // offset 0x1F8, size 0x4
    RPGrpProjectionObject* pProjection91;  // offset 0x1FC, size 0x4

    void* pScene;                      // offset 0x200, size 0x4, not read
    u8 hasNpcs;                        // offset 0x204, size 0x1
    u8 pad_0x205[0x3];                 // offset 0x205, size 0x3
    RPGrpShadowTexture* pBallShadow;   // offset 0x208, size 0x4
    RPGrpShadowTexture* pPinShadow;    // offset 0x20C, size 0x4

    // Power Throws: the ball's shadow leans to the side that the ball is on
    float shadowLeanRange;             // offset 0x210, size 0x4, X of the ball
                                       // from which it leans fully
    float shadowLean;                  // offset 0x214, size 0x4, largest X of
                                       // the light's direction

    void setPowerThrows(u8 flag);
    void setPlayerHand(int playerIdx, u8 isRightHanded);
    void resetAllEntities();
    nw4r::math::MTX34* updateClipper(CameraProjection* proj,
                                     RPBowCamera* transform);
    void renderEntities(CameraProjection* proj, RPBowCamera* transform);
    void updateAllEntities();
    void updateVisibility(u32 state, float playerAlpha);
};

//! @}

#endif
