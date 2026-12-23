#ifndef RP_SPORTS_BOX_BLEND_MGR_H
#define RP_SPORTS_BOX_BLEND_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: No official symbols exist for this class. It is in the unit of
// RPBoxBoxer. Every name is a guess.

/**
 * @brief Decides how much the simulation moves the parts of a boxer
 * @details The rest comes from the motion.
 */
class RPBoxBlendMgr {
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
    RPBoxBlendMgr(RPBoxBoxer* pBoxer) : mpBoxer(pBoxer) {}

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
    virtual ~RPBoxBlendMgr() {} // at 0x8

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

//! @}

#endif
