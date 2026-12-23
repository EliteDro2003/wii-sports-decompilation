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
 */
class RPGolPin : public RPGolModel, public IRPGrpModelCallback {
public:
    RPGolPin();
    virtual ~RPGolPin() {} // at 0x8

    /**
     * @brief Bends the flag after a hit
     */
    virtual void EditJointLocalMtx(RPGrpModel* pModel, u16 idx,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* pScale); // at 0xC

    void Create(Placement* pPlacement, int unused);
    void Calc();
    void Reset();
    void SetupShot();
    /**
     * @brief Draws the model
     */
    void CalcModel();
    /**
     * @brief Draws the pin as a line, so that it shows from far away
     */
    void DrawLine();

    /**
     * @brief Tests whether a ball hits the pole
     */
    BOOL TestHitPole(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius);
    /**
     * @brief Tests whether a ball hits the flag
     */
    BOOL TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth);

    /**
     * @brief Sets the wind that moves the flag
     *
     * @param speed Wind speed (0-15)
     * @param angle Wind direction, in radians
     */
    void SetWind(int speed, f32 angle);
    /**
     * @brief Shakes the flag
     */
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

    f32 mAlpha;         // at 0x54
    f32 mMaxFrame;      // at 0x58, last frame of the fade animation
    bool mIsVisible;    // at 0x5C
    u16 mFlagJoint1;    // at 0x5E
    u16 mFlagJoint2;    // at 0x60
    RPGolModel mShadow; // at 0x64
    f32 mWind;          // at 0xB4, from 0 to 1
    f32 mShake;         // at 0xB8, from 0 to 1
    Frame mFlag;        // at 0xBC, plate that the balls hit
};

//! @}

#endif
