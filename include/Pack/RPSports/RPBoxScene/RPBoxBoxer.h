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
        EFlag_7 = 1 << 7,
    };

public:
    RPBoxBoxer(int no);
    // Implicit destructor, at 0x8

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

    /**
     * @brief Gets the arm that hits (guess)
     */
    RPBoxArm* GetHitArm() const {
        return mpArms[unk3D4];
    }

    /**
     * @brief Tests what the boxer is doing
     */
    BOOL IsAction(int action);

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

public:
    int mNo;                          // at 0x14, 2 is the trainer
    bool unk18;                       // at 0x18, whether the number is not 0
    u8 unk19;                         // at 0x19
    s8 mView3D;                       // at 0x1A
    s8 mView2D;                       // at 0x1B
    bool mIsPlayer;                   // at 0x1C
    u16 mModeFlags;                   // at 0x1E
    char unk20[0x50 - 0x20];
    RPBoxStateMgr<EMode> mStateMgr;   // at 0x50
    char unk70[0x74 - 0x70];
    RPBoxStateMgr<int> mActionMgr;    // at 0x74
    RPBoxStateMgr<int> unk94;         // at 0x94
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
    RPBoxBodyPart* unkE0;             // at 0xE0, body part of 0x274 bytes
    RPBoxBodyPart* unkE4;             // at 0xE4, body part of 0x500 bytes
    RPBoxArm* mpArms[2];              // at 0xE8
    RPBoxLeg* mpLegs[2];              // at 0xF0
    void* unkF8;                      // at 0xF8
    RPBoxBoxer* mpOpponent;           // at 0xFC
    RPBoxSandbag* mpSandbag;          // at 0x100
    RPBoxBallManager* mpBallManager;  // at 0x104
    char unk108[0x11C - 0x108];
    nw4r::math::MTX34 mMtx;           // at 0x11C
    char unk14C[0x3D4 - 0x14C];
    int unk3D4;                       // at 0x3D4, arm that hits (guess)
    char unk3D8[0x3DC - 0x3D8];
    f32 unk3DC;                       // at 0x3DC, frame count (guess)
    char unk3E0[0x43C - 0x3E0];
};

//! @}

#endif
