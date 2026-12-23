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
    /**
     * @brief Updates the camera changer
     */
    void PreCalc();
    void Calc();
    /**
     * @brief Moves the cameras to the start of a shot
     *
     * @param player Player that takes the shot
     */
    void SetupShot(int player);

    /**
     * @brief Tests whether the course demo is active
     */
    bool IsDemo();
    /**
     * @brief Selects the camera animation of the course demo
     */
    void SetDemoAnim(RPGrpHandle handle, const char* pName, int end);
    void StartDemo();
    void StartResult();

    /**
     * @brief Makes the landing camera turn to a point
     */
    void SetPlaceTarget(const RPGolVec3* pTarget);

    /**
     * @name Shot camera
     */
    /**@{*/
    static void StartShot();
    /**
     * @brief Starts the shot camera with the close view of the player
     */
    static void StartPlayerView();
    static bool IsPlayerView();
    static void ToggleShotView();
    static void ResetShotView();
    static BOOL IsShot();
    /**
     * @brief Gets how low the shot camera is (0-1)
     */
    static f32 GetShotLowRate();
    /**@}*/

    /**
     * @brief Tests whether the camera follows the ball from the place of the
     * shot
     */
    static BOOL IsFollowing();
    static RPGolCameraMap* GetMap();

    RPGolCameraBase* GetCurrent() const {
        return mpCurrent;
    }
    // NOTE: Name is a guess
    RPGolCameraShot* GetShot() const {
        return mpShot;
    }

private:
    /**
     * @brief Changes the camera
     */
    void SetCamera(RPGolCameraBase* pCamera);

    virtual ~RPGolCameraManager(); // at 0x8

    // NOTE: The compiler would inline this into CreateInstance
    RPGolCameraManager() DECOMP_DONT_INLINE;

    RPGolCameraChanger* mpChanger; // at 0x4
    RPGolCameraBase* mpNext;       // at 0x8
    RPGolCameraBase* mpCurrent;    // at 0xC
    int unk10;                     // at 0x10
    int mShakeTimer;               // at 0x14, frames of the ball next to the cup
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
