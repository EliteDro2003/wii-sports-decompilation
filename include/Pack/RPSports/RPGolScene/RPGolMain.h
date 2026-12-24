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
 * @details RPGolScene owns the only instance and passes its events on to it.
 * The game itself runs in the managers. RPGolSequenceManager directs them.
 */
class RPGolMain : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolMain* GetInstance() {
        return spInstance;
    }

    void Configure();
    void LoadResource();
    void Reset();
    void SetupFirst();
    void SetupShot(BOOL retry);
    void Calc();
    void Exit();
    void UserDraw();

    void EnablePause();
    void DisablePause();

    bool IsStop() const {
        return mIsStop;
    }
    /**
     * @brief Stops the players, the ball, the cameras and the course
     * @details The layouts, the sequence and the models still get their
     * updates.
     */
    void SetStop(bool stop) {
        mIsStop = stop;
    }
    /**
     * @brief Hides the power gauge for the results
     */
    void SetHideGauge(bool hide) {
        mIsHideGauge = hide;
    }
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
    bool mIsStop;                 // at 0x10, see SetStop
    bool mIsHideGauge;            // at 0x11

    static RPGolMain* spInstance;
};

//! @}

#endif
