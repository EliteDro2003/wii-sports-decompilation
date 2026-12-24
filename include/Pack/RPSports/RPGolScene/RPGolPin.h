#ifndef RP_SPORTS_GOL_PIN_H
#define RP_SPORTS_GOL_PIN_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pin with a flag that moves in the wind
 *
 * RPGolFieldManager makes one for each pin position of the hole, and only
 * calculates the one that is in use. The flag plays a mix of three
 * animations, by the wind speed, and bends when a ball hits it. The pin gets
 * larger far from the camera, and fades out when the ball is near it on the
 * green.
 */
class RPGolPin : public RPGolModel, public IRPGrpModelCallback {
public:
    RPGolPin();
    virtual ~RPGolPin() {} // at 0x8

    virtual void EditJointLocalMtx(RPGrpModel* pModel, u16 idx,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* pScale); // at 0xC

    void Create(Placement* pPlacement, int unused);
    void Calc();
    void Reset();
    void SetupShot();
    void CalcModel();
    void DrawLine();

    BOOL TestHitPole(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius);
    BOOL TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth);

    void SetWind(int speed, f32 angle);
    void AddShake(f32 shake);

private:
    /**
     * @brief Orientation and position
     */
    struct Frame {
        void FromMtx(const nw4r::math::MTX34& rMtx) {
            dir.x.Set(rMtx._00, rMtx._10, rMtx._20);
            dir.y.Set(rMtx._01, rMtx._11, rMtx._21);
            dir.z.Set(rMtx._02, rMtx._12, rMtx._22);
            pos.Set(rMtx._03, rMtx._13, rMtx._23);
        }
        void ToMtx(nw4r::math::MTX34* pMtx) const {
            pMtx->_00 = dir.x.x;
            pMtx->_01 = dir.y.x;
            pMtx->_02 = dir.z.x;
            pMtx->_03 = pos.x;
            pMtx->_10 = dir.x.y;
            pMtx->_11 = dir.y.y;
            pMtx->_12 = dir.z.y;
            pMtx->_13 = pos.y;
            pMtx->_20 = dir.x.z;
            pMtx->_21 = dir.y.z;
            pMtx->_22 = dir.z.z;
            pMtx->_23 = pos.z;
        }

        RPGolDir dir;  // at 0x0
        RPGolVec3 pos; // at 0x24
    };

    void UpdateFlag();
    void SetFlagRate(f32 rate);
    void UpdateVisible();

    f32 mAlpha;         // at 0x54, opacity, from 0 to 1
    f32 mMaxFrame;      // at 0x58, last frame of the fade animation
    bool mIsVisible;    // at 0x5C, false: fades out, or is hidden
    u16 mFlagJoint1;    // at 0x5E, flag joint with the lower index
    u16 mFlagJoint2;    // at 0x60, flag joint with the higher index
    RPGolModel mShadow; // at 0x64, model of the shadow on the ground
    f32 mWind;          // at 0xB4, wind speed, from 0 to 1
    f32 mShake;         // at 0xB8, bend after a hit, from 0 to 1
    Frame mFlag;        // at 0xBC, plate that the balls hit
};

//! @}

#endif
