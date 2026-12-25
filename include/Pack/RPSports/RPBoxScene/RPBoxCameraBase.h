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
 * @brief Base of the cameras of the boxing scene
 * @details Moves from one place to another over some frames: set the two places
 * with SetFrom and SetTo, then call StartMove. A camera can also place itself
 * in each frame. It then needs no move, or sets mIsPlaced to skip it.
 */
class RPBoxCameraBase : public RPGrpCamera {
public:
    /**
     * @brief Parts of the boxers, see GetPartPos
     */
    enum EPart {
        EPart_Head,        //!< Below the origin of RPBoxHead
        EPart_Chest,       //!< Fixed point above the feet
        EPart_ModelHead,   //!< Head of the model, which a replay moves too
        EPart_HeadCenter,  //!< Between EPart_Head of both boxers
        EPart_ChestCenter, //!< Between EPart_Chest of both boxers
        EPart_LeftArm,
        EPart_RightArm,
        EPart_Body, //!< Rigid body of the upper body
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
        nw4r::math::_VEC3 up;     // at 0x18, not used by Blend
    };

    /**
     * @brief Camera that turns around a target
     * @details The distance is negative. A negative X rotation puts the camera
     * above the target, a positive one below it. With the Y rotation of
     * GetBoxerDir it is in front of the boxer.
     */
    struct Orbit {
        nw4r::math::_VEC3 target;   // at 0x0
        nw4r::math::_VEC3 rotation; // at 0xC, in degrees
        f32 distance;               // at 0x18
    };

    /**
     * @brief One end of a camera move
     */
    struct Place {
        enum EType {
            EType_LookAt,
            EType_Orbit,
            EType_None, //!< Identity matrix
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

    void StartMove(u16 length, ECurve curve);

    void SetFromCurrent();
    void SetFrom(const LookAt& rLookAt);
    void SetFrom(const Orbit& rOrbit);
    void SetTo(const LookAt& rLookAt);
    void SetTo(const Orbit& rOrbit);

    static void Blend(nw4r::math::MTX34* pMtx, f32 ratio, ECurve curve,
                      const Place* pFrom, const Place* pTo);

    void GetPartPos(u8 boxer, EPart part, nw4r::math::VEC3* pPos) const;
    f32 GetBoxerDir(u8 boxer) const;
    void OffsetOnScreen(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rPos,
                        const nw4r::math::VEC2& rOffset) const;

    void SetScreen(RPGrpScreen* pScreen) {
        mpScreen = pScreen;
    }

protected:
    BOOL mIsMove;          // at 0x178
    ECurve mCurve;         // at 0x17C
    Place mPlaces[2];      // at 0x180, start and end of the move
    f32 mMoveRatio;        // at 0x208
    f32 mMoveFrame;        // at 0x20C, in game frames
    u16 mMoveLength;       // at 0x210
    RPGrpScreen* mpScreen; // at 0x214, of the view that shows this camera
    bool mIsPlaced;        // at 0x218, skips the move for one frame
    f32 mFovy;             // at 0x21C
};

/**
 * @brief Base of the cameras that RPBoxCameraManager owns
 * @details Shows numbered scenes. A scene either starts moves or places the
 * camera itself in each frame. When it does neither, scene 0 follows. The
 * functions are in the unit of RPBoxCameraManager. Every name is a guess.
 */
class RPBoxCameraDemo : public RPBoxCameraBase {
public:
    //! No scene, each class adds its own from 1 on
    enum { EScene_None = 0 };

    /**
     * @brief Constructor
     *
     * @param boxer Boxer to show, only RPBoxCameraSplit gets another one than 0
     */
    RPBoxCameraDemo(u8 boxer);
    virtual ~RPBoxCameraDemo() {} // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14

    //! Runs once after the constructor. It is empty in every class, so its
    //! purpose is unknown
    virtual void VF_0x18();                        // at 0x18
    virtual void CalcScene(u16 no, f32 frame) = 0; // at 0x1C
    //! Gets a different number for each class, not called
    virtual int GetKind() const = 0;               // at 0x20

    /**
     * @brief Requests a scene, the next Calc starts it
     */
    void StartScene(u16 no) {
        mStateMgr.ChangeState(no);
        unk23C = 0;
    }

    /**
     * @brief Tests whether a scene was the last one before the current one
     */
    bool IsFinishScene(u16 no) const {
        return mStateMgr.GetPrevState() == no && unk23C == 0;
    }

    u16 GetScene() const {
        return mStateMgr.GetState();
    }

protected:
    /**
     * @brief Flags of mSceneFlags
     */
    enum ESceneFlag {
        //! Keeps the scene for one frame more, never set
        ESceneFlag_Keep = 1 << 0,
    };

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
    u16 unk23C;                   // at 0x23C, always 0
    u16 mSceneFlags;              // at 0x23E, see ESceneFlag
};

//! @}

#endif
