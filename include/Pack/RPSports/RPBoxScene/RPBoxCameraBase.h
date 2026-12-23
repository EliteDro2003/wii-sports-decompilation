#ifndef RP_SPORTS_BOX_CAMERA_BASE_H
#define RP_SPORTS_BOX_CAMERA_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPGrpScreen;

// NOTE: Only the name of RPBoxCameraBase is official (from the unit name). The
// rest are guesses.

/**
 * @brief Base of the cameras
 * @details Can move from one place to another over some frames.
 */
class RPBoxCameraBase : public RPGrpCamera {
public:
    /**
     * @brief Parts of the boxers, see GetPartPos
     */
    enum EPart {
        EPart_Head,       //!< In front of the head (guess)
        EPart_Chest,      //!< Fixed height on the boxer
        EPart_Glove,      //!< In front of mpGlove
        EPart_HeadCenter, //!< Between EPart_Head of both boxers
        EPart_ChestCenter, //!< Between EPart_Chest of both boxers
        EPart_Arm0,
        EPart_Arm1,
        EPart_Body,
    };

    /**
     * @brief How a camera move speeds up and slows down
     */
    enum ECurve {
        ECurve_Linear,
        ECurve_Smooth, //!< Slow at both ends
        ECurve_Out,    //!< Slow at the end
        ECurve_In,     //!< Slow at the start
    };

    /**
     * @brief Camera that looks at a target
     */
    struct LookAt {
        nw4r::math::_VEC3 target; // at 0x0
        nw4r::math::_VEC3 pos;    // at 0xC
        nw4r::math::_VEC3 up;     // at 0x18
    };

    /**
     * @brief Camera that turns around a target
     */
    struct Orbit {
        nw4r::math::_VEC3 target;   // at 0x0
        nw4r::math::_VEC3 rotation; // at 0xC
        f32 distance;              // at 0x18
    };

    /**
     * @brief One end of a camera move
     */
    struct Place {
        enum EType {
            EType_LookAt,
            EType_Orbit,
            EType_None,
        };

        EType type;    // at 0x0
        LookAt lookAt; // at 0x4
        Orbit orbit;   // at 0x28
    };

public:
    RPBoxCameraBase();
    virtual ~RPBoxCameraBase() {} // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14

    bool IsMove() const {
        return mIsMove == TRUE;
    }

    f32 GetFovy() const {
        return mFovy;
    }

    /**
     * @brief Starts a move from the first place to the second one
     */
    void StartMove(u16 length, ECurve curve);

    /**
     * @brief Makes the current view the first place
     */
    void SetFromCurrent();
    void SetFrom(const LookAt& rLookAt);
    void SetFrom(const Orbit& rOrbit);
    void SetTo(const LookAt& rLookAt);
    void SetTo(const Orbit& rOrbit);

    /**
     * @brief Blends two places
     *
     * @param[out] pMtx View matrix
     * @param ratio Blend ratio
     * @param curve Blend curve
     * @param pFrom Place at zero
     * @param pTo Place at one
     */
    static void Blend(nw4r::math::MTX34* pMtx, f32 ratio, ECurve curve,
                      const Place* pFrom, const Place* pTo);

    /**
     * @brief Gets the position of a part of a boxer
     */
    void GetPartPos(u8 boxer, EPart part, nw4r::math::VEC3* pPos) const;
    /**
     * @brief Gets the direction that a boxer faces, in degrees
     */
    f32 GetBoxerDir(u8 boxer) const;
    /**
     * @brief Moves a position on the screen
     */
    void OffsetOnScreen(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rPos,
                        const nw4r::math::VEC2& rOffset) const;

    void SetScreen(RPGrpScreen* pScreen) {
        mpScreen = pScreen;
    }

protected:
    BOOL mIsMove;          // at 0x178
    ECurve mCurve;         // at 0x17C
    Place mPlaces[2];      // at 0x180
    f32 mMoveRatio;        // at 0x208
    f32 mMoveFrame;        // at 0x20C
    u16 mMoveLength;       // at 0x210
    RPGrpScreen* mpScreen; // at 0x214
    bool unk218;           // at 0x218
    f32 mFovy;             // at 0x21C
};

/**
 * @brief Base of the cameras that RPBoxCameraManager owns
 * @details Shows numbered scenes. Its functions are in the unit of
 * RPBoxCameraManager. Every name is a guess.
 */
class RPBoxCameraDemo : public RPBoxCameraBase {
public:
    /**
     * @brief Constructor
     *
     * @param boxer Boxer to show, for the cameras that only show one
     */
    RPBoxCameraDemo(u8 boxer);
    virtual ~RPBoxCameraDemo() {} // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14

    virtual void VF_0x18();                        // at 0x18
    virtual void CalcScene(u16 no, f32 frame) = 0; // at 0x1C
    virtual int GetKind() const = 0;               // at 0x20

    /**
     * @brief Requests a scene
     */
    void StartScene(u16 no) {
        mStateMgr.ChangeState(no);
        unk23C = 0;
    }

    /**
     * @brief Tests whether the camera has just left a scene
     */
    bool IsFinishScene(u16 no) const {
        return mStateMgr.GetPrevState() == no && unk23C == 0;
    }

    u16 GetScene() const {
        return mStateMgr.GetState();
    }

protected:
    /**
     * @brief Resets this class and its base
     */
    void ResetDemo() {
        mStateMgr.Reset(0);
        unk23C = 0;
        RPBoxCameraBase::Reset();
    }

protected:
    u8 mBoxer;                    // at 0x220
    RPBoxStateMgr<u16> mStateMgr; // at 0x224
    u16 unk23C;                   // at 0x23C
    u16 unk23E;                   // at 0x23E, bit 0 keeps the scene once
};

//! @}

#endif
