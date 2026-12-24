#ifndef RP_SYSTEM_SCENE_H
#define RP_SYSTEM_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>

#include <egg/core.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPSysCommonObject;

/**
 * @brief Base class of all scenes: the games, the menus, the title and the logo
 *
 * RPSysSceneCreator creates a scene, and RPSysSceneMgr runs it. A scene has its
 * own heap, renderer and effect creator. The screens of a pack override the
 * lifecycle hooks below. They run in this order:
 *
 *   enter:  Configure, LoadResource (on the DVD thread), Reset
 *   calc:   Calculate, but not while the game is paused
 *   reinit: Reset, when the same scene starts again
 *   exit:   Exit
 */
class RPSysScene : public EGG::Scene, public IRPGrpDrawObject {
    friend class RPSysSceneCreator;

public:
    /**
     * @brief Result of VF_0x3C. Its use is unknown
     */
    struct UnkStruct {
        u32 unk0;
        UnkStruct() : unk0(0) {}
    };

public:
    RPSysScene();

    /**
     * @name Internal events
     * @brief These functions are internal, and should not be overriden.
     */
    /**@{*/
    virtual void calc() override;                  // at 0xC
    virtual void draw() override;                  // at 0x10
    virtual void enter() override;                 // at 0x14
    virtual void exit() override;                  // at 0x18
    virtual void reinit() override;                // at 0x1C
    virtual void incoming_childDestroy() override; // at 0x20
    virtual void outgoing_childCreate() override;  // at 0x24
    /**@}*/

    /**
     * @name Lifecycle hooks
     * @brief These functions are mostly empty stubs, and should be overridden
     * to provide scene functionality.
     */
    /**@{*/
    /**
     * @brief Unknown. No scene overrides it, and no call is known
     */
    virtual UnkStruct& VF_0x3C() {
        return sUnkStruct;
    } // at 0x3C

    /**
     * @brief Pause callback of the pause menu and the HOME Menu
     *
     * @param enter Whether the pause begins (true) or ends (false)
     */
    virtual void pauseCallBack(bool /* enter */) {} // at 0x40

    /**
     * @brief Initializes the scene's state for the first time
     */
    virtual void Configure() {} // at 0x44

    /**
     * @brief Loads the scene's required assets, on the DVD thread
     */
    virtual void LoadResource() {} // at 0x48

    /**
     * @brief Sets the scene's state for a start, also for each later restart
     */
    virtual void Reset() {} // at 0x4C

    /**
     * @brief Updates the scene's state
     */
    virtual void Calculate() {} // at 0x50

    /**
     * @brief Exits the scene
     */
    virtual void Exit() {} // at 0x54

    /**
     * @brief Runs an asynchronous task on the DVD thread, after setTaskAsync
     */
    virtual void taskAsync() {} // at 0x58
    /**@}*/

    bool isSceneDisplay() const;
    bool isSceneBlank() const;
    bool isSceneChangeEnable() const;
    bool isNandAccessEnable() const;

    void setFadeFrame(u16 frame);
    nw4r::ut::Color getFadeColor() const;
    void setFadeColor(nw4r::ut::Color color);
    void setSceneFadeColor(nw4r::ut::Color color);
    bool startFadeIn();
    bool startFadeOut();

    void setDimming(bool enable);

    void setCreatorSceneID(s32 id);
    s32 getCreatorSceneID() const;

    /**
     * @brief Accesses the scene's effect creator
     */
    RPSysEffectCreator* getEffectCreator() const {
        return mpEffectCreator;
    }

    /**
     * @brief Gets the scene's renderer
     */
    RPGrpRenderer* getRenderer() const {
        return mpRenderer;
    }

    void setChildScene();

    void drawTimeStamp(nw4r::ut::Color color);

    void setTaskAsync();
    bool isTaskAsyncFinish() const;

private:
    DECOMP_INLINE void incomingScene();
    void outgoingScene();
    void exitScenePost();

    void init();

    void loadUpdate();

    void initTaskAsync();
    void enableLoadMessage();
    void load();
    void loadMessage();

    void updateDvdEndMessage();
    void updateNandEndMessage();

    static void loadResourceFunc(void* pArg);
    static void taskAsyncFunc(void* pArg);

private:
    /**
     * @brief Scene flags
     */
    enum {
        EFlag_LoadMessage,      //!< Display "Now Loading" message
        EFlag_TaskAsyncSet,     //!< The scene requested an asynchronous task
        EFlag_TaskAsyncRunning, //!< The asynchronous task is running
        EFlag_IsParent,         //!< The next scene becomes a child of this one
    };

private:
    static UnkStruct sUnkStruct;

    //! Scene renderer
    RPGrpRenderer* mpRenderer; // at 0x2C
    //! Common draw functionality
    RPSysCommonObject* mpCommonObject; // at 0x30
    //! Scene effect creator
    RPSysEffectCreator* mpEffectCreator; // at 0x34
    //! Scene heap
    EGG::Heap* mpSceneHeap; // at 0x38
    //! Scene flags
    EGG::TBitFlag<u32> mFlags; // at 0x3C
    //! ID of the scene that was active before this one. -1 at boot
    s32 mCreatorSceneID; // at 0x40
};

//! @}

#endif
