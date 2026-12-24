#ifndef RP_SPORTS_BOX_BOXER_H
#define RP_SPORTS_BOX_BOXER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunch.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlAccAnalyzer.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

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
 * @brief Something that punches can hit (guess)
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
     * @return Whether the punch was the last one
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
        EFlag_Special = 1 << 4, //!< Uses mActionMgr state 8 (guess)
        EFlag_CloseA = 1 << 6,
        EFlag_CloseB = 1 << 7,
        EFlag_8 = 1 << 8,
    };

    nw4r::math::VEC3 tilt; // at 0x0, tilt of the controller (guess)
    u32 flags;             // at 0xC
    u8 unk10;              // at 0x10
    f32 power;             // at 0x14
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
    f32 gravity;            // at 0x1C
};

/**
 * @brief Limits of the guard pose
 */
struct RPBoxGuardParam {
    nw4r::math::_VEC3 shoulder; // at 0x0
    nw4r::math::_VEC3 cross;    // at 0xC, X limit when the body leans over
    nw4r::math::_VEC3 inside;   // at 0x18, X limit inwards and Y limit down
    nw4r::math::_VEC3 outside;  // at 0x24, X limit outwards and Y limit up
    nw4r::math::_VEC3 maxAngle; // at 0x30
    nw4r::math::_VEC3 midAngle; // at 0x3C
    nw4r::math::_VEC3 minAngle; // at 0x48
};

//! Direction of each side along the X axis
extern const s8 gRPBoxSideSigns[];

/**
 * @brief Position and rotation
 */
struct RPBoxPose {
    nw4r::math::VEC3 pos;  // at 0x0
    nw4r::math::MTX34 mtx; // at 0xC
};

/**
 * @brief Boxer
 */
class RPBoxBoxer : public RP_DEBUG_STUB_6, public RPBoxHitTarget {
public:
    class BodyPart;
    class Head;
    class Body;
    class Arm;
    class BlendMgr;

    /**
     * @brief Parts of the match, see RPBoxObjManager
     */
    enum EMode {
        EMode_1 = 1,
        EMode_2,
        EMode_3,
        EMode_4,
        EMode_5,
        EMode_6,
        EMode_7,
        EMode_Win,
        EMode_Lose,
        EMode_Mitt,    //!< Trainer in the mitt training
        EMode_Ball,    //!< Trainer in the ball training
        EMode_Sandbag, //!< Trainer in the sandbag training
        EMode_TrainingEnd,
        EMode_Hide, //!< Trainer is not shown (guess)
    };

    /**
     * @brief How the boxer takes part in the current mode
     */
    enum {
        EFlag_0 = 1 << 0,
        EFlag_1 = 1 << 1,
        EFlag_2 = 1 << 2,
        EFlag_3 = 1 << 3,
        EFlag_4 = 1 << 4,
        EFlag_5 = 1 << 5,
        EFlag_LeftHand = 1 << 6, //!< Guess
        EFlag_7 = 1 << 7,
        EFlag_8 = 1 << 8,     //!< Is not drawn (guess)
        EFlag_Champion = 1 << 10, //!< The player has beaten the champion
    };

    /**
     * @brief What the boxer is doing
     * @details Arm::EAction has the same thing for one arm.
     */
    enum EAction {
        EAction_0,
        EAction_1, //!< Guards and punches
        EAction_Hit,
        EAction_3,
        EAction_Down,
        EAction_GetUp,
        EAction_6, //!< Works like EAction_1 (guess)
        EAction_7,
        EAction_8,
        EAction_9,
        EAction_10,
        EAction_11,
        EAction_12,
        EAction_13,
        EAction_14,
    };

    /**
     * @brief How the parts blend with the motion (guess)
     */
    enum EBlend {
        EBlend_0,
        EBlend_Hit,
        EBlend_2,
        EBlend_3,
        EBlend_4,
        EBlend_5,
        EBlend_6,
        EBlend_7,
    };

public:
    RPBoxBoxer(int no);
    virtual ~RPBoxBoxer(); // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    virtual BOOL Hit(const RPBoxPunchHit* pPunch, f32 linRate, f32 angRate);
    virtual void GetTarget(nw4r::math::VEC3* pOffset,
                           const nw4r::math::VEC3& rPos,
                           const nw4r::math::VEC3& rDir);

    /**
     * @brief Resets the parts that depend on the other boxer
     */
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
    // Steps a pointer instead of indexing: three places in the original add the
    // offset of mpArms before the side (guessed name). The side is an RPBoxSide,
    // not an int: RPBoxBlendMgr::Calc only matches when the conversion keeps the
    // parameter as a value of its own
    Arm* GetArmStep(RPBoxSide side) {
        Arm** ppArm = mpArms;
        ppArm += side;
        return *ppArm;
    }
    /**
     * @brief Gets the arm that hits (guess)
     */
    Arm* GetHitArm() const {
        return mpArms[unk3D4];
    }
    /**
     * @brief Gets how well the boxer can move (guess)
     * @details Zero after a hit, then it returns to one.
     */
    f32 GetCondition() const {
        return unk118;
    }
    /**
     * @brief Slows a movement down after a hit (guess)
     */
    f32 ScaleSpeed(f32 speed) const {
        return speed * GetCondition();
    }
    /**
     * @brief Gets how hard the boxer pushes forwards (guess)
     */
    f32 GetPush() const {
        return unk3C4;
    }

    /**
     * @brief Tests what the boxer is doing
     */
    bool IsAction(int action) const;
    /**
     * @brief Tests whether the current view is the one of this boxer
     */
    BOOL IsOwnView();
    /**
     * @brief Tests whether the scene shows the boxers through the XLU snap
     */
    BOOL IsXluSnap();
    /**
     * @brief Tests whether the boxer also stays visible in its own view
     * (guess)
     */
    BOOL IsBodyVisible();
    /**
     * @brief Tests whether a hand shows in the boxer's own view (guess)
     *
     * @param side Hand, not used
     */
    BOOL IsHandVisible(int side) const;

    /**
     * @brief Gets how near the opponent is, from zero to one (guess)
     */
    f32 GetNearRatio() const {
        return unk108;
    }
    bool IsFlag5() const {
        return mModeFlags & EFlag_5;
    }
    bool IsLeftHand() const {
        return mModeFlags & EFlag_LeftHand;
    }
    /**
     * @brief Gets the arm of the hand that is used more (guess)
     */
    RPBoxSide GetMainSide() const {
        return static_cast<RPBoxSide>(((mModeFlags >> 6) & 1) ^ 1);
    }
    BOOL IsRightHand() const {
        return !(mModeFlags & EFlag_LeftHand);
    }

    // NOTE: Name is a guess (RPBoxPosture).
    /**
     * @brief Gets how much both legs follow the motion
     */
    f32 GetLegRatio() const;

    // NOTE: These three names are guesses, from the use in RPBoxLeg.
    /**
     * @brief Gets how much of its speed a leg keeps each frame
     */
    f32 GetLegLinRate() const;
    /**
     * @brief Gets how much of its angular momentum a leg keeps each frame
     */
    f32 GetLegAngRate() const;
    /**
     * @brief Gets the height that the feet stand on
     */
    f32 GetFloorHeight() const;

    void StoreReplay(u16 index);
    void ApplyReplay(f32 index);

    void UserDraw() const;
    void UserDraw2D();

    void CalcCollision();
    void CalcCollision2();
    /**
     * @brief Checks this boxer against another one
     */
    void CollideBoxer(RPBoxBoxer* pBoxer, BOOL first);
    /**
     * @brief Checks this boxer against the ring
     */
    void CollideField(RPBoxField* pField);
    void CollideSelf();
    void ApplyCollision();

    /**
     * @brief Gets the number of this boxer, 2 is the trainer
     */
    int GetNo() const {
        return mNo;
    }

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
    /**
     * @brief Calculates the matrix from the place where the boxer stands
     */
    inline void CalcMatrix(const nw4r::math::MTX34* pMtx);
    /**
     * @brief Moves the boxer to another place
     */
    inline void SetPosition(const nw4r::math::MTX34* pMtx);
    /**
     * @brief Resets what changes between rounds (guess)
     */
    void Restart();
    void CalcMode();
    void CalcAction();
    /**
     * @brief Moves mGuardParam to the limits of the current mode
     */
    void CalcGuardParam();
    void CalcBlend();
    /**
     * @brief Selects what the head looks at
     */
    void CalcLook();

public:
    int mNo;                          // at 0x14, 2 is the trainer
    u8 unk18;                         // at 0x18, whether the number is not 0
    u8 unk19;                         // at 0x19
    union {
        View mView;                   // at 0x1A
        struct {
            s8 mView3D;               // at 0x1A
            s8 mView2D;               // at 0x1B
            bool mIsPlayer;           // at 0x1C
            u16 mModeFlags;           // at 0x1E
        };
    };
    RPBoxArmInput mInputs[2];         // at 0x20
    RPBoxStateMgr<EMode> mStateMgr;   // at 0x50
    int unk70;                        // at 0x70, 0 to 5
    RPBoxStateMgr<EAction> mActionMgr; // at 0x74
    RPBoxStateMgr<EBlend> unk94;      // at 0x94
    RPBoxCtrl* mpCtrl;                // at 0xB4
    RPBoxGlove* mpGlove;              // at 0xB8
    RPBoxEffect* mpEffect;            // at 0xBC
    RPBoxCameraNormal* mpCamera;      // at 0xC0
    RPBoxPosture* mpPosture;          // at 0xC4
    RPBox_803048BC* unkC8;            // at 0xC8
    RPBoxWeave* mpWeave;              // at 0xCC
    RPBoxAvoid* mpAvoid;              // at 0xD0
    RPBoxStamina* mpStamina;          // at 0xD4
    RPBoxCondition* mpCondition;      // at 0xD8
    RPBoxCombination* mpCombination;  // at 0xDC
    Head* unkE0;                 // at 0xE0
    Body* unkE4;                 // at 0xE4
    Arm* mpArms[2];              // at 0xE8
    RPBoxLeg* mpLegs[2];              // at 0xF0
    BlendMgr* mpBlendMgr;        // at 0xF8
    RPBoxBoxer* mpOpponent;           // at 0xFC
    RPBoxSandbag* mpSandbag;          // at 0x100
    RPBoxBallManager* mpBallManager;  // at 0x104
    f32 unk108;                       // at 0x108, 0 far, 1 near (guess)
    f32 unk10C;                       // at 0x10C, lean of the body (guess)
    f32 unk110;                       // at 0x110
    f32 unk114;                       // at 0x114
    f32 unk118;                       // at 0x118
    nw4r::math::MTX34 mMtx;           // at 0x11C
    nw4r::math::MTX34 mInvMtx;        // at 0x14C
    nw4r::math::MTX34 unk17C;         // at 0x17C
    nw4r::math::VEC3 unk1AC;          // at 0x1AC, unkFC of the part that is hit
    f32 unk1B8;                       // at 0x1B8, power of the last hit
    u16 unk1BC;                       // at 0x1BC
    u16 unk1BE;                       // at 0x1BE
    f32 unk1C0;                       // at 0x1C0
    f32 unk1C4;                       // at 0x1C4
    f32 unk1C8;                       // at 0x1C8
    f32 unk1CC;                       // at 0x1CC
    f32 unk1D0;                       // at 0x1D0
    f32 unk1D4;                       // at 0x1D4
    f32 unk1D8;                       // at 0x1D8
    f32 unk1DC;                       // at 0x1DC
    f32 unk1E0;                       // at 0x1E0
    char unk1E4[0x1EC - 0x1E4];
    f32 unk1EC;                       // at 0x1EC
    f32 unk1F0;                       // at 0x1F0
    f32 unk1F4;                       // at 0x1F4
    u16 unk1F8;                       // at 0x1F8
    f32 unk1FC;                       // at 0x1FC
    f32 unk200;                       // at 0x200
    f32 unk204;                       // at 0x204
    f32 unk208;                       // at 0x208
    f32 unk20C;                       // at 0x20C
    f32 unk210;                       // at 0x210
    f32 unk214;                       // at 0x214
    f32 unk218;                       // at 0x218
    char unk21C[0x220 - 0x21C];
    nw4r::math::VEC3 unk220;          // at 0x220, offset of the colliders of the arms
    char unk22C[0x234 - 0x22C];
    f32 unk234;                       // at 0x234
    f32 unk238;                       // at 0x238
    f32 unk23C;                       // at 0x23C
    f32 unk240;                       // at 0x240
    RPBoxRigidParam mArmParam;        // at 0x244, of the rigid body of an arm
    nw4r::math::VEC3 unk264;          // at 0x264
    f32 unk270;                       // at 0x270
    f32 unk274;                       // at 0x274
    char unk278[0x27C - 0x278];
    nw4r::math::VEC3 unk27C;          // at 0x27C
    nw4r::math::VEC3 unk288;          // at 0x288
    nw4r::math::VEC3 unk294;          // at 0x294
    nw4r::math::VEC3 unk2A0;          // at 0x2A0
    nw4r::math::VEC3 unk2AC;          // at 0x2AC
    nw4r::math::VEC3 unk2B8;          // at 0x2B8
    nw4r::math::VEC3 unk2C4;          // at 0x2C4
    f32 unk2D0;                       // at 0x2D0
    f32 unk2D4;                       // at 0x2D4
    nw4r::math::VEC3 unk2D8;          // at 0x2D8
    nw4r::math::VEC3 unk2E4;          // at 0x2E4
    nw4r::math::VEC3 unk2F0;          // at 0x2F0
    f32 unk2FC;                       // at 0x2FC
    f32 unk300;                       // at 0x300
    f32 unk304;                       // at 0x304
    f32 unk308;                       // at 0x308
    f32 unk30C;                       // at 0x30C
    f32 unk310;                       // at 0x310
    f32 unk314;                       // at 0x314
    nw4r::math::VEC3 unk318;          // at 0x318
    nw4r::math::VEC3 unk324;          // at 0x324
    f32 unk330;                       // at 0x330
    f32 unk334;                       // at 0x334
    f32 unk338;                       // at 0x338
    nw4r::math::VEC3 unk33C;          // at 0x33C
    f32 unk348;                       // at 0x348
    f32 unk34C;                       // at 0x34C
    f32 unk350;                       // at 0x350
    f32 unk354;                       // at 0x354
    f32 unk358;                       // at 0x358
    f32 unk35C;                       // at 0x35C
    f32 unk360;                       // at 0x360
    f32 unk364;                       // at 0x364
    f32 unk368;                       // at 0x368
    f32 unk36C;                       // at 0x36C
    f32 unk370;                       // at 0x370
    u16 unk374;                       // at 0x374
    f32 unk378;                       // at 0x378
    f32 unk37C;                       // at 0x37C
    f32 unk380;                       // at 0x380
    nw4r::math::VEC3 unk384;          // at 0x384, turn of the arm that touches from the left
    nw4r::math::VEC3 unk390;          // at 0x390, turn of the arm that touches from the right
    f32 unk39C;                       // at 0x39C
    f32 unk3A0;                       // at 0x3A0
    f32 unk3A4;                       // at 0x3A4
    f32 unk3A8;                       // at 0x3A8
    u16 unk3AC;                       // at 0x3AC
    f32 unk3B0;                       // at 0x3B0
    f32 unk3B4;                       // at 0x3B4
    f32 unk3B8;                       // at 0x3B8
    f32 unk3BC;                       // at 0x3BC
    f32 unk3C0;                       // at 0x3C0
    f32 unk3C4;                       // at 0x3C4
    int mPunchNo;                     // at 0x3C8, counts the punches
    f32 unk3CC;                       // at 0x3CC
    f32 unk3D0;                       // at 0x3D0, progress of the hit stop
    int unk3D4;                       // at 0x3D4, arm that hits (guess)
    u16 unk3D8;                       // at 0x3D8
    f32 unk3DC;                       // at 0x3DC, frame count (guess)
    u16 unk3E0;                       // at 0x3E0, frames after a hit (guess)
    bool unk3E2;                       // at 0x3E2
    u8 unk3E3;                        // at 0x3E3
    BodyPart* mpHitBy;           // at 0x3E4, part of this boxer that is hit first
    RPBoxGuardParam mGuardParam;      // at 0x3E8

    // NOTE: The order of the virtual tables shows that these classes are inside
    // the boxer, after its states. Every name is a guess, and many members are
    // unknown.

public:
    /**
     * @brief Base of the parts of a boxer that can hit or be hit
     */
    class BodyPart {
    public:
        /**
         * @brief Kind of part
         */
        enum EKind { EKind_Head, EKind_Body, EKind_Arm, EKind_Leg };

        /**
         * @brief State of the shake after a hit (guess)
         */
        enum EShake { EShake_None, EShake_Start, EShake_End };

        /**
         * @brief Direction of the blend with the motion (guess)
         */
        enum EBlend { EBlend_Out, EBlend_In };

        static const int LEVEL_NONE = 8;

        enum {
            EFlag_0 = 1 << 0,
            EFlag_1 = 1 << 1,
            EFlag_Hit = 1 << 2, //!< Hit again by the same arm (guess)
            EFlag_HitBall = 1 << 3,
            EFlag_Floor = 1 << 4,      //!< Lies on the floor
            EFlag_FloorFirst = 1 << 5, //!< Was the first part on the floor
            EFlag_FloorStay = 1 << 6,  //!< Does not slide on the floor any more
        };

    public:
        RPBoxBoxer* mpBoxer;             // at 0x0
        RPBoxStateMgr<EShake> mShakeMgr; // at 0x4
        RPBoxStateMgr<EBlend> mBlendMgr; // at 0x24
        u32 mFlags;                      // at 0x44
        f32 unk48;                       // at 0x48
        f32 unk4C;                       // at 0x4C
        f32 unk50;                       // at 0x50
        f32 unk54;                       // at 0x54
        f32 mShake;                      // at 0x58
        int unk5C;                       // at 0x5C
        RPBoxMtxComplementer mComplementer; // at 0x60
        nw4r::math::VEC3 unkFC;          // at 0xFC
        nw4r::math::MTX34 mMtx;          // at 0x108
        u32 mHitFlags;                   // at 0x138
        u32 unk13C;                      // at 0x13C
        RPUtlRigid* unk140;              // at 0x140, rigid body

    public:
        BodyPart(RPBoxBoxer* pBoxer);
        virtual ~BodyPart() {} // at 0x8

        virtual void LoadResource();              // at 0xC
        virtual void Reset();                     // at 0x10
        virtual void VF_0x14();                   // at 0x14
        virtual void Calc();                      // at 0x18
        virtual void VF_0x1C();                   // at 0x1C
        virtual void CalcMtx();                   // at 0x20
        virtual void AddGravity(f32 /* accel */) {} // at 0x24
        virtual void ClearHit();                  // at 0x28
        /**
         * @brief Moves unk4C and unk50 towards the current blend direction
         */
        virtual void CalcPose();                  // at 0x2C
        virtual void CalcSpring() {}              // at 0x30
        virtual void ApplyCollision() {}          // at 0x34
        virtual void SetHitFlag(u32 flag);        // at 0x38
        virtual BOOL IsCollide() { return TRUE; } // at 0x3C
        virtual BOOL IsState(int state);          // at 0x40
        virtual EKind GetKind() = 0;              // at 0x44
        /**
         * @brief Sets how much of the simulation the part keeps
         */
        virtual void SetBlendRatio(f32 ratio); // at 0x48
        /**
         * @brief Slows the rigid body down and advances it
         */
        virtual void Integrate(f32 linRate, f32 angRate); // at 0x4C

        /**
         * @brief Stops the blend with the motion
         */
        void ClearBlend() {
            mBlendMgr.ChangeState(EBlend_Out);
            unk4C = 0.0f;
        }

        /**
         * @brief Advances the rigid body and pulls it to a target
         */
        void Move(const nw4r::math::MTX34* pTarget, f32 linRate, f32 angRate);
        void Follow(const nw4r::math::MTX34* pTarget);
        /**
         * @brief Changes the velocity of the rigid body after a contact
         */
        void Push(const nw4r::math::VEC3& rNormal, f32 restitution, f32 friction,
                  f32 depth);

        /**
         * @brief Starts to follow the motion
         *
         * @param level Priority, a lower one wins
         * @param speed Change per frame
         */
        void BlendIn(int level, f32 speed);
        /**
         * @brief Ends BlendIn of the same level
         */
        void BlendOut(int level, BOOL force, f32 speed);

        f32 GetBlendRatio() const {
            return mComplementer.mRatio;
        }
        f32 GetMotionRate() const {
            return unk4C;
        }
        /**
         * @brief Gets how much of the motion other joints should use
         */
        f32 GetMotionRatio() const {
            return RPBoxLerp(GetMotionRate(), GetBlendRatio(), 0.0f);
        }
    };

    /**
     * @brief Head
     */
    class Head : public BodyPart {
    public:
        class Collider;

        f32 mRadius;                    // at 0x148
        f32 mPunchRadius;               // at 0x14C, against the arms (guess)
        f32 mNeckHeight;                // at 0x150, base of the head on the body
        f32 mTurnRate;                  // at 0x154, how fast it turns to mTarget
        f32 mNodBackRate;               // at 0x158
        nw4r::math::VEC3 mNodMin;       // at 0x15C, only X is used
        nw4r::math::VEC3 mNodMax;       // at 0x168, X is backwards, Y is forwards
        u16 mNodFrameMin;               // at 0x174
        u16 mNodFrameMax;               // at 0x176
        f32 mNodLean;                   // at 0x178, lean that starts a nod
        RPBoxRigidParam mParam;         // at 0x17C
        f32 unk19C;                     // at 0x19C, scale of mTurnRate
        f32 mLookRate;                  // at 0x1A0, 0 forwards, 1 to the target
        f32 mNodFrame;                  // at 0x1A4, negative without a nod
        u16 mNodLength;                 // at 0x1A8
        nw4r::math::VEC3 mFront;        // at 0x1AC
        nw4r::math::VEC3 mTarget;       // at 0x1B8, what it looks at
        nw4r::math::VEC3 mNod;          // at 0x1C4, in half turns
        nw4r::math::VEC3 mNodStart;     // at 0x1D0
        nw4r::math::VEC3 mNodEnd;       // at 0x1DC
        nw4r::math::VEC3 mMove;         // at 0x1E8, smoothed movement
        nw4r::math::VEC3 mLastPos;      // at 0x1F4
        nw4r::math::VEC3 unk200;        // at 0x200
        nw4r::math::MTX34 unk20C;       // at 0x20C
        nw4r::math::MTX34 mPoseMtx;     // at 0x23C, from the motion
        RPBoxSpring* mpSpring;          // at 0x26C
        Collider* mpCollider;           // at 0x270

    public:
        /**
         * @brief Collider of the head
         */
        class Collider : public RPUtlCollider {
        public:
            Collider(Head* pHead) : mpHead(pHead) {}
            virtual ~Collider(); // at 0x8

            virtual void VF_0xC();
            virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                               f32 step);

            void SetKind(int kind);

        private:
            int mKind;         // at 0x60, what it is tested against
            Head* mpHead; // at 0x64
        };

    public:
        Head(RPBoxBoxer* pBoxer);
        virtual ~Head(); // at 0x8

        virtual void LoadResource();
        virtual void Reset();
        virtual void VF_0x14();
        virtual void Calc();
        virtual void VF_0x1C();
        virtual void CalcMtx();
        virtual void AddGravity(f32 accel);
        virtual void ClearHit();
        virtual void CalcPose();
        virtual void CalcSpring();
        virtual void ApplyCollision();
        virtual void SetHitFlag(u32 flag);
        virtual BOOL IsState(int state);
        virtual EKind GetKind() { return EKind_Head; }

        /**
         * @brief Sets the radius of the collider
         *
         * @param kind What it is tested against, see Collider
         */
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
     * @brief Upper body
     */
    class Body : public BodyPart {
    public:
        /**
         * @brief Which arms are ready (guess)
         */
        enum EState { EState_Guard, EState_Punch };

        static const int COLLIDER_MAX = 2;
        static const int SPHERE_MAX = 4;

    public:
        nw4r::math::MTX34 mHipMtx;      // at 0x148, turn of the hips
        nw4r::math::MTX34 mPoseMtx;     // at 0x178, mHipMtx with the turn of a win
        nw4r::math::MTX34 unk1A8;       // at 0x1A8, from the hips to the chest
        nw4r::math::MTX34 mChestMtx;    // at 0x1D8, smoothed, copied to unk1A8
        RPBoxMtxComplementer mUpperMtx; // at 0x208, chest in world space
        nw4r::math::MTX34 unk2A4;       // at 0x2A4
        RPBoxMtxComplementer mWaistMtx; // at 0x2D4, between the legs and mMtx
        RPBoxMtxBlendHit* mpBlendHit;   // at 0x370
        nw4r::math::MTX34 unk374;       // at 0x374, chest that faces the front
        nw4r::math::MTX34 unk3A4;       // at 0x3A4
        nw4r::math::MTX34 mLastMtx;     // at 0x3D4, before it lay on the floor
        nw4r::math::VEC3 mTilt;         // at 0x404, up axis in the boxer's space
        f32 unk410;                     // at 0x410, falls during a punch
        RPBoxStateMgr<EState> unk414;   // at 0x414
        f32 unk434;                     // at 0x434
        f32 unk438;                     // at 0x438
        nw4r::math::_VEC3 unk43C;       // at 0x43C, how the chest follows the lean
        f32 unk448;                     // at 0x448
        f32 unk44C;                     // at 0x44C, turn of the chest
        f32 unk450;                     // at 0x450, tilt of the hips to the front
        f32 unk454;                     // at 0x454, turn of the hips
        f32 unk458;                     // at 0x458, tilt of the hips to the side
        char unk45C[0x468 - 0x45C];
        nw4r::math::_VEC3 unk468;       // at 0x468, tilt and turn of the chest
        f32 mHipRate;                   // at 0x474
        f32 mChestRate;                 // at 0x478
        f32 unk47C;                     // at 0x47C
        f32 unk480;                     // at 0x480
        f32 unk484;                     // at 0x484
        f32 unk488;                     // at 0x488
        f32 unk48C;                     // at 0x48C
        f32 unk490;                     // at 0x490
        f32 mUpperRadius;               // at 0x494
        f32 mLowerRadius;               // at 0x498
        f32 unk49C;                     // at 0x49C
        f32 mUpperX;                    // at 0x4A0
        f32 mLowerX;                    // at 0x4A4
        f32 mUpperY;                    // at 0x4A8
        f32 mLowerY;                    // at 0x4AC
        f32 unk4B0;                     // at 0x4B0
        f32 mColliderRadius;            // at 0x4B4
        f32 mChestY;                    // at 0x4B8
        f32 mHipY;                      // at 0x4BC
        f32 unk4C0;                     // at 0x4C0
        u8 unk4C4;                      // at 0x4C4, frames before unk410 rises
        f32 unk4C8;                     // at 0x4C8
        f32 unk4CC;                     // at 0x4CC
        f32 unk4D0;                     // at 0x4D0, least value of unk410
        RPBoxRigidParam mParam;         // at 0x4D4
        RPUtlRigidCollider* mpRigid;    // at 0x4F4, same as unk140
        RPUtlCollider* mpColliders[COLLIDER_MAX]; // at 0x4F8, chest and hips

    public:
        /**
         * @brief Members of a sphere of the upper body
         * @details NOTE: The members are set before the virtual table, so they are in
         * a base class, as in RPBoxLeg. Its own table is not in the game.
         */
        class SphereBase : public RPUtlCollider {
        public:
            SphereBase(RPUtlRigidCollider* pRigid, Body* pBody, u8 no)
                : mpRigid(pRigid), mpBody(pBody), mNo(no) {}

        protected:
            RPUtlRigidCollider* mpRigid; // at 0x60
            Body* mpBody;           // at 0x64
            u8 mNo;                      // at 0x68
        };

        /**
         * @brief Sphere on the rigid body of the upper body
         */
        class Sphere : public SphereBase {
        public:
            Sphere(RPUtlRigidCollider* pRigid, Body* pBody, u8 no)
                : SphereBase(pRigid, pBody, no) {}
            virtual ~Sphere(); // at 0x8

            virtual void VF_0xC();
            virtual void ClearHit();
            virtual void OnSeparate(nw4r::math::VEC3* /* pDiff */,
                                    nw4r::math::VEC3* /* pGap */) {}
            virtual int OnKclHit(RPUtlKclOwner* /* pOwner */,
                                 RPUtlKclPrism* /* pPrism */,
                                 nw4r::math::VEC3* /* pNormal */, f32 /* depth */) {
                return 0;
            }
            virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                               f32 step);
        };

        /**
         * @brief Collider of the chest or the hips
         */
        class Collider : public RPUtlCollider {
        public:
            Collider(Body* pBody, u8 no);
            virtual ~Collider(); // at 0x8

            virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                               f32 step);
        };

    public:
        Body(RPBoxBoxer* pBoxer);
        virtual ~Body(); // at 0x8

        virtual void LoadResource();
        virtual void Reset();
        virtual void Calc();
        virtual void VF_0x1C();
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
        /**
         * @brief Calculates mWaistMtx from the legs
         */
        void CalcWaist();
        /**
         * @brief Moves the colliders of the chest and the hips (guess)
         */
        inline void CalcColliders();
        /**
         * @brief Calculates unk374 and unk3A4 from the lean of the boxer
         */
        void CalcFront();
    };

    /**
     * @brief Arm
     */
    class Arm : public BodyPart {
    public:
        class Collider;

        typedef RPBoxSide ESide;

        static const int SIDE_MAX = 2;

        //! Doing nothing in particular (guess)
        static const int ACTION_9 = 9;

        /**
         * @brief Part of a punch, and other moves of the arm
         */
        enum EPunch {
            EPunch_Guard,
            EPunch_Go,
            EPunch_Hit,
            EPunch_Back,
            EPunch_TiredIn,
            EPunch_Tired,
            EPunch_TiredOut,
            EPunch_7, //!< Guards while the other arm punches (guess)
            EPunch_8, //!< Guards (guess)
            EPunch_9,
            EPunch_10,
            EPunch_11,
            EPunch_12,
            EPunch_13,
            EPunch_14,
        };

        /**
         * @brief What the arm is doing
         */
        enum EAction {
            EAction_Guard = 1,
            EAction_Punch,
            EAction_Tired,
            EAction_4,
            EAction_5,
            EAction_6,
            EAction_7,
            EAction_8,
            EAction_9,
        };

        /**
         * @brief Where the tilt of the controller comes from (guess)
         */
        enum ETilt { ETilt_Free, ETilt_1, ETilt_2 };

        enum EUnk514 {};

        /**
         * @brief Questions for IsState
         */
        enum {
            EIs_Hit,
            EIs_PunchStart,
            EIs_Punch,
            EIs_Back,
            EIs_CanPunch,
            EIs_CanGuardPunch,
            EIs_Tired,
            EIs_7,
            EIs_12,
            EIs_9Start,
            EIs_14,
        };

        enum {
            EFlag2_1 = 1 << 1,
            EFlag2_2 = 1 << 2,
            EFlag2_3 = 1 << 3,
            EFlag2_4 = 1 << 4,
            EFlag2_5 = 1 << 5,
            EFlag2_6 = 1 << 6,
            EFlag2_7 = 1 << 7,
            EFlag2_8 = 1 << 8,
            EFlag2_9 = 1 << 9,
            EFlag2_10 = 1 << 10,
            EFlag2_11 = 1 << 11,
            EFlag2_12 = 1 << 12,
            EFlag2_13 = 1 << 13,
            EFlag2_14 = 1 << 14,
            EFlag2_15 = 1 << 15,
            EFlag2_16 = 1 << 16,
            EFlag2_17 = 1 << 17,
            EFlag2_18 = 1 << 18,
            EFlag2_19 = 1 << 19,
            EFlag2_20 = 1 << 20,
            EFlag2_21 = 1 << 21,
            EFlag2_22 = 1 << 22,
            EFlag2_23 = 1 << 23,
            EFlag2_24 = 1 << 24,
            EFlag2_25 = 1 << 25,
        };

    public:
        Arm(RPBoxBoxer* pBoxer, int side);
        virtual ~Arm(); // at 0x8

        virtual void LoadResource();
        virtual void Reset();
        virtual void VF_0x14();
        virtual void Calc();
        virtual void VF_0x1C();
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
        /**
         * @brief Called when this arm touches an arm of the other boxer
         */
        virtual void TouchArm(Arm* pArm); // at 0x50

        /**
         * @brief Sets the radius of the collider
         *
         * @param kind 0 for the sandbags, 1 for the balls
         */
        void SetColliderKind(int kind);

        /**
         * @brief Gets the ratio of mpBlendArm, only for the trainer
         */
        f32 GetBlendArmRatio() const;
        /**
         * @brief Gets how far the punch is, from 0 to 2 (guess)
         */
        f32 GetPunchFrame() const;

        /**
         * @brief Calculates where a punch would end
         *
         * @param[out] pTargets Miss, hit and block (guess)
         */
        void CalcTargets(nw4r::math::VEC3* pTargets) const;
        void CalcGuardPose(RPBoxPose* pPose) const;
        void CalcGuardMtx(nw4r::math::MTX34* pMtx,
                          const nw4r::math::VEC3* pAngle) const;
        void CalcGuardPos(nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pTilt) const;
        void CalcPunchHit();
        inline void CalcTiredRatio();

        /**
         * @brief Tests whether the arm is on its way to the target (guess)
         */
        BOOL IsPunch() {
            return IsState(EIs_Punch);
        }

        /**
         * @brief Gets the other arm of the same boxer
         */
        inline Arm* GetOther() const;

        /**
         * @brief Gets the side of this arm, see gRPBoxSideSigns
         */
        ESide GetSide() const {
            return mSide;
        }
        /**
         * @brief Gets the hit flag that tells which side touched the other arm
         * @details NOTE: Name is a guess
         */
        u32 GetSideFlag() const {
            int flag = 1 << 1;
            if (mSide == 0) {
                flag = 1 << 0;
            }
            return flag;
        }
        //! NOTE: Name is a guess
        RPUtlCollider* GetCollider() const {
            return mpCollider;
        }
        /**
         * @brief Tests whether the next punch does not depend on the tilt (guess)
         */
        BOOL IsFreePunch() const {
            BOOL isFree = TRUE;
            if (mpBoxer->unk70 != 1 &&
                mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Wait) {
                isFree = FALSE;
            }
            return isFree;
        }
        bool IsFlag2(u32 flag) const {
            return mFlags2 & flag;
        }
        //! Tests whether the punch broke the sandbag (guess)
        BOOL IsCrash() const {
            return (mFlags2 >> 9) & 1;
        }
        int GetPunchKind() const {
            return mPunch.mKind;
        }
        int GetAction() const {
            return mActionMgr.GetState();
        }
        //! Gets the result of the punch in the terms of RPBoxDirector
        int GetHitStrength() const {
            return mPunch.unk114;
        }

    public:
        ESide mSide;                        // at 0x148
        int mPunchNo;                       // at 0x14C
        RPBoxSpring* mpSpring;              // at 0x150
        Collider* mpCollider;          // at 0x154
        f32 mPunchRatio;                    // at 0x158
        f32 mPosRatio;                      // at 0x15C
        f32 mRotRatio;                      // at 0x160
        f32 unk164;                         // at 0x164
        RPBoxPose mGuardPose;               // at 0x168, in world space
        RPBoxPose mLocalPose;               // at 0x1A4, guard before mUpperMtx
        RPBoxPose mStartPose;               // at 0x1E0
        RPBoxPose mTargetPose;              // at 0x21C
        RPBoxPose mPose;                    // at 0x258
        char unk294[0x2A0 - 0x294];
        nw4r::math::VEC3 unk2A0;            // at 0x2A0
        f32 unk2AC;                         // at 0x2AC
        RPBoxStateMgr<EPunch> mPunchMgr;    // at 0x2B0
        RPBoxPunch mPunch;                  // at 0x2D0
        nw4r::math::VEC3 mFixedTilt;        // at 0x414
        f32 mFixedRatio;                    // at 0x420
        f32 mPosRate;                       // at 0x424
        f32 mRotRate;                       // at 0x428
        nw4r::math::VEC3 mTilt;             // at 0x42C
        nw4r::math::VEC3 mSmoothTilt;       // at 0x438
        nw4r::math::VEC3 mGuardPos;         // at 0x444
        nw4r::math::VEC3 mAngle;            // at 0x450
        nw4r::math::VEC3 unk45C;            // at 0x45C
        nw4r::math::VEC3 mShoulderPos;      // at 0x468
        nw4r::math::VEC3 unk474;            // at 0x474
        nw4r::math::VEC3 unk480;            // at 0x480
        nw4r::math::VEC3 mElbowPos;         // at 0x48C
        nw4r::math::VEC3 mElbowDir;         // at 0x498
        nw4r::math::VEC3 unk4A4;            // at 0x4A4
        nw4r::math::VEC3 mTargets[3];       // at 0x4B0
        RPBoxStateMgr<EAction> mActionMgr;  // at 0x4D4
        RPBoxStateMgr<ETilt> mTiltMgr;      // at 0x4F4
        RPBoxStateMgr<EUnk514> unk514;      // at 0x514
        f32 unk534;                         // at 0x534
        RPBoxMtxBlendLoop* mpBlendLoop;     // at 0x538
        RPBoxMtxBlendArm* mpBlendArm;       // at 0x53C
        RPBoxMtxComplementer mLowerMtx;     // at 0x540, elbow to hand
        RPBoxMtxComplementer mUpperMtx;     // at 0x5DC, shoulder to elbow
        int mTouchSide;                     // at 0x678
        f32 mTouchRight;                    // at 0x67C
        u32 mFlags2;                        // at 0x680
        RPUtlRingBuffer<nw4r::math::VEC3>* mpPosHistory;  // at 0x684
        RPUtlRingBuffer<nw4r::math::VEC3>* mpTiltHistory; // at 0x688

    public:
        /**
         * @brief Collider of an arm
         */
        class Collider : public RPUtlCollider {
        public:
            Collider(Arm* pArm) : mpArm(pArm) {}
            virtual ~Collider(); // at 0x8

            virtual void VF_0xC();
            virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                               f32 step);

        private:
            Arm* mpArm; // at 0x60
            f32 mSpeed;      // at 0x64
        };
    };

    /**
     * @brief Decides how much the simulation moves the parts of a boxer
     * @details The rest comes from the motion.
     */
    class BlendMgr {
    public:
        /**
         * @brief Which motion plays
         */
        enum EMotion {
            EMotion_None,
            EMotion_1,
            EMotion_2,
            EMotion_3,
            EMotion_4,
            EMotion_5,
            EMotion_6,
            EMotion_7,
            EMotion_8,
            EMotion_9,
            EMotion_10,
            EMotion_11,
            EMotion_12,
            EMotion_13,
        };

        enum EState { EState_None, EState_Play, EState_End };

    public:
        BlendMgr(RPBoxBoxer* pBoxer);

    private:
        RPBoxBoxer* mpBoxer;              // at 0x0
        RPBoxStateMgr<EMotion> mMotionMgr; // at 0x4
        RPBoxStateMgr<EState> mStateMgr;  // at 0x24
        int unk44;                        // at 0x44
        s16 mFadeIn;                      // at 0x48
        s16 mFadeOut;                     // at 0x4A
        s16 mLength;                      // at 0x4C, -1 has no end
        f32 mFrame;                       // at 0x50
        f32 mRatio;                       // at 0x54
        f32 mSpeed;                       // at 0x58
        char unk5C[0x60 - 0x5C];
        f32 unk60;                        // at 0x60

    public:
        virtual ~BlendMgr() {} // at 0x8

        void Calc();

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
            unk44 = mMotionMgr.GetState();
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
