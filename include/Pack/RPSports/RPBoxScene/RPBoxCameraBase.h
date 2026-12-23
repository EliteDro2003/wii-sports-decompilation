#ifndef RP_SPORTS_BOX_CAMERA_BASE_H
#define RP_SPORTS_BOX_CAMERA_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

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
     * @brief One end of a camera move
     */
    struct Place {
        int type;             // at 0x0, which one of the parts below is used
        u32 lookAt[0x24 / 4]; // at 0x4, target, position and up vector
        u32 other[0x1C / 4];  // at 0x28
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

    void SetScreen(RPGrpScreen* pScreen) {
        mpScreen = pScreen;
    }

protected:
    BOOL mIsMove;          // at 0x178
    int unk17C;            // at 0x17C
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
 * @details Its functions are in the unit of RPBoxCameraManager. Every name is
 * a guess.
 */
class RPBoxCameraDemo : public RPBoxCameraBase {
public:
    RPBoxCameraDemo();
    virtual ~RPBoxCameraDemo() {} // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14

    virtual void VF_0x18();              // at 0x18
    virtual void CalcScene(u16 no) = 0;  // at 0x1C
    virtual void VF_0x20() = 0;          // at 0x20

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
    int unk220;                   // at 0x220
    RPBoxStateMgr<u16> mStateMgr; // at 0x224
    u16 unk23C;                   // at 0x23C
};

//! @}

#endif
