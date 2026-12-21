#ifndef RP_SPORTS_COMMON_PARTY_MENU_BG_MODEL_H
#define RP_SPORTS_COMMON_PARTY_MENU_BG_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPSportsUtlModel.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpModel;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Background model of the Wii Play (party pack) menus
 * @details Draws "PT_menu_BG_model" through its own view, camera and screen.
 * Optionally adds a TV model whose animation turns to the selected game.
 */
class RPSportsPTMenuBgModel : public RPSportsUtlModel {
public:
    /**
     * @brief Creates the singleton instance
     *
     * @param viewNo Renderer view to create
     * @param drawScene Model scene to draw into
     * @param hasTv Whether to also draw the TV model
     */
    static void CreateInstance(u8 viewNo, u8 drawScene, bool hasTv);

    /**
     * @brief Destroys the singleton instance
     */
    static void DestroyInstance();

    static RPSportsPTMenuBgModel* GetInstance() {
        return spInstance;
    }

    RPSportsPTMenuBgModel(u8 viewNo, u8 drawScene, bool hasTv);
    virtual ~RPSportsPTMenuBgModel();

    /**
     * @brief Loads the models and their animations
     */
    void LoadResource();

    /**
     * @brief Resets the camera, the transform and the animations
     *
     * @param game Game that the TV model turns to (9 for none)
     */
    void Reset(s32 game);

    /**
     * @brief Updates the camera and the models
     */
    void Update();

private:
    void UpdateTv();

private:
    static RPSportsPTMenuBgModel* spInstance;

    u8 mViewNo;              // at 0x60
    u8 mDrawScene;           // at 0x61
    bool mHasTv;             // at 0x62
    s32 mGame;               // at 0x64
    f32 mTvFrame;            // at 0x68
    f32 mTvRate;             // at 0x6C
    RPGrpModel* mpBgModel;   // at 0x70
    RPGrpModel* mpTvModel;   // at 0x74
    RPGrpCamera* mpCamera;   // at 0x78
};

//! @}

#endif
