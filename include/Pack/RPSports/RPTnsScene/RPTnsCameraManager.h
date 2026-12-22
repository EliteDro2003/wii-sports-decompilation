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
 */
class RPTnsCameraManager : public RP_DEBUG_STUB_2 {
public:
    enum { cCameraNum = 8 };

public:
    RPTnsCameraManager(int id);
    virtual ~RPTnsCameraManager(); // at 0x8

    void Reset();
    void Calc();
    /**
     * @brief Updates the camera after the objects
     */
    void CalcView();

    /**
     * @brief Changes the current camera
     *
     * @param id Camera
     * @param checkSame Whether to do nothing if the camera is current already
     */
    bool ChangeCamera(int id, BOOL checkSame);

    /**
     * @brief Moves the view in from the side of the screen
     */
    void StartSlide();

    /**
     * @brief Tests whether a sphere is in the view
     */
    bool IsVisible(const nw4r::math::VEC3* pPos, f32 radius) const;

public:
    int mId;                                // at 0x4
    RPGrpCamera* mpCamera;                  // at 0x8
    RPTnsCameraBase* mpCameras[cCameraNum]; // at 0xC
    RPTnsCameraBase* mpCurrent;             // at 0x2C
    RPTnsCameraBase* mpPrevious;            // at 0x30
    int mCurrentId;                         // at 0x34
    int mNextId;                            // at 0x38
    RPGrpView* mpView;                      // at 0x3C
    f32 unk40;                              // at 0x40, screen offset
    f32 unk44;                              // at 0x44, target of the offset
    f32 unk48;                              // at 0x48, speed of the offset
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
