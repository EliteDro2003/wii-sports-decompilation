#ifndef RP_SPORTS_TNS_CAMERA_MANAGER_H
#define RP_SPORTS_TNS_CAMERA_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpView;
class RPTnsCameraBase;
class RPTnsCameraDemo;
class RPTnsCameraGameSet;
class RPTnsCameraIntro;
class RPTnsCameraNormal;
class RPTnsCameraPlace;
class RPTnsCameraReplay;
class RPTnsCameraResult;
class RPTnsCameraSelect;
class RPUtlViewClipper;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the cameras of one view
 *
 * @details RPTnsDrawManager has two. View 0 fills the screen, or its left half
 * when the screen is split. View 1 is the right half.
 *
 * ChangeCamera picks the current camera, and the change happens in the next
 * Calc. CalcView copies the view of the current camera to the renderer.
 */
class RPTnsCameraManager : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Cameras, for ChangeCamera
     */
    enum ECamera {
        ECamera_Normal,  //!< In play
        ECamera_Select,  //!< Position select
        ECamera_Place,   //!< Never picked
        ECamera_Replay,  //!< Replay of a point
        ECamera_Intro,   //!< Player before a training game
        ECamera_Result,  //!< Results of a match
        ECamera_Demo,    //!< Moved with the D-pad
        ECamera_GameSet, //!< Winners and losers

        cCameraNum
    };

public:
    RPTnsCameraManager(int id);
    virtual ~RPTnsCameraManager(); // at 0x8

    void Reset();
    void Calc();
    void CalcView();

    bool ChangeCamera(int id, BOOL checkSame);

    void StartSlide();

    bool IsVisible(const nw4r::math::VEC3* pPos, f32 radius);

public:
    int mId;                                // at 0x4, view
    RPGrpCamera* mpCamera;                  // at 0x8
    RPTnsCameraBase* mpCameras[cCameraNum]; // at 0xC
    RPTnsCameraBase* mpCurrent;             // at 0x2C
    RPTnsCameraBase* mpPrevious;            // at 0x30
    int mCurrentId;                         // at 0x34, see ECamera
    int mNextId;                            // at 0x38, or -1 for no change
    RPGrpView* mpView;                      // at 0x3C
    f32 mSlideOffset;                       // at 0x40, follows mSlideTarget
    f32 mSlideTarget;                       // at 0x44, goes to 0
    f32 mSlideSpeed;                        // at 0x48, of mSlideTarget
    RPUtlViewClipper* mpViewClipper;        // at 0x4C
    RPTnsCameraNormal* mpCameraNormal;      // at 0x50
    RPTnsCameraSelect* mpCameraSelect;      // at 0x54
    RPTnsCameraPlace* mpCameraPlace;        // at 0x58
    RPTnsCameraReplay* mpCameraReplay;      // at 0x5C
    RPTnsCameraIntro* mpCameraIntro;        // at 0x60
    RPTnsCameraResult* mpCameraResult;      // at 0x64
    RPTnsCameraDemo* mpCameraDemo;          // at 0x68
    RPTnsCameraGameSet* mpCameraGameSet;    // at 0x6C
};

//! @}

#endif
