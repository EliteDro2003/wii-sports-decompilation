#ifndef RP_SPORTS_BOX_PUNCH_H
#define RP_SPORTS_BOX_PUNCH_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxHitTarget;
struct RPBoxPose;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. This header has what RPBoxBoxer needs. RPBoxPunchHit is the view
// that the targets have of this class.

/**
 * @brief Punch of one arm
 */
class RPBoxPunch {
public:
    /**
     * @brief Part of the punch
     */
    enum EState {
        EState_Start,
        EState_Wait, //!< Not punching
        EState_Go,
        EState_Hit, //!< Stopped by what it hit
        EState_Back,
    };

    /**
     * @brief Result of the punch
     */
    enum EResult {
        EResult_None,
        EResult_Glove,
        EResult_Block,
        EResult_Head,
        EResult_Body,
        EResult_Cross,
        EResult_Ball,
        EResult_7,
        EResult_8,
        EResult_Sandbag,
        EResult_10,
    };

    enum {
        EFlag_3 = 1 << 3,
        EFlag_7 = 1 << 7, //!< Counters the other boxer (guess)
        EFlag_HitEnd = 1 << 8,
    };

public:
    int mSide;                        // at 0x0
    RPBoxStateMgr<EState> mStateMgr;  // at 0x4
    int mKind;                        // at 0x24
    f32 mPower;                       // at 0x28
    nw4r::math::VEC3 mDir;            // at 0x2C
    char unk38[0xC0 - 0x38];
    nw4r::math::VEC3 mOffset;         // at 0xC0
    u16 unkCC;                        // at 0xCC
    f32 unkD0;                        // at 0xD0
    f32 unkD4;                        // at 0xD4
    f32 unkD8;                        // at 0xD8
    f32 unkDC;                        // at 0xDC
    f32 unkE0;                        // at 0xE0
    f32 unkE4;                        // at 0xE4
    f32 unkE8;                        // at 0xE8
    f32 unkEC;                        // at 0xEC
    f32 unkF0;                        // at 0xF0
    f32 mHitRatio;                    // at 0xF4
    f32 unkF8;                        // at 0xF8
    f32 unkFC;                        // at 0xFC
    f32 mHitRatioMax;                 // at 0x100
    f32 unk104;                       // at 0x104
    f32 unk108;                       // at 0x108
    u16 mFlags;                       // at 0x10C
    u16 mHitStop;                     // at 0x10E
    int mResult;                      // at 0x110
    int unk114;                       // at 0x114, strength of the hit (guess)
    nw4r::math::VEC3 mHitPos;         // at 0x118
    nw4r::math::VEC3 mForce;          // at 0x124
    nw4r::math::VEC3 mHitOtherPos;    // at 0x130
    RPBoxHitTarget* mpTarget;         // at 0x13C

public:
    RPBoxPunch(int side);
    virtual ~RPBoxPunch() {} // at 0x8

    void Reset();
    void Cancel();
    void Calc();

    /**
     * @brief Starts a punch
     */
    void Start(int kind, const nw4r::math::VEC3* pDir,
               const nw4r::math::VEC3* pPos, const RPBoxPose* pTarget,
               const nw4r::math::MTX34* pMtx, BOOL isFront, u16 combo,
               f32 speed, f32 rate, f32 height);
    void CalcTarget(const nw4r::math::MTX34* pMtx);

    /**
     * @brief Calculates how far the arm is along the punch
     */
    void CalcRatio(f32* pRatio, f32* pPosRatio, f32* pRotRatio, f32 min);

    /**
     * @brief Records what the punch hit
     *
     * @return Whether the punch could hit
     */
    BOOL Hit(RPBoxHitTarget* pTarget, int result,
             const nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pOtherPos,
             f32 power);
    /**
     * @brief Gives the punch to the target that it hit
     */
    void ApplyHit();

    /**
     * @brief Makes the punch slow, for a boxer without stamina
     */
    void SetTired();
    /**
     * @brief Shortens the stop when both arms punch
     */
    void ClearHitStop();

    /**
     * @brief Gets the frame of the last possible hit
     */
    u16 GetHitFrame() const;
    /**
     * @brief Gets how far the arm reaches past the target
     */
    f32 GetReach(int kind) const;

    f32 GetPower() const {
        return mPower * unkD0;
    }
};

//! @}

#endif
