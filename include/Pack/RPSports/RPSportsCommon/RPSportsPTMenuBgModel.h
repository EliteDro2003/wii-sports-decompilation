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
 * @details The model is "PT_menu_BG_model", with its own 3D view, camera and
 * screen. An optional TV model has an animation that stops at the selected
 * game.
 *
 * Wii Sports does not use the class: the player select scene creates it,
 * without the TV, only when the pack is not the Sports Pack.
 */
class RPSportsPTMenuBgModel : public RPSportsUtlModel {
public:
    //! Number of party games, also stands for "no game"
    enum { GAME_NUM = 9 };

public:
    static void CreateInstance(u8 viewNo, u8 drawScene, bool hasTv);
    static void DestroyInstance();

    static RPSportsPTMenuBgModel* GetInstance() {
        return spInstance;
    }

    RPSportsPTMenuBgModel(u8 viewNo, u8 drawScene, bool hasTv);
    virtual ~RPSportsPTMenuBgModel();

    void LoadResource();
    void Reset(s32 game);
    void Update();

private:
    void UpdateTv();

private:
    static RPSportsPTMenuBgModel* spInstance;

    u8 mViewNo;            // at 0x60, renderer view
    u8 mDrawScene;         // at 0x61, model scene
    bool mHasTv;           // at 0x62
    s32 mGame;             // at 0x64, selected game (GAME_NUM for none)
    f32 mTvFrame;          // at 0x68, start frame of the TV animation
    f32 mTvRate;           // at 0x6C, rate of the TV animation
    RPGrpModel* mpBgModel; // at 0x70
    RPGrpModel* mpTvModel; // at 0x74
    RPGrpCamera* mpCamera; // at 0x78
};

//! @}

#endif
