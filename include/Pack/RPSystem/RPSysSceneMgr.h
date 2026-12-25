#ifndef RP_SYSTEM_SCENE_MGR_H
#define RP_SYSTEM_SCENE_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>
#include <Pack/RPSystem/RPSysScene.h>

#include <egg/core.h>

#include <nw4r/ut.h>

//! @addtogroup rp_system
//! @{

/**
 * @brief Pack Project scene manager: changes scenes, and ends or resets the
 * game when the system asks for it
 * @details It extends the EGG scene manager by the following:
 * - A choice of the kind of scene change, from the scene table of
 *   RPSysSceneCreator (changeNextSceneAfterFade).
 * - A second fader. The manager fader (mCurrentFader of EGG) covers the screen
 *   during a scene change. The scene fader is free for the current scene.
 * - A state for soft reset, return to the Wii Menu and shutdown. A request is
 *   only stored. updateState carries it out as soon as the manager fader is
 *   open and no NAND, disc or network task is running.
 */
class RPSysSceneMgr : public EGG::SceneManager {
    RP_SINGLETON_DECL_EX(RPSysSceneMgr);

public:
    virtual void calcCurrentScene() override; // at 0x10

    RPSysScene* getCurrentSceneRP() const;
    bool softReset(bool fromHBM);
    bool returnToMenu(bool fromHBM);
    bool shutdownSystem(bool fromHBM);
    bool isNormalState() const;
    bool isShutDownReserved() const;
    bool getReturnToMenu() const;
    void resetGuard();
    bool isApplicationEndReserved();
    bool isDvdErrorApplicationEnd();
    bool changeNextSceneAfterFade(s32 id, bool reconfigure = false);
    void resetFadeFrame();
    u16 getFadeFrame();
    void setFadeFrame(u16 frame);
    void resetFadeColor();
    nw4r::ut::Color getFadeColor();
    void setFadeColor(nw4r::ut::Color color);
    void setSceneFadeColor(nw4r::ut::Color color);
    EGG::Fader::EStatus getSceneStatus();
    void setSceneStatus(EGG::Fader::EStatus status);
    bool startMgrFadeIn();
    bool startSceneFadeIn();
    bool startSceneFadeOut();
    bool isDisplay();
    bool isBlank();
    bool isFadeOut();
    bool isTaskFinished();
    bool isSceneChangeEnable();
    bool calcSceneFader();
    void drawSceneFader();
    void drawMgrFader();
    void updateState();

private:
    /**
     * @brief Scene manager state
     */
    enum EState {
        EState_Normal,       //!< Normal operation
        EState_Guard,        //!< Soft reset under way, refuses new requests
        EState_SoftReset,    //!< Soft reset requested
        EState_ReturnToMenu, //!< Return to the Wii Menu requested
        EState_Shutdown      //!< Shutdown requested
    };

    //! The default fade duration, in frames
    static const int DEFAULT_FADE_FRAME = 20;

    //! The default fade color
    static const u32 DEFAULT_FADE_COLOR = nw4r::ut::Color::BLACK;

private:
    //! Manager state
    EState mState; // at 0x30
    //! Fader usable by the current scene
    EGG::ColorFader* mpSceneFader; // at 0x34
};

//! @}

#endif
