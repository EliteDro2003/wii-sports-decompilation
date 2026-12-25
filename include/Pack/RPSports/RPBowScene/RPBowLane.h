#ifndef RP_SPORTS_BOW_LANE_H
#define RP_SPORTS_BOW_LANE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

struct BowlingPhysicsData;
struct PhysicsBody;
struct PhysicsBodyState;
struct PinManager;
struct PinPhysicsBody;
class RPBowDebugRecord;
class RPBowPinsetter;
class RPSportsUtlModelRigid;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The collision mesh of a lane: a KCL file, and a copy of its header
 *
 * RPBowKCol.cpp fills this struct in. It uses its own types for the same bytes.
 */
struct BvhEntryHeader {
    // total size: 0x40
    u32 pEntry;           // offset 0x0, size 0x4 (address of child[0]:
                          // the header below, a copy of the file's)
    u32 child[4];         // offset 0x4, size 0x10 (positions, normals, prisms,
                          // blocks)
    f32 prismThickness;   // offset 0x14, size 0x4
    u32 areaMin[3];       // offset 0x18, size 0xC (three floats)
    u32 areaMask[3];      // offset 0x24, size 0xC
    u32 blockShift;       // offset 0x30, size 0x4
    u32 areaYShift;       // offset 0x34, size 0x4
    u32 areaZShift;       // offset 0x38, size 0x4
    f32 word3C;           // offset 0x3C, size 0x4 (use unknown)

    BvhEntryHeader() {
        pEntry = 0;
    }
};

/**
 * @brief The collision meshes of a lane, with some values from the tuning
 *
 * RPBowKColManager.cpp loads the meshes and tests spheres against them. The
 * members tuningNN hold the value at 0xNN of BowlingPhysicsData. No code that
 * reads them is known.
 */
struct LaneBvhData {
    // total size: 0x20
    float tuning10;           // offset 0x0, size 0x4
    float tuning20;           // offset 0x4, size 0x4
    float tuning24;           // offset 0x8, size 0x4
    float tuning28;           // offset 0xC, size 0x4
    float tuning2C;           // offset 0x10, size 0x4
    float backWallMinHeight;  // offset 0x14, size 0x4 (the back wall is ignored
                              // for anything lower)
    BvhEntryHeader* pLaneMesh;         // offset 0x18, size 0x4
    BvhEntryHeader* pPowerThrowsMesh;  // offset 0x1C, size 0x4
};

/**
 * @brief The state of one throw: the ball's motion, and what has happened to it
 *
 * Every lane has one. RPBowLane::SetPins clears it. The sequences and the
 * automatic players write the ball's pose here while it is held, and read here
 * how the throw goes.
 */
struct ThrowContext {
    // total size: 0x108

    enum EState {
        EState_Idle,    //!< The ball is not thrown yet
        EState_Rolling, //!< The ball rolls toward the pins
        EState_Impact,  //!< The ball hit a pin or passed the end of the pins
    };

    /**
     * @brief Sets the two epsilon limits and clears the two values after them
     */
    ThrowContext() {
        ballParamUnk10 = 1.1920929e-07f;
        ballRestSpeed = 1.1920929e-07f;
        ballDrag = 0.0f;
        ballParamUnk1C = 0.0f;
    }

    int throwState;                     // offset 0x0, size 0x4 (EState)
    nw4r::math::MTX34 ballMtx;          // offset 0x4, size 0x30
    nw4r::math::_VEC3 velocity;         // offset 0x34, size 0xC (per step)
    nw4r::math::_VEC3 spin;             // offset 0x40, size 0xC (around the
                                        // ball's own axes)
    nw4r::math::_VEC3 impactVelocity;   // offset 0x4C, size 0xC (when the
                                        // impact started. Power Throws
                                        // updates it in every step)
    u8 isOver;                          // offset 0x58, size 0x1
    u8 pad_0x59[0x3];                   // offset 0x59, size 0x3
    int impactFrames;                   // offset 0x5C, size 0x4 (since the
                                        // impact started)
    RPBowBallContact contact;           // offset 0x60, size 0x20 (copied into
                                        // every contact of the ball)

    // The ball's RPSportsUtlModelRigidParam
    u32 ballParamUnk0;                  // offset 0x80, size 0x4
    float ballMass;                     // offset 0x84, size 0x4
    float ballGravity;                  // offset 0x88, size 0x4
    float ballRadius;                   // offset 0x8C, size 0x4
    float ballParamUnk10;               // offset 0x90, size 0x4
    float ballRestSpeed;                // offset 0x94, size 0x4
    float ballDrag;                     // offset 0x98, size 0x4
    float ballParamUnk1C;               // offset 0x9C, size 0x4

    u8 isReplaySaveOff;                 // offset 0xA0, size 0x1
    u8 pad_0xA1[0x3];                   // offset 0xA1, size 0x3
    float speedKmh;                     // offset 0xA4, size 0x4 (ball speed
                                        // when it passed Z -120)
    u8 isSpeedMeasured;                 // offset 0xA8, size 0x1
    u8 isBackWallSoundPlayed;           // offset 0xA9, size 0x1
    u8 isGutterBall;                    // offset 0xAA, size 0x1
    u8 isGapSoundPlayed;                // offset 0xAB, size 0x1
    u8 isReplayRequested;               // offset 0xAC, size 0x1
    u8 pad_0xAD[0x3];                   // offset 0xAD, size 0x3
    int slowImpactFrames;               // offset 0xB0, size 0x4 (slow motion
                                        // for this many impact frames)
    u8 isDropped;                       // offset 0xB4, size 0x1 (dropped,
                                        // thrown backward or rolled back:
                                        // the ball slows down quickly)
    u8 pad_0xB5[0x3];                   // offset 0xB5, size 0x3
    int stoppedFrames;                  // offset 0xB8, size 0x4
    int stopTimer;                      // offset 0xBC, size 0x4 (0 until the
                                        // ball stops on the lane)
    int animationMode;                  // offset 0xC0, size 0x4 (see
                                        // RPBowLane::UpdatePinSetter)
    int frameCount;                     // offset 0xC4, size 0x4
    u8 isReplaySaved;                   // offset 0xC8, size 0x1
    u8 pad_0xC9[0x3];                   // offset 0xC9, size 0x3
    int stepCount;                      // offset 0xCC, size 0x4 (physics steps
                                        // while rolling)
    u8 isSlowMotion;                    // offset 0xD0, size 0x1
    u8 isBesideLane;                    // offset 0xD1, size 0x1
    u8 pad_0xD2[0x2];                   // offset 0xD2, size 0x2
    nw4r::math::VEC3 throwVelocity;     // offset 0xD4, size 0xC (the argument
                                        // of ThrowBall)

    // How far the ball has curved at the impact, from 0 to 1 (see
    // RPBowLaneStartImpact)
    float pinRadiusRate;                // offset 0xE0, size 0x4
    int impactSteps;                    // offset 0xE4, size 0x4
    float slopeRate;                    // offset 0xE8, size 0x4
    float ballHitRate;                  // offset 0xEC, size 0x4

    float ballHitResponse;              // offset 0xF0, size 0x4 (how much the
                                        // ball's hit turns a pin)
    float slopeBounce;                  // offset 0xF4, size 0x4 (bounce of the
                                        // pins on the slope behind them)
    u8 isBallReturned;                  // offset 0xF8, size 0x1 (rolled back to
                                        // the player)
    u8 isPinHit;                        // offset 0xF9, size 0x1
    u8 isGutterSoundPlayed;             // offset 0xFA, size 0x1
    u8 isEnding;                        // offset 0xFB, size 0x1 (Power Throws:
                                        // the replay is about to end)
    int nextEffect;                     // offset 0xFC, size 0x4 (index in
                                        // RPBowLane::effects)
    u8 isBackWallHit;                   // offset 0x100, size 0x1
    u8 pad_0x101[0x3];                  // offset 0x101, size 0x3
    int switchSteps;                    // offset 0x104, size 0x4 (Power Throws:
                                        // physics steps since the hidden switch
                                        // was hit, 0 if it was not)
};

/**
 * @brief The pin setter's sequence on a lane
 *
 * The functions are in RPBowPinsetterLane.cpp.
 */
struct PinSetterAnimation {
    // total size: 0x10
    int sequenceFrameCount;  // offset 0x0, size 0x4
    float sweeperDistance;   // offset 0x4, size 0x4 (moved toward negative Z,
                             // 0 before the sweep starts)
    float sweeperStartZ;     // offset 0x8, size 0x4 (pins closer to the
                             // player are pushed back, also without a sweep)
    u8 isNewRack;            // offset 0xC, size 0x1
    u8 pad_2025;             // offset 0xD, size 0x1
    u8 pad_2026;             // offset 0xE, size 0x1
    u8 pad_2027;             // offset 0xF, size 0x1
};

/**
 * @brief The ball in a replay frame. RPBowLane.cpp has the layout
 *
 * The constructor and the destructor are in RPBowScene.cpp.
 */
struct RPBowBallSnapshot {
    // total size: 0xE8
    f32 values[58];  // offset 0x0, size 0xE8

    RPBowBallSnapshot();
    ~RPBowBallSnapshot();
};

/**
 * @brief The throw in a replay frame
 *
 * The constructor and the destructor are in RPBowScene.cpp.
 */
struct RPBowThrowSnapshot {
    // total size: 0x108
    ThrowContext ThrowContext;  // offset 0x0, size 0x108

    RPBowThrowSnapshot();
    ~RPBowThrowSnapshot();
};

/**
 * @brief One bowling lane: its pins, its ball and the physics between them
 *
 * RPBowLaneManager owns the lanes of the normal game. The training modes use
 * RPBowLaneNagitaoshi (Power Throws) and RPBowLaneChallenge (Spin Control and
 * Picking Up Spares), which replace some of the virtual functions.
 *
 * One unit of length is 10 cm. The ball rolls toward negative Z. Each frame
 * runs a few physics steps (RPBowLaneCalcFrame). A step moves the ball and the
 * pins and resolves their collisions. Velocities are per step.
 *
 * The lane saves the last frames of the rolling ball, so that a replay can
 * start shortly before the impact.
 *
 * RPBowCollisionLane.cpp has the collision functions, and
 * RPBowPinsetterLane.cpp the ones of the pin setter.
 */
class RPBowLane : public IRPSysHostIOSocket {
public:
    // total size: 0x2080

    enum EType {
        EType_Standard,    //!< Normal game, or picking up spares
        EType_PowerThrows, //!< RPBowLaneNagitaoshi
        EType_SpinControl, //!< RPBowLaneChallenge
    };

    static const int REPLAY_FRAME_NUM = 15;
    static const int EFFECT_NUM = 16;

    virtual ~RPBowLane() {}

    virtual float GetPinCenterHeight(); // at 0x14
    virtual void ApplyTuning();         // at 0x18
    virtual void SetupPinRack();        // at 0x1C

    // The collision tests of one pin get its pose (pMtx), its pose of the step
    // before (pRestMtx) and the inverse of the pose (pInvMtx).

    virtual void CollidePinWithFloor(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx); // at 0x20

    //! @param active Whether the back wall counts
    virtual void CollidePinWithLane(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx, bool active); // at 0x24

    virtual void CollidePinWithBall(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx, f32 power); // at 0x28

    //! For the pins that have hit the floor or the slope behind the lane
    virtual void CollidePitPinWithBall(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx); // at 0x2C

    virtual void CollidePinWithSweeper(PinPhysicsBody* pPin,
                                       nw4r::math::MTX34* pMtx); // at 0x30
    virtual void MovePin(PinPhysicsBody* pPin,
                         BowlingPhysicsData* pData); // at 0x34
    virtual void CollidePins(BowlingPhysicsData* pData,
                             ThrowContext* pThrow); // at 0x38

    //! @param active Whether the back wall counts
    virtual void CollideBall(BowlingPhysicsData* pData, ThrowContext* pThrow,
                             bool active); // at 0x3C
    virtual bool IsPinFallen(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                             const nw4r::math::MTX34& rMtx); // at 0x40

    /**
     * @brief Saves what else the lane needs in a replay frame
     */
    virtual void SaveReplayExtra() {} // at 0x44

    /**
     * @brief Restores what SaveReplayExtra saved
     */
    virtual void RestoreReplayExtra() {} // at 0x48

    /**
     * @brief Gets how long the throw goes on after the hidden switch was hit
     *
     * @return Number of physics steps
     */
    virtual int GetSwitchWaitSteps() {
        return 0;
    } // at 0x4C

    PinManager* pPinManager;                // offset 0x4, size 0x4
    LaneBvhData* pLaneBvhData;              // offset 0x8, size 0x4
    RPBowPinsetter* pPinSetter;             // offset 0xC, size 0x4
    RPBowDebugRecord* ballHistory;          // offset 0x10, size 0x4
    int pinCount;                           // offset 0x14, size 0x4
    RPSportsUtlModelRigid* pBall;           // offset 0x18, size 0x4
    void* pSoundObject;                     // offset 0x1C, size 0x4 (an
                                            // RPBowSoundObject)

    // The saved replay frames, used as a ring. Side lanes have no pins here.
    RPBowBallSnapshot ballSnapshots[REPLAY_FRAME_NUM];   // offset 0x20, size
                                                         // 0xD98
    RPBowThrowSnapshot throwSnapshots[REPLAY_FRAME_NUM]; // offset 0xDB8, size
                                                         // 0xF78
    PinPhysicsBody* pinSnapshots[100];      // offset 0x1D30, size 0x190 (one
                                            // array of frames per pin)
    int replaySlot;                         // offset 0x1EC0, size 0x4 (next to
                                            // write)
    int replayCount;                        // offset 0x1EC4, size 0x4 (frames
                                            // saved in this throw)

    // What the player does to the rolling ball. Each input happens in the step
    // whose number is saved with it. The number is -1 if there is none.
    nw4r::math::VEC3 pushOffset;            // offset 0x1EC8, size 0xC (from the
                                            // center, in ball radii)
    nw4r::math::VEC3 pushForce;             // offset 0x1ED4, size 0xC
    int pushStep;                           // offset 0x1EE0, size 0x4
    int spinFlipStep;                       // offset 0x1EE4, size 0x4 (only
                                            // ever set to -1)
    nw4r::math::VEC3 newSpin;               // offset 0x1EE8, size 0xC
    int newSpinStep;                        // offset 0x1EF4, size 0x4

    ThrowContext throwContext;              // offset 0x1EF8, size 0x108
    PinStatus pinStatus;                    // offset 0x2000, size 0x14 (the
                                            // pins before the throw)
    float laneXOffset;                      // offset 0x2014, size 0x4
    PinSetterAnimation setterAnimation;     // offset 0x2018, size 0x10
    int laneType;                           // offset 0x2028, size 0x4 (EType)
    void* pUnused;                          // offset 0x202C, size 0x4
    RPSysEffect* effects[EFFECT_NUM];       // offset 0x2030, size 0x40 (pin
                                            // hits, used as a ring)
    bool hasPinEffects;                     // offset 0x2070, size 0x1
    bool showEffects;                       // offset 0x2071, size 0x1
    u8 pad_0x2071[0x2];                     // offset 0x2072, size 0x2

    // Above -100, only the first frame past Z 0 is saved for the replay. The
    // name is a guess: nothing uses the value for anything else.
    float replaySaveZ;                      // offset 0x2074, size 0x4
    bool isSideLane;                        // offset 0x2078, size 0x1 (an
                                            // automatic player's lane)
    u8 pad_0x2079[0x3];                     // offset 0x2079, size 0x3
    int remoteFlag;                         // offset 0x207C, size 0x4 (the Wii
                                            // Remotes that play the sounds)

    void Init(int type, int num, float xOffset, RPBowPinsetter* pSetter);
    void SetDefaultTuning();
    void Reset();
    void SetPins(PinStatus* pStatus);
    void Update();
    void DebugDraw();
    nw4r::math::VEC3 GetBallPos() {
        return nw4r::math::VEC3(throwContext.ballMtx._03,
                                throwContext.ballMtx._13,
                                throwContext.ballMtx._23);
    }
    nw4r::math::VEC3 GetBallAxisX() {
        return nw4r::math::VEC3(throwContext.ballMtx._00,
                                throwContext.ballMtx._10,
                                throwContext.ballMtx._20);
    }
    nw4r::math::VEC3 GetBallAxisY() {
        return nw4r::math::VEC3(throwContext.ballMtx._01,
                                throwContext.ballMtx._11,
                                throwContext.ballMtx._21);
    }
    nw4r::math::VEC3 GetBallAxisZ() {
        return nw4r::math::VEC3(throwContext.ballMtx._02,
                                throwContext.ballMtx._12,
                                throwContext.ballMtx._22);
    }
    void QueueBallPush(const nw4r::math::VEC3* pOffset,
                       const nw4r::math::VEC3* pForce);
    void QueueBallSpin(const nw4r::math::VEC3* pSpin);
    int IsThrowOver();
    void UpdateBallState();
    void ThrowBall(nw4r::math::VEC3* pVel, u8 isDropped);
    void GetFriction(BowlingPhysicsData* pData, float* pStatic, float* pKinetic,
                     float z);
    void DebugDrawFriction(BowlingPhysicsData* pData);

    void ResetPinSetter(bool isNewRack);
    void StartPinSetter(int isNewRack);
    int UpdatePinSetter();
    int IsPinSetterActive();
    void fn_803345F0();

    RPBowLane() : IRPSysHostIOSocket() {}
};

//! @}

#endif
