#ifndef RP_SPORTS_BOX_BOXER_H
#define RP_SPORTS_BOX_BOXER_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxArm;
class RPBoxBlendMgr;
class RPBoxBody;
class RPBoxBodyPart;
class RPBoxAvoid;
class RPBoxBallManager;
class RPBoxCameraNormal;
class RPBoxCombination;
class RPBoxCondition;
class RPBoxCtrl;
class RPBoxEffect;
class RPBoxField;
class RPBoxGlove;
class RPBoxHead;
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

/**
 * @brief Boxer
 */
class RPBoxBoxer : public RP_DEBUG_STUB_6, public RPBoxHitTarget {
public:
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
     * @details RPBoxArm::EAction has the same thing for one arm.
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

    RPBoxArm* GetSideArm(int side) const {
        return mpArms[side];
    }
    RPBoxLeg* GetSideLeg(int side) const {
        return mpLegs[side];
    }
    RPBoxArm*& GetArm(int side) {
        return mpArms[side];
    }
    /**
     * @brief Gets the arm that hits (guess)
     */
    RPBoxArm* GetHitArm() const {
        return mpArms[unk3D4];
    }

    /**
     * @brief Tests what the boxer is doing
     */
    bool IsAction(int action);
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
    BOOL IsHandVisible(int side);

    bool IsFlag5() const {
        return mModeFlags & EFlag_5;
    }
    bool IsLeftHand() const {
        return mModeFlags & EFlag_LeftHand;
    }
    /**
     * @brief Gets the arm of the hand that is used more (guess)
     */
    int GetMainSide() const {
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

    void UserDraw();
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
    RPBoxHead* unkE0;                 // at 0xE0
    RPBoxBody* unkE4;                 // at 0xE4
    RPBoxArm* mpArms[2];              // at 0xE8
    RPBoxLeg* mpLegs[2];              // at 0xF0
    RPBoxBlendMgr* mpBlendMgr;        // at 0xF8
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
    RPBoxBodyPart* mpHitBy;           // at 0x3E4, part of this boxer that is hit first
    RPBoxGuardParam mGuardParam;      // at 0x3E8
};

//! @}

// Not at the top: the order of the virtual tables shows that the original
// declares the boxer before its body parts.
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>

#endif
