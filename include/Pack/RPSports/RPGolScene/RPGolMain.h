#ifndef RP_SPORTS_GOL_MAIN_H
#define RP_SPORTS_GOL_MAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolScene;
class RPSportsFxSetter;
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Creates, updates and destroys every golf manager
 */
class RPGolMain : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolMain* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Creates the managers
     */
    void Configure();
    void LoadResource();
    void Reset();
    /**
     * @brief Sets up the first turn, once every manager is reset
     */
    void SetupFirst();
    /**
     * @brief Prepares every manager for the next shot
     *
     * @param retry Whether the last shot does not count
     */
    void SetupShot(BOOL retry);
    void Calc();
    /**
     * @brief Destroys the managers and stops the rumble
     */
    void Exit();
    void UserDraw();

    void EnablePause();
    void DisablePause();

    bool IsStop() const {
        return mIsStop;
    }
    void SetStop(bool stop) {
        mIsStop = stop;
    }
    void SetHideGauge(bool enable) {
        mIsHideGauge = enable;
    }
    // NOTE: Name is a guess.
    bool IsHideGauge() const {
        return mIsHideGauge;
    }
    void SetScene(RPGolScene* pScene) {
        mpScene = pScene;
    }
    RPSysMessage* GetMessage() const {
        return mpMessage;
    }

private:
    RPGolMain();
    virtual ~RPGolMain(); // at 0x8

    RPGolScene* mpScene;          // at 0x4
    RPSportsFxSetter* mpFxSetter; // at 0x8
    RPSysMessage* mpMessage;      // at 0xC
    bool mIsStop;                 // at 0x10, stops the game but not the models
    bool mIsHideGauge;                   // at 0x11, hides the gauge

    static RPGolMain* spInstance;
};

//! @}

#endif
