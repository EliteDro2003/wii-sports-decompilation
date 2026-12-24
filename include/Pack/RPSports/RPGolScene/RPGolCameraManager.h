#ifndef RP_SPORTS_GOL_CAMERA_MANAGER_H
#define RP_SPORTS_GOL_CAMERA_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;
class RPGolCameraChanger;
class RPGolCameraDemo;
class RPGolCameraMap;
class RPGolCameraPlace;
class RPGolCameraPursuit;
class RPGolCameraResult;
class RPGolCameraShot;
class RPGolCameraStatic;
class RPGolCameraTilt;
class RPGolCameraZoom;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of every golf camera
 * @details One camera at a time shows the course. The sequences start the shot,
 * demo and result cameras. During a shot, PreCalc changes the camera on its
 * own:
 * - RPGolCameraShot stands behind the player.
 * - RPGolCameraPursuit takes over on the green, if the shot goes to the pin.
 * - RPGolCameraZoom takes over from the shot camera when the ball is far away.
 * - RPGolCameraPlace shows the end of the shot from a place next to it.
 *
 * Three more cameras belong to other views: the map, the power gauge (static)
 * and the wind (tilt).
 *
 * The manager also shakes the screen when a ball that nearly missed falls into
 * the cup, see Calc.
 */
class RPGolCameraManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolCameraManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void PreCalc();
    void Calc();
    void SetupShot(BOOL retry);

    bool IsDemo();
    void SetDemoAnim(RPGrpHandle handle, const char* pName, int end);
    void StartDemo();
    void StartResult();

    void SetPlaceTarget(const RPGolVec3* pTarget);

    /**
     * @name Shot camera
     */
    /**@{*/
    static void StartShot();
    static void StartPlayerView();
    static bool IsPlayerView();
    static void ToggleShotView();
    static void ResetShotView();
    static BOOL IsShot();
    static f32 GetShotLowRate();
    /**@}*/

    static BOOL IsFollowing();
    static RPGolCameraMap* GetMap();

    RPGolCameraBase* GetCurrent() const {
        return mpCurrent;
    }
    RPGolCameraShot* GetShot() const {
        return mpShot;
    }

private:
    void SetCamera(RPGolCameraBase* pCamera);

    virtual ~RPGolCameraManager(); // at 0x8

    // NOTE: The compiler would inline this into CreateInstance
    RPGolCameraManager() DECOMP_DONT_INLINE;

    RPGolCameraChanger* mpChanger; // at 0x4
    RPGolCameraBase* mpNext;       // at 0x8, see SetCamera
    RPGolCameraBase* mpCurrent;    // at 0xC, see SetCamera
    int unk10;                     // at 0x10, not used
    int mShakeTimer;               // at 0x14, see SHAKE_RIM_FRAME
    RPGolCameraShot* mpShot;       // at 0x18
    RPGolCameraZoom* mpZoom;       // at 0x1C
    RPGolCameraResult* mpResult;   // at 0x20
    RPGolCameraPlace* mpPlace;     // at 0x24
    RPGolCameraPursuit* mpPursuit; // at 0x28
    RPGolCameraDemo* mpDemo;       // at 0x2C
    RPGolCameraMap* mpMap;         // at 0x30
    RPGolCameraStatic* mpStatic;   // at 0x34
    RPGolCameraTilt* mpTilt;       // at 0x38

    static RPGolCameraManager* spInstance;
};

//! @}

#endif
