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
 * @brief Camera of the scenes before and after the fight
 * @details RPBoxCameraChanger starts its scenes.
 */
class RPBoxCameraEvent : public RPBoxCameraDemo {
public:
    /**
     * @brief Scenes, there is no scene 6
     */
    enum EScene {
        EScene_RoundStart = 1, //!< Flies to the ring as the boxers walk in
        EScene_Judge,          //!< From high beside the ring to the boxers
        EScene_Win,            //!< A boxer after a win
        EScene_Lose,           //!< The first boxer after a defeat
        EScene_Winner,         //!< The winner, or both boxers after a draw
        EScene_Draw = 7,       //!< Last view of EScene_Judge, for a double KO
        EScene_Turn,           //!< Turns around the ring behind the results
        EScene_Training,       //!< The player before a training
        EScene_10,             //!< Empty
        EScene_11,             //!< Empty
    };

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
 * @details Shows both boxers from random angles, nearer to one of them.
 */
class RPBoxCameraReplay : public RPBoxCameraDemo {
public:
    enum EScene {
        EScene_First = 1, //!< First replay
        EScene_Second,    //!< Second replay, nearer to the other boxer
    };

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
    f32 mDist;       // at 0x240, follows how far apart the heads look
    f32 mSide;       // at 0x244, 1 is nearer to boxer 0, -1 to boxer 1
    f32 mDistRate;   // at 0x248, random distance on top of mDist
    f32 mFocusStart; // at 0x24C, 0 is nearer to boxer 0, 1 nearer to boxer 1
    f32 mFocusEnd;   // at 0x250
    f32 mPitchStart; // at 0x254, angles in half turns
    f32 mYawStart;   // at 0x258
    f32 mPitchEnd;   // at 0x25C
    f32 mYawEnd;     // at 0x260
    nw4r::math::VEC3 mSceneTarget; // at 0x264, target at the start of the scene
};

/**
 * @brief Camera of one half of the screen before a match
 * @details The two halves show the boxers against each other.
 */
class RPBoxCameraSplit : public RPBoxCameraDemo {
public:
    enum EScene {
        EScene_Intro = 1, //!< The boxer from the front
    };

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
 * @brief Camera for the big screen of the hall
 * @details Changes between random shots of the boxers. RPBoxField shows its
 * picture in the hall, and starts the scenes.
 */
class RPBoxCameraHallScreen : public RPBoxCameraDemo {
public:
    enum EScene {
        EScene_Film = 1, //!< Films the boxers
        EScene_Stop,     //!< Does nothing, the screen shows a movie
    };

    /**
     * @brief What the camera shows
     */
    enum EShot {
        EShot_Both,     //!< Both boxers, from high above
        EShot_BothNear, //!< Both boxers, lower and nearer
        EShot_Head0,    //!< Head of the first boxer
        EShot_Head1,    //!< Head of the second boxer
    };

public:
    RPBoxCameraHallScreen();
    virtual ~RPBoxCameraHallScreen() {} // at 0x8

    virtual void Reset();                       // at 0x10
    virtual void VF_0x18();                     // at 0x18
    virtual void CalcScene(u16 no, f32 frame); // at 0x1C
    virtual int GetKind() const {              // at 0x20
        return 0;
    }

private:
    RPBoxStateMgr<EShot> mShotMgr; // at 0x240, its step is the turn direction
};

/**
 * @brief Owns the cameras of the scene that no boxer owns
 * @details RPBoxObjManager owns it. The cameras behind the boxers are
 * RPBoxCameraNormal.
 */
class RPBoxCameraManager : public RP_DEBUG_STUB_6 {
public:
    RPBoxCameraManager();
    virtual ~RPBoxCameraManager() {} // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void CalcPhysics();  // at 0x1C
    virtual void Entry();        // at 0x20
    virtual void Exit() {}       // at 0x24

public:
    RPBoxCameraDemo* mpEvent;      // at 0x10, before and after the fight
    RPBoxCameraDemo* mpReplay;     // at 0x14
    RPBoxCameraDemo* mpHallScreen; // at 0x18
    RPBoxCameraDemo* mpSplits[2];  // at 0x1C, cameras of the halves
};

//! @}

#endif
