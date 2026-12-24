#ifndef RP_SPORTS_TNS_AUDIENCE_H
#define RP_SPORTS_TNS_AUDIENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsObjBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjPool.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysKokeshi;
class RPSysMiddleDB;
class RPTnsAudience;
class RPUtlModel;

// NOTE: Only the class name RPTnsAudience is official (from the unit name). The
// other names are guesses.

/**
 * @brief Mii in the audience
 *
 * @details It stands beside the court and turns its head to the ball. While the
 * audience cheers, it jumps and looks at a target position instead.
 */
class RPTnsAudienceItem : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Animations
     */
    enum EAnm {
        EAnm_Wait,
        EAnm_Jump,

        EAnm_Max
    };

    RPTnsAudienceItem();
    virtual ~RPTnsAudienceItem() {} // at 0x8

    void CreateModel();
    void LoadResource();
    void Calc();

    inline void Reset();
    inline void Entry();
    inline void StartWait();
    inline void StartJump();

    void SetParent(RPTnsAudience* pParent) {
        mpParent = pParent;
    }

    RPUtlModel* GetBodyModel() const {
        return mpBodyModel;
    }

    void SetTarget(const nw4r::math::VEC3* pTarget) {
        mTarget = *pTarget;
    }

    void LookAtTarget() {
        mFlags |= EFlag_LookAtTarget;
    }
    void ClearFlags() {
        mFlags = 0;
    }

private:
    enum {
        //! Look at the target instead of the ball
        EFlag_LookAtTarget = 1 << 0,
    };

    void CalcHead();

private:
    RPSysKokeshi* mpKokeshi;  // at 0x4
    RPUtlModel* mpHeadModel;  // at 0x8
    RPUtlModel* mpBodyModel;  // at 0xC
    f32 mPitch;               // at 0x10, of the head, in degrees
    f32 mYaw;                 // at 0x14, of the head, in degrees
    BOOL mIsVisible;          // at 0x18, in at least one player view
    u32 mFlags;               // at 0x1C
    nw4r::math::VEC3 mTarget; // at 0x20, for EFlag_LookAtTarget
    RPTnsAudience* mpParent;  // at 0x2C
};

/**
 * @brief Miis that watch the match from both sides of the court
 *
 * @details RPTnsObjManager owns it. It exists only in EGameMode_Vs.
 * All ITEM_MAX Miis are created at the start, but only the ones that SetRatio
 * took out of the pool are updated and drawn.
 */
class RPTnsAudience : public RPTnsObjBase {
public:
    RPTnsAudience();

    virtual void OnReset() override;      // at 0xC
    virtual void LoadResource() override; // at 0x10
    virtual void Calc() override;         // at 0x1C
    virtual void CalcModel() override;    // at 0x24

    void SetRatio(f32 ratio);
    void Cheer();
    void Settle();
    void Watch(const nw4r::math::VEC3* pTarget);

    RPSysMiddleDB* GetMiddleDB() const {
        return mpMiddleDB;
    }

private:
    static const int ITEM_MAX = 48;

    RPTnsObjPool<RPTnsAudienceItem>* mpPool; // at 0x8
    RPSysMiddleDB* mpMiddleDB;               // at 0xC, gives the Miis
};

//! @}

#endif
