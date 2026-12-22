#ifndef RP_SPORTS_GOL_CAMERA_MANAGER_H
#define RP_SPORTS_GOL_CAMERA_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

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
    BOOL IsDemo();

    RPGolCameraBase* GetCurrent() const {
        return mpCurrent;
    }

    /**
     * @brief Changes the camera
     */
    void SetCamera(RPGolCameraBase* pCamera);

private:
    virtual ~RPGolCameraManager(); // at 0x8

    RPGolCameraManager();

    RPGolCameraChanger* mpChanger; // at 0x4
    RPGolCameraBase* mpNext;       // at 0x8
    RPGolCameraBase* mpCurrent;    // at 0xC
    int unk10;                     // at 0x10
    int unk14;                     // at 0x14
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
