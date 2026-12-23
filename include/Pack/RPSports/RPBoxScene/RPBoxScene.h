#ifndef RP_SPORTS_BOX_SCENE_H
#define RP_SPORTS_BOX_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxCameraChanger;
class RPBoxDirector;
class RPBoxMain;
class RPBoxObjManager;
class RPBoxReplay;
class RPBoxSlowManager;
class RPBoxSound;
class RPGrpScreen;
class RPGrpView;

/**
 * @brief Sports Pack Boxing scene
 * @details Owns every manager of the scene. The other classes reach each other
 * through GetInstance.
 *
 * NOTE: Only the class name and the overridden functions are official. The
 * rest are guesses.
 */
class RPBoxScene : public RPSportsBaseScene {
public:
    /**
     * @brief Views of the scene
     * @details Each one has its own screen.
     */
    enum EView {
        EView_0,      //!< Draws one capture (guess)
        EView_1,      //!< Draws another capture, every second frame (guess)
        EView_Main,   //!< Whole screen
        EView_Left,   //!< Left half, for the first player
        EView_Right,  //!< Right half, for the second player
        EView_2DLeft, //!< Layouts of the first player
        EView_2DRight, //!< Layouts of the second player
        EView_2D,     //!< Layouts over the whole screen

        EView_Max
    };

    /**
     * @brief Draw path presets, see SetDrawPath
     */
    enum EDrawPath {
        EDrawPath_Normal,
        EDrawPath_Training,
        EDrawPath_Off,
        EDrawPath_Title, //!< Before the match starts (guess)
    };

    /**
     * @brief Flags
     */
    enum {
        EFlag_0 = 1 << 0,        //!< Set at creation
        EFlag_Training = 1 << 3, //!< One of the training modes runs
        EFlag_Title = 1 << 5,    //!< The main class is in its first state
    };

public:
    static RPBoxScene* GetInstance() {
        return spInstance;
    }

    /**
     * @brief Destructor
     */
    virtual ~RPBoxScene(); // at 0x8

    virtual void OnConfigure() override;    // at 0x5C
    virtual void OnLoadResource() override; // at 0x60
    virtual void OnReset() override;        // at 0x64
    virtual void OnCalculate() override;    // at 0x68
    virtual void OnUserDraw() override;     // at 0x6C
    virtual void OnExit() override;         // at 0x74

    /**
     * @brief Tests whether this is an even frame, the argument is not used
     */
    BOOL IsEvenFrame(u8 no) const;
    /**
     * @brief Gets the game speed, also during a replay
     */
    f32 GetFrameStep() const;

    /**
     * @brief Turns draw paths on or off for the current view
     */
    void SetDrawPath(EDrawPath path);

    /**
     * @brief Gets a file from the Sports common archive
     */
    static void* GetCommonFile(const char* pName);
    /**
     * @brief Gets a file from the Boxing stage archive
     */
    static void* GetStageFile(const char* pName);
    /**
     * @brief Gets a file from the Boxing stage archive, same as GetStageFile
     */
    static void* GetStageFile2(const char* pName);

    /**
     * @brief Does nothing, RPBoxMain calls it
     */
    void Stub_802CAD10();

    RPBoxObjManager* GetObjManager() const {
        return mpObjManager;
    }
    RPBoxCameraChanger* GetCameraChanger() const {
        return mpCameraChanger;
    }
    RPBoxSound* GetSound() const {
        return mpSound;
    }
    RPBoxSlowManager* GetSlowManager() const {
        return mpSlowManager;
    }
    /**
     * @brief Turns on the snapshot behind translucent models
     */
    void SetXluSnap(BOOL enable) {
        mIsXluSnap = enable;
    }

    BOOL IsXluSnap() const {
        return mIsXluSnap;
    }

    RPBoxMain* GetMain() const {
        return mpMain;
    }
    RPBoxReplay* GetReplay() const {
        return mpReplay;
    }
    RPBoxDirector* GetDirector() const {
        return mpDirector;
    }

    RPGrpView* GetView(int i) const {
        return mpViews[i];
    }
    RPGrpScreen* GetScreen(int i) const {
        return mpScreens[i];
    }

private:
    void CreateView();

public:
    RPBoxObjManager* mpObjManager;       // at 0x9C
    RPBoxCameraChanger* mpCameraChanger; // at 0xA0
    RPBoxSound* mpSound;                 // at 0xA4
    RPBoxSlowManager* mpSlowManager;     // at 0xA8
    RPBoxMain* mpMain;                   // at 0xAC
    RPBoxReplay* mpReplay;               // at 0xB0
    RPBoxDirector* mpDirector;           // at 0xB4
    RPGrpView* mpViews[EView_Max];       // at 0xB8
    RPGrpScreen* mpScreens[EView_Max];   // at 0xD8
    int unkF8;                           // at 0xF8
    BOOL mIsXluSnap;                     // at 0xFC, see SetDrawPath
    u16 mFlags;                          // at 0x100
    u32 mFrame;                          // at 0x104
    u32 unk108;                          // at 0x108, also counts frames

private:
    static RPBoxScene* spInstance;
};

//! @}

#endif
