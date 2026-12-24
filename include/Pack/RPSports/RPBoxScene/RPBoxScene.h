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
 * @details Owns every manager of the scene and calls them in order, once per
 * frame. The other classes reach each other through GetInstance.
 *
 * NOTE: Only the class name and the overridden functions are official. The
 * rest are guesses.
 */
class RPBoxScene : public RPSportsBaseScene {
public:
    /**
     * @brief Views of the scene
     * @details Each one has its own screen. RPBoxCameraChanger turns them on
     * and off, and OnCalculate does it for EView_HallScreen.
     */
    enum EView {
        EView_Audience,   //!< Draws the textures of the spectators
        EView_HallScreen, //!< Draws the texture of the big screen in the hall
        EView_Main,       //!< Whole screen
        EView_Left,       //!< Left half, for the first player
        EView_Right,      //!< Right half, for the second player
        EView_2DLeft,     //!< Layouts of the first player
        EView_2DRight,    //!< Layouts of the second player
        EView_2D,         //!< Layouts over the whole screen

        EView_Max
    };

    /**
     * @brief Draw path presets, see SetDrawPath
     */
    enum EDrawPath {
        EDrawPath_Normal,   //!< Depth of field in a replay
        EDrawPath_Training, //!< No depth of field
        EDrawPath_Off,      //!< For the views that draw a texture
        EDrawPath_Title,    //!< Same as training, without mIsXluSnap
    };

    /**
     * @brief Flags
     */
    enum {
        EFlag_0 = 1 << 0,        //!< Set at creation, never read
        EFlag_Training = 1 << 3, //!< One of the training modes runs
        EFlag_Title = 1 << 5,    //!< RPBoxMain is in its first state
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

    BOOL IsEvenFrame(u8 no) const;
    f32 GetFrameStep() const;

    void SetDrawPath(EDrawPath path);

    static void* GetCommonFile(const char* pName);
    static void* GetStageFile(const char* pName);
    static void* GetStageFile2(const char* pName);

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
    int unkF8;                           // at 0xF8, set to 0, never read
    BOOL mIsXluSnap;                     // at 0xFC, see SetDrawPath
    u16 mFlags;                          // at 0x100
    u32 mFrame;                          // at 0x104, frames since the reset
    u32 unk108;                          // at 0x108, same as mFrame, never read

private:
    static RPBoxScene* spInstance;
};

//! @}

#endif
