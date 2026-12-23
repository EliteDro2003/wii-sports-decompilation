#ifndef RP_SPORTS_BOX_CAMERA_MANAGER_H
#define RP_SPORTS_BOX_CAMERA_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera of the introduction, the knockdowns and the result
 */
class RPBoxCameraEvent : public RPBoxCameraDemo {
public:
    RPBoxCameraEvent();
    virtual ~RPBoxCameraEvent() {} // at 0x8

    virtual void Reset();                       // at 0x10
    virtual void VF_0x18();                     // at 0x18
    virtual void CalcScene(u16 no, f32 frame); // at 0x1C
    virtual int GetKind() const {              // at 0x20
        return 2;
    }
};

/**
 * @brief Camera of the replays
 */
class RPBoxCameraReplay : public RPBoxCameraDemo {
public:
    RPBoxCameraReplay();
    virtual ~RPBoxCameraReplay() {} // at 0x8

    virtual void Reset();                       // at 0x10
    virtual void VF_0x18();                     // at 0x18
    virtual void CalcScene(u16 no, f32 frame); // at 0x1C
    virtual int GetKind() const {              // at 0x20
        return 1;
    }

private:
    f32 mDist;        // at 0x240
    f32 mSide;        // at 0x244, -1 or 1
    f32 mDistRate;    // at 0x248
    f32 mFocusStart;  // at 0x24C, 0 is the first boxer, 1 the second one
    f32 mFocusEnd;    // at 0x250
    f32 mPitchStart;  // at 0x254, angles in half turns
    f32 mYawStart;    // at 0x258
    f32 mPitchEnd;    // at 0x25C
    f32 mYawEnd;      // at 0x260
    nw4r::math::VEC3 mLastTarget; // at 0x264
};

/**
 * @brief Camera of one half in the introduction of the boxers
 */
class RPBoxCameraSplit : public RPBoxCameraDemo {
public:
    RPBoxCameraSplit(u8 boxer);
    virtual ~RPBoxCameraSplit() {} // at 0x8

    virtual void Reset();                       // at 0x10
    virtual void VF_0x18();                     // at 0x18
    virtual void CalcScene(u16 no, f32 frame); // at 0x1C
    virtual int GetKind() const {              // at 0x20
        return 3;
    }
};

/**
 * @brief Camera of the title view, wanders around the boxers
 */
class RPBoxCameraIdle : public RPBoxCameraDemo {
public:
    /**
     * @brief What the camera shows
     */
    enum EShot {
        EShot_Both,     //!< Both boxers, from high above
        EShot_BothNear, //!< Both boxers
        EShot_Head0,    //!< Head of the first boxer
        EShot_Head1,    //!< Head of the second boxer
    };

public:
    RPBoxCameraIdle();
    virtual ~RPBoxCameraIdle() {} // at 0x8

    virtual void Reset();                       // at 0x10
    virtual void VF_0x18();                     // at 0x18
    virtual void CalcScene(u16 no, f32 frame); // at 0x1C
    virtual int GetKind() const {              // at 0x20
        return 0;
    }

private:
    RPBoxStateMgr<EShot> mShotMgr; // at 0x240, the step is a random direction
};

/**
 * @brief Owns the cameras of the scene
 */
class RPBoxCameraManager : public RP_DEBUG_STUB_6 {
public:
    RPBoxCameraManager();
    virtual ~RPBoxCameraManager() {} // at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24() {} // at 0x24

public:
    RPBoxCameraDemo* mpDemo;       // at 0x10, intro, down and result scenes
    RPBoxCameraDemo* mpReplay;     // at 0x14
    RPBoxCameraDemo* unk18;        // at 0x18, camera of the first view
    RPBoxCameraDemo* mpSplits[2];  // at 0x1C, cameras of the halves
};

//! @}

#endif
