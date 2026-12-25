#ifndef RP_SPORTS_BOX_BOXER_H
#define RP_SPORTS_BOX_BOXER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunch.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlAccAnalyzer.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RPUtlDohObjBase.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxMtxBlendHit;
class RPBoxSpring;
class RPBoxMtxBlendArm;
class RPBoxMtxBlendLoop;
class RPBoxAvoid;
class RPBoxBallManager;
class RPBoxCameraNormal;
class RPBoxCombination;
class RPBoxCondition;
class RPBoxCtrl;
class RPBoxEffect;
class RPBoxField;
class RPBoxGlove;
class RPBoxLeg;
class RPBoxPosture;
struct RPBoxPunchHit;
class RPBoxSandbag;
class RPBoxStamina;
class RPBoxWeave;
class RPBox_803048BC;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Something that a punch can hit: a boxer or a sandbag
 */
class RPBoxHitTarget {
public:
    virtual ~RPBoxHitTarget() {} // at 0x8

    /**
     * @brief Takes a punch
     *
     * @param pPunch Punch
     * @param linRate Scale of the push
     * @param angRate Scale of the turn
     * @return Whether the punch knocked the boxer down or broke the sandbag
     */
    virtual BOOL Hit(const RPBoxPunchHit* pPunch, f32 linRate,
                     f32 angRate) = 0; // at 0xC
    /**
     * @brief Gets the offset from a line to the nearest point that it can hit
     *
     * @param[out] pOffset Offset from the start of the line
     * @param rPos Start of the line
     * @param rDir Direction of the line
     */
    virtual void GetTarget(nw4r::math::VEC3* pOffset,
                           const nw4r::math::VEC3& rPos,
                           const nw4r::math::VEC3& rDir) = 0; // at 0x10
};

/**
 * @brief What the controller or the CPU wants one arm to do
 */
struct RPBoxArmInput {
    enum {
        EFlag_Punch = 1 << 3,
        EFlag_MittOut = 1 << 4,  //!< The trainer holds its mitt out
        EFlag_CloseA = 1 << 6,   //!< Swing for a hook or an uppercut
        EFlag_CloseB = 1 << 7,   //!< Same, RPBoxAccAnalyzer never finds it
        EFlag_OldTilt = 1 << 8,  //!< The tilt is the one of the last frame
    };

    nw4r::math::VEC3 tilt; // at 0x0, up axis of the controller
    u32 flags;             // at 0xC
    u8 punchKind;          // at 0x10, RPBoxAccAnalyzer::EPunch, never read
    f32 power;             // at 0x14, from 0 to 1
};

/**
 * @brief Settings of the rigid body of a part
 */
struct RPBoxRigidParam {
    f32 mass;               // at 0x0
    nw4r::math::_VEC3 size; // at 0x4, for the inertia
    f32 spring;             // at 0x10
    f32 damping;            // at 0x14
    f32 angRate;            // at 0x18, how much the spring turns the part
    f32 gravity;            // at 0x1C, part of the gravity that acts on it
};

/**
 * @brief Limits of the guard pose
 * @details The angles are in half turns, for a tilt of 1, 0 and -1.
 */
struct RPBoxGuardParam {
    nw4r::math::_VEC3 shoulder; // at 0x0, position of the left shoulder
    nw4r::math::_VEC3 cross;    // at 0xC, X shift for a lean to this side
    nw4r::math::_VEC3 inside;   // at 0x18, X limit inwards and Y limit down
    nw4r::math::_VEC3 outside;  // at 0x24, X limit outwards and Y limit up
    nw4r::math::_VEC3 maxAngle; // at 0x30
    nw4r::math::_VEC3 midAngle; // at 0x3C
    nw4r::math::_VEC3 minAngle; // at 0x48
};

//! Direction of each RPBoxSide along the X axis of the boxer: +X is its left
extern const s8 gRPBoxSideSigns[];

/**
 * @brief Position and rotation
 */
struct RPBoxPose {
    nw4r::math::VEC3 pos;  // at 0x0
    nw4r::math::MTX34 mtx; // at 0xC
};

/**
 * @brief Boxer: a player, a CPU opponent or the trainer
 * @details RPBoxObjManager owns the boxers and picks their EMode from the state
 * of RPBoxMain. A boxer owns its input, stamina, health, posture, camera,
 * model and effects, and six body parts: head, upper body, arms and legs.
 *
 * The pose of a part is made of three layers:
 * - the pose calculated from the tilt of the controllers and from the punch,
 * - the animation of the model, faded in by BlendMgr,
 * - a rigid body, which takes over after a hit and in a fall (mPhysicsMgr).
 *
 * A frame runs Calc (input and actions), CalcPhysics (poses), then for each
 * simulation step CalcCollision, ClearHits, the collision tests and
 * ApplyCollision, and last Entry (matrices, camera, model and effects).
 */
class RPBoxBoxer : public RPUtlDohObjBase, public RPBoxHitTarget {
public:
    class BodyPart;
    class Head;
    class Body;
    class Arm;
    class BlendMgr;

    /**
     * @brief Part of the match or the training, set by RPBoxObjManager
     */
    enum EMode {
        EMode_Intro = 1,  //!< Pose at the start, also before a training
        EMode_RoundStart, //!< Walks to the center
        EMode_Ready,      //!< Waits for the start of the round
        EMode_Fight,      //!< Also the player in a training
        EMode_Down,       //!< One of the boxers is down
        EMode_RoundEnd,
        EMode_Judge,
        EMode_Win,
        EMode_Lose,
        EMode_Mitt,        //!< Trainer in the mitt training
        EMode_Ball,        //!< Trainer in the ball training
        EMode_Sandbag,     //!< Trainer in the sandbag training
        EMode_TrainingEnd, //!< Player after a training
        EMode_TrainerWait, //!< Trainer before a training, and after sandbags
    };

    /**
     * @brief How the boxer takes part in the current mode, see mModeFlags
     */
    enum {
        EFlag_CanDodge = 1 << 0,
        EFlag_CanDamage = 1 << 1, //!< Hits take health
        EFlag_UseStamina = 1 << 2, //!< See EBoxerIs_UseStamina
        EFlag_CanPunch = 1 << 3,
        EFlag_ShowHands = 1 << 4, //!< See IsHandVisible
        EFlag_Training = 1 << 5,
        EFlag_LeftHand = 1 << 6,    //!< The left hand is the main hand
        EFlag_SmallGloves = 1 << 7, //!< Small colliders, for the ball training
        EFlag_HideBody = 1 << 8,    //!< See IsBodyVisible, never set
        EFlag_Champion = 1 << 10,   //!< Wears the gloves of a champion
    };

    /**
     * @brief What the boxer may do, see mControl
     */
    enum {
        EControl_Fight,
        EControl_Show,    //!< Punches are only for show and cannot hit
        EControl_NoPunch, //!< The hands move, but punches are ignored
        EControl_Free,    //!< Punches do not aim and reach half as far
        EControl_None,    //!< The input is ignored
        EControl_Mitt,    //!< Trainer with the mitts, nothing tests for it
    };

    /**
     * @brief What the boxer is doing
     * @details Arm::EAction has the same thing for one arm.
     */
    enum EAction {
        EAction_0,
        EAction_Fight, //!< Guards and punches
        EAction_Hit,   //!< Staggers after a hit
        EAction_3,     //!< Not used
        EAction_Down,
        EAction_GetUp,
        EAction_Stand, //!< Like EAction_Fight, outside of the fight
        EAction_7,     //!< Never set
        EAction_8,     //!< Never set
        EAction_Idle,  //!< Plays the idle motion while the judges decide
        EAction_Mitt,
        EAction_Ball,
        EAction_Sandbag,
        EAction_TrainerWait,
        EAction_Pose, //!< Holds a pose before the match and after it
    };

    /**
     * @brief How much the rigid bodies move the parts, see mPhysicsMgr
     */
    enum EBlend {
        EBlend_None,
        EBlend_Hit, //!< Head and upper body give way to a hit
        EBlend_Fall,
        EBlend_GetUp,
        EBlend_4, //!< Never set
        EBlend_Recover,
        EBlend_RecoverArms, //!< Only the arms recover
        EBlend_Clear,       //!< Takes all parts back at once
    };

    /**
     * @brief Questions for IsAction
     * @details "Start" means that it became true in this frame. "Its" is about
     * this boxer.
     *
     * RPBoxDirector never turns the stamina on, and never lets two punches meet
     * (see its mFlags). The stamina stays full, so no boxer gets tired. The
     * code for all of that is still there.
     */
    enum {
        EBoxerIs_Free,             //!< Does EAction_Fight or EAction_Stand
        EBoxerIs_PunchDodged,      //!< Its punch was dodged and still runs
        EBoxerIs_Dodge,            //!< Dodged a punch that still runs
        EBoxerIs_PunchDodgedStart,
        EBoxerIs_DodgeStart,
        EBoxerIs_CanDodge,
        EBoxerIs_LeavePunch,       //!< Has just left the path of a punch
        EBoxerIs_DownStart,
        EBoxerIs_Down,             //!< Falls or lies on the floor
        EBoxerIs_OnFloor,          //!< The fall is over
        EBoxerIs_GetUpStart,
        EBoxerIs_GetUp,
        EBoxerIs_GotUp,            //!< Is up, and its life ring is gone
        EBoxerIs_Hit,              //!< A punch hit its head or body
        EBoxerIs_Punch,            //!< An arm punches or returns
        EBoxerIs_PunchGo,          //!< A punch is on its way
        EBoxerIs_PunchStart,
        EBoxerIs_PunchResult,      //!< Its punch met something in this frame
        EBoxerIs_PunchMiss,        //!< Its punch met nothing
        EBoxerIs_TiredStart,       //!< Never true
        EBoxerIs_Counter,          //!< It landed a counter
        EBoxerIs_DodgeCounter,     //!< It landed a counter after a dodge
        EBoxerIs_KnockDown,        //!< It knocked the other boxer down
        EBoxerIs_StrongHit,        //!< Counter, hard hit or knockdown
        EBoxerIs_MeetPunch,        //!< Its punch met a punch, never true
        EBoxerIs_HardHit,          //!< It landed a punch of high damage
        EBoxerIs_Exhausted,        //!< Hit a glove tired, never true
        EBoxerIs_Block,            //!< A punch touched its guard
        EBoxerIs_Guard,            //!< Both arms guard
        EBoxerIs_Tired,            //!< Both arms are tired, never true
        EBoxerIs_ArmTired,         //!< An arm is tired, never true
        EBoxerIs_CanPunch,
        EBoxerIs_UseStamina,       //!< The mode lets actions cost stamina
        EBoxerIs_CanDamage,        //!< Hits take health
        EBoxerIs_GlovesApart,
        EBoxerIs_HitBall,          //!< A ball hit it
        EBoxerIs_FloorFirst,       //!< Its body has just reached the floor
        EBoxerIs_MittFoul,         //!< A mitt that was not held out was hit
        EBoxerIs_CounterOpen,      //!< Its punch leaves it open to a counter
        EBoxerIs_DodgeCounterOpen, //!< Same, because the punch was dodged
    };

public:
    RPBoxBoxer(int no);
    virtual ~RPBoxBoxer(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void CalcPhysics();  // at 0x1C
    virtual void Entry();        // at 0x20
    virtual void Exit();         // at 0x24

    virtual BOOL Hit(const RPBoxPunchHit* pPunch, f32 linRate, f32 angRate);
    virtual void GetTarget(nw4r::math::VEC3* pOffset,
                           const nw4r::math::VEC3& rPos,
                           const nw4r::math::VEC3& rDir);

    void ResetLate();

    Arm* GetSideArm(int side) const {
        return mpArms[side];
    }
    RPBoxLeg* GetSideLeg(int side) const {
        return mpLegs[side];
    }
    Arm*& GetArm(int side) {
        return mpArms[side];
    }
    /**
     * @brief Gets an arm, same as GetArm
     */
    // MATCH: Three places need the pointer step instead of an index, and
    // RPBoxBlendMgr::Calc needs a parameter that is an enum.
    Arm* GetArmStep(RPBoxSide side) {
        Arm** ppArm = mpArms;
        ppArm += side;
        return *ppArm;
    }
    /**
     * @brief Gets the arm of the latest punch
     */
    Arm* GetPunchArm() const {
        return mpArms[mPunchSide];
    }
    /**
     * @brief Gets how fast the boxer can move
     * @details Zero during a punch, then it rises to one.
     */
    f32 GetMoveRate() const {
        return mMoveRate;
    }
    /**
     * @brief Slows a movement down during a punch and right after it
     */
    f32 ScaleSpeed(f32 speed) const {
        return speed * GetMoveRate();
    }
    /**
     * @brief Gets how hard the boxer drives the other one back
     * @details From -1 to 1. Hits raise it, misses and touched gloves lower it.
     */
    f32 GetPush() const {
        return mPush;
    }

    bool IsAction(int action) const;
    BOOL IsOwnView();
    BOOL IsXluSnap();
    BOOL IsBodyVisible();
    BOOL IsHandVisible(int side) const;

    /**
     * @brief Gets how close together the gloves of this boxer are, 0 to 1
     */
    f32 GetGloveNearRatio() const {
        return mGloveNearRatio;
    }
    bool IsTraining() const {
        return mModeFlags & EFlag_Training;
    }
    bool IsLeftHand() const {
        return mModeFlags & EFlag_LeftHand;
    }
    /**
     * @brief Gets the side of the main hand
     */
    RPBoxSide GetMainSide() const {
        return static_cast<RPBoxSide>(((mModeFlags >> 6) & 1) ^ 1);
    }
    BOOL IsRightHand() const {
        return !(mModeFlags & EFlag_LeftHand);
    }

    f32 GetLegRatio() const;
    f32 GetLegLinRate() const;
    f32 GetLegAngRate() const;
    f32 GetFloorHeight() const;

    void StoreReplay(u16 index);
    void ApplyReplay(f32 index);

    void UserDraw() const;
    void UserDraw2D();

    void CalcCollision();
    void ClearHits();
    void CollideBoxer(RPBoxBoxer* pBoxer, BOOL first);
    void CollideField(RPBoxField* pField);
    void CollideSelf();
    void ApplyCollision();

    /**
     * @brief Gets the number of this boxer, 2 is the trainer
     */
    int GetNo() const {
        return mNo;
    }

    /**
     * @brief Sets where the boxer shows and how it takes part
     *
     * @param view3D View of its own camera, -1 without one
     * @param view2D View for its 2D effects, -1 without one
     * @param isPlayer Whether a player controls it
     * @param flags See mModeFlags
     */
    void SetView(s8 view3D, s8 view2D, bool isPlayer, u16 flags) {
        mView3D = view3D;
        mView2D = view2D;
        mIsPlayer = isPlayer;
        mModeFlags = flags;
    }

    /**
     * @brief Where the boxer shows and how it takes part
     */
    struct View {
        s8 view3D;     // at 0x0
        s8 view2D;     // at 0x1
        bool isPlayer; // at 0x2
        u16 flags;     // at 0x4
    };

    const View& GetView() const {
        return mView;
    }
    void SetView(const View& rView) {
        SetView(rView.view3D, rView.view2D, rView.isPlayer, rView.flags);
    }

private:
    inline void CalcMatrix(const nw4r::math::MTX34* pMtx);
    inline void SetPosition(const nw4r::math::MTX34* pMtx);
    void Restart();
    void CalcMode();
    void CalcAction();
    void CalcGuardParam();
    void CalcBlend();
    void CalcLook();

public:
    int mNo;                          // at 0x14, 2 is the trainer
    //! 0 for the first boxer, 1 for the second or the trainer
    u8 mSlot;                         // at 0x18
    u8 unk19;                         // at 0x19, never used
    union {
        View mView;                       // at 0x1A
        struct {
            s8 mView3D;                   // at 0x1A
            s8 mView2D;                   // at 0x1B
            bool mIsPlayer;               // at 0x1C
            u16 mModeFlags;               // at 0x1E
        };
    };
    RPBoxArmInput mInputs[2];         // at 0x20
    RPBoxStateMgr<EMode> mStateMgr;   // at 0x50
    int mControl;                     // at 0x70, EControl
    RPBoxStateMgr<EAction> mActionMgr; // at 0x74
    RPBoxStateMgr<EBlend> mPhysicsMgr; // at 0x94
    RPBoxCtrl* mpCtrl;                // at 0xB4
    RPBoxGlove* mpGlove;              // at 0xB8
    RPBoxEffect* mpEffect;            // at 0xBC
    RPBoxCameraNormal* mpCamera;      // at 0xC0
    RPBoxPosture* mpPosture;          // at 0xC4
    RPBox_803048BC* unkC8;            // at 0xC8, its Calc is empty
    RPBoxWeave* mpWeave;              // at 0xCC
    RPBoxAvoid* mpAvoid;              // at 0xD0
    RPBoxStamina* mpStamina;          // at 0xD4
    RPBoxCondition* mpCondition;      // at 0xD8
    RPBoxCombination* mpCombination;  // at 0xDC
    Head* mpHead;                     // at 0xE0
    Body* mpBody;                     // at 0xE4
    Arm* mpArms[2];                   // at 0xE8
    RPBoxLeg* mpLegs[2];              // at 0xF0
    BlendMgr* mpBlendMgr;             // at 0xF8
    RPBoxBoxer* mpOpponent;           // at 0xFC
    RPBoxSandbag* mpSandbag;          // at 0x100
    RPBoxBallManager* mpBallManager;  // at 0x104, only for the trainer

    //! How close together the own gloves are, seen from the front, 0 to 1
    f32 mGloveNearRatio;              // at 0x108
    //! Same, but the gloves also have to be at the same height
    f32 mGuardRatio;                  // at 0x10C
    f32 unk110;                       // at 0x110, never read
    f32 unk114;                       // at 0x114, never read
    f32 mMoveRate;                    // at 0x118, see GetMoveRate
    //! Where it stands, +Z is the front
    nw4r::math::MTX34 mMtx;           // at 0x11C
    nw4r::math::MTX34 mInvMtx;        // at 0x14C
    nw4r::math::MTX34 unk17C;         // at 0x17C, never read
    nw4r::math::VEC3 unk1AC;          // at 0x1AC, never read
    f32 mHitPower;                    // at 0x1B8, power of the last hit it took

    // Settings, the same for every boxer (Create). Those without a name are
    // never read. A rate is the part of the way to the target in one frame.
    u16 unk1BC;                       // at 0x1BC
    u16 unk1BE;                       // at 0x1BE
    f32 unk1C0;                       // at 0x1C0
    f32 unk1C4;                       // at 0x1C4
    //! Scale of the push and of the turn by a hit: with the mitts
    f32 mMittLinScale;                // at 0x1C8
    f32 mMittAngScale;                // at 0x1CC
    //! Same, while the boxer still staggers from another hit
    f32 mRepeatLinScale;              // at 0x1D0
    f32 mRepeatAngScale;              // at 0x1D4
    f32 mComboRate;                   // at 0x1D8, its result is not used
    //! Distance for a mGloveNearRatio of 1
    f32 mGloveNearDist;               // at 0x1DC
    //! Distance for a mGloveNearRatio of 0
    f32 mGloveFarDist;                // at 0x1E0
    char unk1E4[0x1EC - 0x1E4];
    //! Speed that takes a part back from its rigid body: after many knockdowns,
    //! without any
    f32 mRecoverSpeedMin;             // at 0x1EC
    f32 mRecoverSpeedMax;             // at 0x1F0
    //! Same, in a fall and on the way up
    f32 mFallBlendSpeed;              // at 0x1F4
    //! Frames that the boxer staggers
    u16 mHitLength;                   // at 0x1F8
    //! Part of these frames before it recovers: after many knockdowns, without
    //! any
    f32 mRecoverTimeMax;              // at 0x1FC
    f32 mRecoverTimeMin;              // at 0x200
    //! Scale of this part for the arms alone
    f32 mArmRecoverScale;             // at 0x204
    f32 mGuardPosRate;                // at 0x208
    f32 mGuardRotRate;                // at 0x20C
    f32 mTiltRate;                    // at 0x210, rate of Arm::mSmoothTilt
    //! Highest guard without stamina, as a tilt
    f32 mTiredGuardTilt;              // at 0x214
    //! Rest length of the spring of a free arm
    f32 mFreeArmLength;               // at 0x218
    char unk21C[0x220 - 0x21C];
    nw4r::math::VEC3 mGloveOffset;    // at 0x220, from the hand to its collider
    char unk22C[0x234 - 0x22C];
    f32 mNearGuardDist;               // at 0x234, see Arm::EFlag2_NearGuard
    f32 mArmLengthRate;               // at 0x238, rate of the rest length
    //! Turn of the guard on the side of a full lean
    f32 mLeanTwistScale;              // at 0x23C
    //! Scale of mGuardPosRate during a punch
    f32 mPunchPosRate;                // at 0x240
    RPBoxRigidParam mArmParam;        // at 0x244
    //! How the weave moves the shoulders
    nw4r::math::VEC3 mShoulderTurn;   // at 0x264
    //! A closed guard pulls the gloves further inwards: mGuardRatio where it
    //! starts, and how far
    f32 mGuardCloseMin;               // at 0x270
    f32 mGuardCloseShift;             // at 0x274
    char unk278[0x27C - 0x278];
    //! Guard while the other arm punches
    nw4r::math::VEC3 mOtherPunchAngle; // at 0x27C
    nw4r::math::VEC3 unk288;          // at 0x288
    nw4r::math::VEC3 unk294;          // at 0x294
    nw4r::math::VEC3 unk2A0;          // at 0x2A0
    nw4r::math::VEC3 unk2AC;          // at 0x2AC
    //! How the tilt moves the punch target
    nw4r::math::VEC3 mPunchRange;     // at 0x2B8
    nw4r::math::VEC3 unk2C4;          // at 0x2C4
    f32 mPunchHeight;                 // at 0x2D0, height of the punch target
    f32 unk2D4;                       // at 0x2D4
    nw4r::math::VEC3 unk2D8;          // at 0x2D8
    nw4r::math::VEC3 mLowGloveTilt;   // at 0x2E4, see Arm::EFlag2_Low
    nw4r::math::VEC3 unk2F0;          // at 0x2F0
    f32 unk2FC;                       // at 0x2FC
    f32 unk300;                       // at 0x300
    f32 unk304;                       // at 0x304
    f32 unk308;                       // at 0x308
    f32 mExtraReach;                  // at 0x30C
    f32 mCrossInSpeed;                // at 0x310, see Arm::CalcCrossRatio
    f32 mCrossOutSpeed;               // at 0x314
    nw4r::math::VEC3 unk318;          // at 0x318
    nw4r::math::VEC3 unk324;          // at 0x324
    f32 unk330;                       // at 0x330, only for Arm::unk2AC
    f32 mElbowOffset;                 // at 0x334
    f32 mElbowDirRatio;               // at 0x338, see Arm::mElbowDir
    nw4r::math::VEC3 unk33C;          // at 0x33C
    f32 unk348;                       // at 0x348
    f32 unk34C;                       // at 0x34C
    f32 unk350;                       // at 0x350
    f32 unk354;                       // at 0x354
    f32 unk358;                       // at 0x358
    f32 mUpperArmLength;              // at 0x35C
    f32 mLowerArmLength;              // at 0x360
    //! Push on the body by a punch on a glove: power, push, turn
    f32 mGloveHitRate;                // at 0x364
    f32 mGloveHitLinRate;             // at 0x368
    f32 mGloveHitAngRate;             // at 0x36C
    f32 unk370;                       // at 0x370
    u16 mBlockFrames;                 // at 0x374, length of a block
    //! Scales of the guard rates in EPunch_BlockTurn
    f32 mTurnBlockRotRate;            // at 0x378
    f32 mTurnBlockPosRate;            // at 0x37C
    f32 mGlovesApartMax;              // at 0x380, see EBoxerIs_GlovesApart
    //! Turn of a glove in EPunch_BlockTurn, by the sign of Arm::mTouchX times
    //! the side sign
    nw4r::math::VEC3 mBlockTurnIn;    // at 0x384, negative
    nw4r::math::VEC3 mBlockTurnOut;   // at 0x390, positive
    //! How far a glove follows the punch it blocks
    f32 mBlockFollowMax;              // at 0x39C
    //! Same as mGloveHitRate, for a punch on a mitt that is held out
    f32 mMittHitRate;                 // at 0x3A0
    f32 mMittHitLinRate;              // at 0x3A4
    f32 mMittHitAngRate;              // at 0x3A8
    u16 mMittHitFrames;               // at 0x3AC, length of EPunch_MittHit
    //! Scales of the guard rates in EPunch_MittHit
    f32 mMittHitRotRate;              // at 0x3B0
    f32 mMittHitPosRate;              // at 0x3B4
    //! Same as mGloveHitRate, for two punches that meet, which never happens
    f32 mMeetRate;                    // at 0x3B8
    f32 mMeetLinRate;                 // at 0x3BC
    f32 mMeetAngRate;                 // at 0x3C0

    f32 mPush;                        // at 0x3C4, see GetPush
    int mPunchNo;                     // at 0x3C8, counts the punches
    f32 mPunchProgress;               // at 0x3CC, see Arm::GetPunchProgress
    //! RPBoxPunch::GetStopRatio, never read
    f32 mStopRatio;                   // at 0x3D0
    int mPunchSide;                   // at 0x3D4, arm of the latest punch
    u16 unk3D8;                       // at 0x3D8, never read
    //! Frames since the last punch ended
    f32 mNoPunchFrame;                // at 0x3DC
    //! Copy of mHitLength for the last hit
    u16 mHitFrames;                   // at 0x3E0
    bool mIsDodge;                    // at 0x3E2, see EBoxerIs_LeavePunch
    //! Frames until the test for EFlag_Champion
    u8 mStartTimer;                   // at 0x3E3
    //! Part that a punch touched first
    BodyPart* mpHitPart;              // at 0x3E4
    //! Moves to the limits of the mode
    RPBoxGuardParam mGuardParam;      // at 0x3E8

    // NOTE: The order of the virtual tables shows that these classes are inside
    // the boxer, after its states. Every name is a guess.

public:
    /**
     * @brief Base of the parts of a boxer that can hit or be hit
     * @details Each frame, Calc and PrepareFrame set the pose. Then each
     * simulation step pulls the rigid body with springs (CalcSpring), blends
     * the pose with it (CalcPose) and pushes it out of what it touches
     * (ApplyCollision). CalcMtx makes the final matrix.
     */
    class BodyPart {
    public:
        /**
         * @brief Kind of part
         */
        enum EKind { EKind_Head, EKind_Body, EKind_Arm, EKind_Leg };

        /**
         * @brief State of mShake, EShake_Start is never set
         */
        enum EShake { EShake_None, EShake_Start, EShake_End };

        /**
         * @brief Direction of the blend with the rigid body
         */
        enum EBlend {
            EBlend_Out, //!< Back to the pose
            EBlend_In   //!< Over to the rigid body
        };

        //! Value of mBlendLevel without a blend
        static const int LEVEL_NONE = 8;

        enum {
            EFlag_0 = 1 << 0,          //!< Never read
            EFlag_1 = 1 << 1,          //!< Never read
            EFlag_Hit = 1 << 2,        //!< A punch hit it in this frame
            EFlag_HitBall = 1 << 3,    //!< A ball hit it in this frame
            EFlag_Floor = 1 << 4,      //!< Has touched the floor in this fall
            EFlag_FloorFirst = 1 << 5, //!< Was the first part on the floor
            EFlag_FloorStay = 1 << 6,  //!< Does not slide on the floor any more
        };

        /**
         * @brief Flags for SetHitFlag
         * @details Only the floor flag of the legs is read (RPBoxLeg.cpp).
         */
        enum {
            EHitFlag_Left = 1 << 0,  //!< Touched by a left arm
            EHitFlag_Right = 1 << 1, //!< Touched by a right arm
            EHitFlag_Head = 1 << 2,  //!< Arm that touched a head
            EHitFlag_Dodge = 1 << 3, //!< Arm that touched RPBoxAvoid
            EHitFlag_Body = 1 << 4,  //!< Arm that touched an upper body
        };

    public:
        RPBoxBoxer* mpBoxer;                // at 0x0
        RPBoxStateMgr<EShake> mShakeMgr;    // at 0x4
        RPBoxStateMgr<EBlend> mBlendMgr;    // at 0x24
        u32 mFlags;                         // at 0x44
        //! Change of mBlendRate per frame
        f32 mBlendSpeed;                    // at 0x48
        //! Progress of mBlendMgr, 0 to 1
        f32 mBlendRate;                     // at 0x4C
        //! 0 is only the pose, 1 only the rigid body
        f32 mPhysicsRatio;                  // at 0x50
        f32 unk54;                          // at 0x54, always 1, never read
        f32 mShake;                         // at 0x58, never read
        //! Priority of the blend, a lower one wins
        int mBlendLevel;                    // at 0x5C
        //! From the pose to the animation
        RPBoxMtxComplementer mComplementer; // at 0x60
        nw4r::math::VEC3 unkFC;             // at 0xFC, always zero
        nw4r::math::MTX34 mMtx;             // at 0x108
        u32 mHitFlags;                      // at 0x138, of one simulation step
        //! Of all steps in the frame
        u32 mFrameHitFlags;                 // at 0x13C
        RPUtlRigid* mpRigidBody;            // at 0x140

    public:
        BodyPart(RPBoxBoxer* pBoxer);
        virtual ~BodyPart() {} // at 0x8

        virtual void LoadResource();                // at 0xC
        virtual void Reset();                       // at 0x10
        virtual void OnSetPosition();               // at 0x14
        virtual void Calc();                        // at 0x18
        virtual void PrepareFrame();                // at 0x1C
        virtual void CalcMtx();                     // at 0x20
        virtual void AddGravity(f32 /* accel */) {} // at 0x24
        virtual void ClearHit();                    // at 0x28
        virtual void CalcPose();                    // at 0x2C
        virtual void CalcSpring() {}                // at 0x30
        virtual void ApplyCollision() {}            // at 0x34
        virtual void SetHitFlag(u32 flag);          // at 0x38
        virtual BOOL IsCollide() { return TRUE; }   // at 0x3C
        virtual BOOL IsState(int state);            // at 0x40
        virtual EKind GetKind() = 0;                // at 0x44
        virtual void SetBlendRatio(f32 ratio);      // at 0x48
        virtual void Integrate(f32 linRate, f32 angRate); // at 0x4C

        /**
         * @brief Takes the part back from its rigid body at once
         */
        void ClearBlend() {
            mBlendMgr.ChangeState(EBlend_Out);
            mBlendRate = 0.0f;
        }

        void Move(const nw4r::math::MTX34* pTarget, f32 linRate, f32 angRate);
        void Follow(const nw4r::math::MTX34* pTarget);
        void Push(const nw4r::math::VEC3& rNormal, f32 restitution,
                  f32 friction, f32 depth);

        void BlendIn(int level, f32 speed);
        void BlendOut(int level, BOOL force, f32 speed);

        /**
         * @brief Gets the weight of the animation
         */
        f32 GetBlendRatio() const {
            return mComplementer.mRatio;
        }
        f32 GetBlendRate() const {
            return mBlendRate;
        }
        /**
         * @brief Gets the weight of the animation for the joints of this part
         * @details It falls while the rigid body takes over.
         */
        f32 GetMotionRatio() const {
            return RPBoxLerp(GetBlendRate(), GetBlendRatio(), 0.0f);
        }
    };

    /**
     * @brief Head
     * @details It looks at a target, nods when the body moves to the front or
     * the back, and hangs on the upper body with a spring.
     */
    class Head : public BodyPart {
    public:
        class Collider;

        /**
         * @brief Sizes of the collider
         */
        enum {
            EColliderKind_Full,
            EColliderKind_Self, //!< Against the own upper body
            EColliderKind_Punch //!< Small, a punch has to touch it to hit
        };

        f32 mRadius;                        // at 0x148
        f32 mPunchRadius;                   // at 0x14C, for EColliderKind_Punch
        //! Base of the head on the chest
        f32 mNeckHeight;                    // at 0x150
        //! How fast it turns to mTarget
        f32 mTurnRate;                      // at 0x154
        //! How fast it leaves a nod
        f32 mNodBackRate;                   // at 0x158
        nw4r::math::VEC3 mNodMin;           // at 0x15C, only X is used
        //! X for a move back, Y to the front
        nw4r::math::VEC3 mNodMax;           // at 0x168
        u16 mNodFrameMin;                   // at 0x174
        u16 mNodFrameMax;                   // at 0x176
        f32 mNodLean;                       // at 0x178, lean that starts a nod
        RPBoxRigidParam mParam;             // at 0x17C
        //! Scale of mTurnRate, always 1
        f32 mTurnScale;                     // at 0x19C
        //! 0 forwards, 1 to the target
        f32 mLookRate;                      // at 0x1A0
        f32 mNodFrame;                      // at 0x1A4, negative without a nod
        u16 mNodLength;                     // at 0x1A8
        //! Direction that it looks in
        nw4r::math::VEC3 mFront;            // at 0x1AC
        nw4r::math::VEC3 mTarget;           // at 0x1B8, what it looks at
        nw4r::math::VEC3 mNod;              // at 0x1C4, in half turns
        nw4r::math::VEC3 mNodStart;         // at 0x1D0
        nw4r::math::VEC3 mNodEnd;           // at 0x1DC
        nw4r::math::VEC3 mMove;             // at 0x1E8, smoothed movement
        nw4r::math::VEC3 mLastPos;          // at 0x1F4
        nw4r::math::VEC3 unk200;            // at 0x200, never read
        nw4r::math::MTX34 unk20C;           // at 0x20C, never read
        nw4r::math::MTX34 mPoseMtx;         // at 0x23C
        RPBoxSpring* mpSpring;              // at 0x26C, to the upper body
        Collider* mpCollider;               // at 0x270

    public:
        /**
         * @brief Collider of the head
         */
        class Collider : public RPUtlCollider {
        public:
            Collider(Head* pHead) : mpHead(pHead) {}
            virtual ~Collider(); // at 0x8

            virtual void CreateUserData();
            virtual void OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step);

            void SetKind(int kind);

        private:
            int mKind;    // at 0x60, EColliderKind
            Head* mpHead; // at 0x64
        };

    public:
        Head(RPBoxBoxer* pBoxer);
        virtual ~Head(); // at 0x8

        virtual void LoadResource();
        virtual void Reset();
        virtual void OnSetPosition();
        virtual void Calc();
        virtual void PrepareFrame();
        virtual void CalcMtx();
        virtual void AddGravity(f32 accel);
        virtual void ClearHit();
        virtual void CalcPose();
        virtual void CalcSpring();
        virtual void ApplyCollision();
        virtual void SetHitFlag(u32 flag);
        virtual BOOL IsState(int state);
        virtual EKind GetKind() { return EKind_Head; }

        void SetColliderKind(int kind);

        /**
         * @brief Sets what the head looks at, NULL to look forwards
         */
        void SetTarget(const nw4r::math::VEC3* pTarget) {
            if (pTarget != NULL) {
                mTarget = *pTarget;
                mLookRate = 1.0f;
            } else {
                mLookRate = 0.0f;
            }
        }
    };

    /**
     * @brief Upper body: hips and chest
     * @details The weave turns the hips and, on top of them, the chest. The
     * legs and the arms take their base from here.
     */
    class Body : public BodyPart {
    public:
        /**
         * @brief What the arms do, for mCameraFollow
         */
        enum EState { EState_Guard, EState_Punch };

        static const int COLLIDER_MAX = 2;
        static const int SPHERE_MAX = 4;

    public:
        //! Turn of the hips by the weave
        nw4r::math::MTX34 mHipMtx;          // at 0x148
        //! mHipMtx with the turn of the stance
        nw4r::math::MTX34 mPoseMtx;         // at 0x178
        //! Chest, relative to the hips
        nw4r::math::MTX34 mChestLocalMtx;   // at 0x1A8
        //! Source of mChestLocalMtx, moves slowly to the weave
        nw4r::math::MTX34 mChestMtx;        // at 0x1D8
        RPBoxMtxComplementer mUpperMtx;     // at 0x208, chest in world space
        nw4r::math::MTX34 unk2A4;           // at 0x2A4, never read
        //! Between the legs and mMtx
        RPBoxMtxComplementer mWaistMtx;     // at 0x2D4
        RPBoxMtxBlendHit* mpBlendHit;       // at 0x370, only created and reset
        nw4r::math::MTX34 mFootBaseMtx;     // at 0x374, the feet stand below it
        nw4r::math::MTX34 mKneeBaseMtx;     // at 0x3A4, direction of the knees
        //! Before it lay on the floor
        nw4r::math::MTX34 mLastMtx;         // at 0x3D4
        //! X and Z of its up axis, in world space
        nw4r::math::VEC3 mTilt;             // at 0x404
        //! How much the camera follows, falls in a punch
        f32 mCameraFollow;                  // at 0x410
        RPBoxStateMgr<EState> mFollowMgr;   // at 0x414
        f32 unk434;                         // at 0x434, never read
        f32 unk438;                         // at 0x438, never read
        //! Y is a height, X and Z scale the lean
        nw4r::math::_VEC3 mFootBaseShift;   // at 0x43C
        f32 unk448;                         // at 0x448, never read
        //! Part of the stance turn that the feet take back, negative
        f32 mFootTurnScale;                 // at 0x44C
        f32 mHipFrontScale;                 // at 0x450
        f32 mHipTurnScale;                  // at 0x454
        f32 mHipSideScale;                  // at 0x458
        char unk45C[0x468 - 0x45C];
        //! To the front, turn, to the side
        nw4r::math::_VEC3 mChestTiltScale;  // at 0x468
        f32 mHipRate;                       // at 0x474
        f32 mChestRate;                     // at 0x478
        //! Never read, as the next five
        f32 unk47C;                         // at 0x47C
        f32 unk480;                         // at 0x480
        f32 unk484;                         // at 0x484
        f32 unk488;                         // at 0x488
        f32 unk48C;                         // at 0x48C
        f32 unk490;                         // at 0x490
        // Two spheres at the chest and two at the hips
        f32 mUpperRadius;                   // at 0x494
        f32 mLowerRadius;                   // at 0x498
        f32 unk49C;                         // at 0x49C, never read
        f32 mUpperX;                        // at 0x4A0
        f32 mLowerX;                        // at 0x4A4
        f32 mUpperY;                        // at 0x4A8
        f32 mLowerY;                        // at 0x4AC
        f32 unk4B0;                         // at 0x4B0, never read
        // Colliders of the chest and the hips
        f32 mColliderRadius;                // at 0x4B4
        f32 mChestY;                        // at 0x4B8
        f32 mHipY;                          // at 0x4BC
        f32 unk4C0;                         // at 0x4C0, never read
        // Settings of mCameraFollow: frames before it rises, changes per frame
        u8 mFollowWait;                     // at 0x4C4
        f32 mFollowRise;                    // at 0x4C8
        f32 mFollowFall;                    // at 0x4CC
        f32 mFollowMin;                     // at 0x4D0
        RPBoxRigidParam mParam;             // at 0x4D4
        RPUtlRigidCollider* mpRigid;        // at 0x4F4, same as mpRigidBody
        RPUtlCollider* mpColliders[COLLIDER_MAX]; // at 0x4F8, chest and hips

    public:
        /**
         * @brief Members of a sphere of the upper body
         * @details NOTE: The members are set before the virtual table, so they
         * are in a base class, as in RPBoxLeg. Its own table is not in the
         * game.
         */
        class SphereBase : public RPUtlCollider {
        public:
            SphereBase(RPUtlRigidCollider* pRigid, Body* pBody, u8 no)
                : mpRigid(pRigid), mpBody(pBody), mNo(no) {}

        protected:
            RPUtlRigidCollider* mpRigid; // at 0x60
            Body* mpBody;                // at 0x64
            u8 mNo;                      // at 0x68
        };

        /**
         * @brief Sphere on the rigid body of the upper body
         * @details A punch that touches it after one of the colliders hits the
         * body.
         */
        class Sphere : public SphereBase {
        public:
            Sphere(RPUtlRigidCollider* pRigid, Body* pBody, u8 no)
                : SphereBase(pRigid, pBody, no) {}
            virtual ~Sphere(); // at 0x8

            virtual void CreateUserData();
            virtual void ClearHit();
            virtual void OnSeparate(nw4r::math::VEC3* /* pDiff */,
                                    nw4r::math::VEC3* /* pGap */) {}
            virtual int OnKclHit(RPUtlKclOwner* /* pOwner */,
                                 RPUtlKclPrism* /* pPrism */,
                                 nw4r::math::VEC3* /* pNormal */,
                                 f32 /* depth */) {
                return 0;
            }
            virtual void OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step);
        };

        /**
         * @brief Collider of the chest or the hips
         * @details A punch has to touch it before it can hit the body.
         */
        class Collider : public RPUtlCollider {
        public:
            Collider(Body* pBody, u8 no);
            virtual ~Collider(); // at 0x8

            virtual void OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step);
        };

    public:
        Body(RPBoxBoxer* pBoxer);
        virtual ~Body(); // at 0x8

        virtual void LoadResource();
        virtual void Reset();
        virtual void Calc();
        virtual void PrepareFrame();
        virtual void CalcMtx();
        virtual void AddGravity(f32 accel);
        virtual void ClearHit();
        virtual void CalcPose();
        virtual void CalcSpring();
        virtual void ApplyCollision();
        virtual void SetHitFlag(u32 flag);
        virtual BOOL IsState(int state);
        virtual EKind GetKind() { return EKind_Body; }

    private:
        void CalcWaist();
        inline void CalcColliders();
        void CalcFront();
    };

    /**
     * @brief Arm with its glove
     * @details Calc reads the input: it moves the guard and starts punches.
     * mActionMgr is what the arm does over many frames, mPunchMgr the part of
     * that movement. A punch blends from the guard (mStartPose) to
     * mTargetPose, with the ratios of RPBoxPunch.
     */
    class Arm : public BodyPart {
    public:
        class Collider;

        typedef RPBoxSide ESide;

        static const int SIDE_MAX = 2;

        /**
         * @brief Sizes of the collider, see SetColliderKind
         */
        enum {
            EColliderKind_Boxer, //!< Against the other boxer and the sandbags
            EColliderKind_Other, //!< Against the balls, the ring and itself
        };

        //! EAction_MittRest, for RPBoxMtxBlendParts
        static const int ACTION_MITT_REST = 9;

        /**
         * @brief Part of a punch, and other moves of the arm
         */
        enum EPunch {
            EPunch_Guard,
            EPunch_Go,
            EPunch_Hit, //!< Stops, after a hit or at the end of a miss
            EPunch_Back,
            EPunch_CrossIn, //!< For EAction_Cross, so never reached
            EPunch_Cross,
            EPunch_CrossOut,
            EPunch_Block,     //!< A punch touched the glove
            EPunch_BlockTurn, //!< Same, with the gloves apart: it also turns
            EPunch_Hang,      //!< Tired, hangs down (never reached)
            EPunch_HangEnd,
            EPunch_11,      //!< Never set
            EPunch_MittOut, //!< The mitt is held out for a punch
            EPunch_MittHit, //!< The mitt that was held out was hit
            EPunch_MittRest,
        };

        /**
         * @brief What the arm is doing
         */
        enum EAction {
            EAction_Guard = 1,
            EAction_Punch,
            EAction_Tired,    //!< Never reached, see EBoxerIs
            EAction_Cross,    //!< Both arms block (guess), never reached
            EAction_CrossOne, //!< One arm waits for the other, never reached
            EAction_6,        //!< Never set
            EAction_7,        //!< Never set, needs EFlag2_2
            EAction_MittOut,
            EAction_MittRest,
        };

        /**
         * @brief Where the tilt of the arm comes from
         */
        enum ETilt {
            ETilt_Free, //!< From the input
            ETilt_1,    //!< Fixed to the outside, never set
            ETilt_2     //!< Same, until the boxer staggers no more, never set
        };

        enum EUnk514 {};

        /**
         * @brief Questions for IsState
         */
        enum {
            EIs_Hit,
            EIs_PunchStart,
            EIs_Punch, //!< The punch is on its way
            EIs_Back,
            EIs_CanPunch,
            EIs_CanGuardPunch, //!< Guards or returns, and is near its guard
            EIs_Tired,
            EIs_Cross,    //!< Always false
            EIs_MittOpen, //!< The mitt is held out and not hit yet
            EIs_MittRestStart,
            EIs_MittRest,
        };

        /**
         * @brief Flags in mFlags2
         * @details Most last one frame. The ones about a punch are about the
         * punch of this arm.
         */
        enum {
            EFlag2_Miss = 1 << 1,
            EFlag2_2 = 1 << 2,         //!< Never set, starts EAction_7
            EFlag2_3 = 1 << 3,         //!< Never set
            EFlag2_Guard = 1 << 4,     //!< Does EAction_Guard
            EFlag2_Result = 1 << 5,    //!< The punch met something
            EFlag2_Contact = 1 << 6,   //!< Same, but it was not dodged
            EFlag2_Counter = 1 << 7,
            EFlag2_DodgeCounter = 1 << 8, //!< Counter after a dodge
            EFlag2_TargetDown = 1 << 9, //!< Knockdown, or the sandbag broke
            EFlag2_HardHit = 1 << 10,
            EFlag2_MeetPunch = 1 << 11, //!< It met another punch, never set
            EFlag2_NearGuard = 1 << 12, //!< The hand is near its guard
            EFlag2_Exhausted = 1 << 13, //!< It hit a glove tired, never set
            EFlag2_14 = 1 << 14,        //!< Never read
            EFlag2_15 = 1 << 15,        //!< Never read
            EFlag2_16 = 1 << 16,        //!< Never read
            EFlag2_17 = 1 << 17,        //!< Never set
            EFlag2_18 = 1 << 18,        //!< Never set
            EFlag2_Low = 1 << 19,       //!< The glove is low: uppercut
            EFlag2_NotLow = 1 << 20,
            EFlag2_LowBody = 1 << 21,   //!< Same as EFlag2_Low: body blow
            EFlag2_Interrupt = 1 << 22, //!< The punch stopped early, never read
            EFlag2_Block = 1 << 23,     //!< Has just begun to block
            EFlag2_MittHit = 1 << 24,   //!< The mitt was hit while held out
            EFlag2_MittFoul = 1 << 25,  //!< The mitt was hit at another time
        };

    public:
        Arm(RPBoxBoxer* pBoxer, int side);
        virtual ~Arm(); // at 0x8

        virtual void LoadResource();
        virtual void Reset();
        virtual void OnSetPosition();
        virtual void Calc();
        virtual void PrepareFrame();
        virtual void CalcMtx();
        virtual void AddGravity(f32 accel);
        virtual void ClearHit();
        virtual void CalcPose();
        virtual void CalcSpring();
        virtual void ApplyCollision();
        virtual void SetHitFlag(u32 flag);
        virtual BOOL IsCollide();
        virtual BOOL IsState(int state);
        virtual EKind GetKind() { return EKind_Arm; }
        virtual void Integrate(f32 linRate, f32 angRate);
        virtual void TouchArm(Arm* pArm); // at 0x50

        void SetColliderKind(int kind);

        f32 GetBlendArmRatio() const;
        f32 GetPunchProgress() const;

        void CalcTargets(nw4r::math::VEC3* pTargets) const;
        void CalcGuardPose(RPBoxPose* pPose) const;
        void CalcGuardMtx(nw4r::math::MTX34* pMtx,
                          const nw4r::math::VEC3* pAngle) const;
        void CalcGuardPos(nw4r::math::VEC3* pPos,
                          const nw4r::math::VEC3* pTilt) const;
        void CalcPunchHit();
        inline void CalcCrossRatio();

        /**
         * @brief Tests whether the punch is on its way to the target
         */
        BOOL IsPunch() {
            return IsState(EIs_Punch);
        }

        inline Arm* GetOther() const;

        /**
         * @brief Gets the side of this arm, see gRPBoxSideSigns
         */
        ESide GetSide() const {
            return mSide;
        }
        /**
         * @brief Gets the EHitFlag of the side, for a part that it touches
         */
        u32 GetSideFlag() const {
            int flag = 1 << 1;
            if (mSide == 0) {
                flag = 1 << 0;
            }
            return flag;
        }
        RPUtlCollider* GetCollider() const {
            return mpCollider;
        }
        /**
         * @brief Tests whether the next punch is only for show
         */
        BOOL IsFreePunch() const {
            BOOL isFree = TRUE;
            if (mpBoxer->mControl != EControl_Show &&
                mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Wait) {
                isFree = FALSE;
            }
            return isFree;
        }
        bool IsFlag2(u32 flag) const {
            return mFlags2 & flag;
        }
        /**
         * @brief Tests EFlag2_TargetDown, for the sandbags
         */
        BOOL IsCrash() const {
            return (mFlags2 >> 9) & 1;
        }
        int GetPunchKind() const {
            return mPunch.mKind;
        }
        int GetAction() const {
            return mActionMgr.GetState();
        }
        /**
         * @brief Gets the strength of the hit (RPBoxHitStrength)
         */
        int GetHitStrength() const {
            return mPunch.mStrength;
        }

    public:
        ESide mSide;                        // at 0x148
        //! RPBoxBoxer::mPunchNo of its last punch, -1 for none
        int mPunchNo;                       // at 0x14C
        //! From the hand to the shoulder
        RPBoxSpring* mpSpring;              // at 0x150
        Collider* mpCollider;               // at 0x154
        //! Progress of the punch, and what it gives for the pose
        f32 mPunchRatio;                    // at 0x158
        f32 mPosRatio;                      // at 0x15C
        f32 mRotRatio;                      // at 0x160
        f32 unk164;                         // at 0x164, always zero
        RPBoxPose mGuardPose;               // at 0x168, in world space
        //! Smoothed guard, from the shoulder
        RPBoxPose mLocalPose;               // at 0x1A4
        //! mGuardPose with the turn of a mitt
        RPBoxPose mStartPose;               // at 0x1E0
        RPBoxPose mTargetPose;              // at 0x21C, end of the punch
        //! Between mStartPose and mTargetPose
        RPBoxPose mPose;                    // at 0x258
        char unk294[0x2A0 - 0x294];
        nw4r::math::VEC3 unk2A0;            // at 0x2A0, never read
        f32 unk2AC;                         // at 0x2AC, never read
        RPBoxStateMgr<EPunch> mPunchMgr;    // at 0x2B0
        RPBoxPunch mPunch;                  // at 0x2D0
        nw4r::math::VEC3 mFixedTilt;        // at 0x414, see ETilt
        f32 mFixedRatio;                    // at 0x420, weight of mFixedTilt
        //! Scale of RPBoxBoxer::mGuardPosRate
        f32 mPosRate;                       // at 0x424
        //! Scale of RPBoxBoxer::mGuardRotRate
        f32 mRotRate;                       // at 0x428
        nw4r::math::VEC3 mTilt;             // at 0x42C
        nw4r::math::VEC3 mSmoothTilt;       // at 0x438
        //! From mSmoothTilt, start of a punch
        nw4r::math::VEC3 mGuardPos;         // at 0x444
        //! mTilt from -1 to 1, turns the glove
        nw4r::math::VEC3 mAngle;            // at 0x450
        nw4r::math::VEC3 unk45C;            // at 0x45C, never read
        nw4r::math::VEC3 mShoulderPos;      // at 0x468
        nw4r::math::VEC3 unk474;            // at 0x474, never read
        nw4r::math::VEC3 unk480;            // at 0x480, never read
        nw4r::math::VEC3 mElbowPos;         // at 0x48C, never read
        //! From the hand, for the wrist of the glove
        nw4r::math::VEC3 mElbowDir;         // at 0x498
        nw4r::math::VEC3 unk4A4;            // at 0x4A4, never read
        nw4r::math::VEC3 mTargets[3];       // at 0x4B0, see CalcTargets
        RPBoxStateMgr<EAction> mActionMgr;  // at 0x4D4
        RPBoxStateMgr<ETilt> mTiltMgr;      // at 0x4F4
        RPBoxStateMgr<EUnk514> unk514;      // at 0x514, never used
        f32 unk534;                         // at 0x534, never read
        RPBoxMtxBlendLoop* mpBlendLoop;     // at 0x538, does nothing
        RPBoxMtxBlendArm* mpBlendArm;       // at 0x53C, only the trainer has it
        RPBoxMtxComplementer mLowerMtx;     // at 0x540, elbow to hand
        RPBoxMtxComplementer mUpperMtx;     // at 0x5DC, shoulder to elbow
        //! Side of the arm whose punch touched the guard. A hit on a mitt does
        //! not set it, so a mitt follows the last value (left after Reset)
        int mTouchSide;                     // at 0x678
        //! Its normal along the X axis of this glove
        f32 mTouchX;                        // at 0x67C
        u32 mFlags2;                        // at 0x680, EFlag2
        //! The last 20 values, filled but not used
        RPUtlRingBuffer<nw4r::math::VEC3>* mpPosHistory; // at 0x684
        RPUtlRingBuffer<nw4r::math::VEC3>* mpTiltHistory; // at 0x688

    public:
        /**
         * @brief Collider of an arm
         */
        class Collider : public RPUtlCollider {
        public:
            Collider(Arm* pArm) : mpArm(pArm) {}
            virtual ~Collider(); // at 0x8

            virtual void CreateUserData();
            virtual void OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step);

        private:
            Arm* mpArm; // at 0x60
            f32 mSpeed; // at 0x64, how straight the punch hits, 0 to 1
        };
    };

    /**
     * @brief Plays the body motions and fades them in and out
     * @details The ratio is the weight of the animation. What is left comes
     * from the pose of the parts. RPBoxGlove plays the animation of the motion.
     */
    class BlendMgr {
    public:
        /**
         * @brief Which motion plays
         */
        enum EMotion {
            EMotion_None,
            EMotion_1, //!< Never started
            EMotion_2, //!< Never started
            EMotion_3, //!< Never started
            EMotion_4, //!< Not used
            EMotion_Idle,
            EMotion_Ball,    //!< See RPBoxBallManager::mMotion
            EMotion_Sandbag, //!< See RPBoxSandbag::mTrainerMgr
            EMotion_Punch,   //!< Follows the progress of the punch
            EMotion_TrainerWait,
            EMotion_Walk,        //!< Walks to the center
            EMotion_Pose,        //!< Fades out from the start
            EMotion_FadeOut,     //!< Fades out what plays, in 10 frames
            EMotion_FadeOutSlow, //!< Same, in 60 frames
        };

        enum EState { EState_None, EState_Play, EState_End };

    public:
        BlendMgr(RPBoxBoxer* pBoxer);

    private:
        RPBoxBoxer* mpBoxer;                // at 0x0
        RPBoxStateMgr<EMotion> mMotionMgr;  // at 0x4
        RPBoxStateMgr<EState> mStateMgr;    // at 0x24
        int mPrevMotion;                    // at 0x44
        s16 mFadeIn;                        // at 0x48, frames
        //! Frames, -1 keeps the ratio
        s16 mFadeOut;                       // at 0x4A
        s16 mLength;                        // at 0x4C, -1 has no end
        f32 mFrame;                         // at 0x50, of the animation
        f32 mRatio;                         // at 0x54, weight of the animation
        f32 mSpeed;                         // at 0x58
        char unk5C[0x60 - 0x5C];
        f32 unk60;                          // at 0x60, never read

    public:
        virtual ~BlendMgr() {} // at 0x8

        void Calc();

        /**
         * @brief Stops the motion
         */
        void Reset() {
            mMotionMgr.ChangeState(static_cast<EMotion>(-1));
            mMotionMgr.Reset(EMotion_None);
            mStateMgr.Reset(EState_None);
            mFadeIn = mFadeOut = 0;
            mLength = -1;
            mRatio = 0.0f;
            mSpeed = 1.0f;
        }

        /**
         * @brief Starts another motion
         */
        void Start(EMotion motion) {
            mPrevMotion = mMotionMgr.GetState();
            mMotionMgr.Reset(motion);
        }

        /**
         * @brief Tests whether the motion has ended
         */
        BOOL IsEnd() const {
            return mStateMgr.GetState() == EState_End;
        }

        EMotion GetMotion() const {
            return mMotionMgr.GetState();
        }
        EState GetState() const {
            return mStateMgr.GetState();
        }
        /**
         * @brief Tests whether a motion has just started
         */
        BOOL IsStart() const {
            BOOL isStart = FALSE;
            if (mStateMgr.GetState() == EState_Play &&
                0.0f == mStateMgr.GetFrame()) {
                isStart = TRUE;
            }
            return isStart;
        }
        f32 GetFrame() const {
            return mFrame;
        }
        void SetLength(s16 length) {
            mLength = length;
        }
    };
};

inline RPBoxBoxer::Head::~Head() {}
inline RPBoxBoxer::Head::Collider::~Collider() {}
inline RPBoxBoxer::Body::~Body() {}
inline RPBoxBoxer::Body::Sphere::~Sphere() {}
inline RPBoxBoxer::Body::Collider::~Collider() {}
inline RPBoxBoxer::Arm::~Arm() {}
inline RPBoxBoxer::Arm::Collider::~Collider() {}

typedef RPBoxBoxer::BodyPart RPBoxBodyPart;
typedef RPBoxBoxer::Head RPBoxHead;
typedef RPBoxBoxer::Body RPBoxBody;
typedef RPBoxBoxer::Arm RPBoxArm;
typedef RPBoxBoxer::BlendMgr RPBoxBlendMgr;

//! @}

#endif
