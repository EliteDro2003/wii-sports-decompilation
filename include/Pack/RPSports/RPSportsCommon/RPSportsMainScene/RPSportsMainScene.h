#ifndef RP_SPORTS_COMMON_MAIN_SCENE_H
#define RP_SPORTS_COMMON_MAIN_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLogoModel;
class RPSportsLytMenuFrame;
class RPSportsMenuBgModel;
class RPSysLayout;

// NOTE: Only the class name is official. The member names are guesses.

/**
 * @brief Main menu scene of Wii Sports
 * @details It shows the menu background, the logo, the frame and the main menu
 * itself (RPSportsLytTopMenu). The menu chooses the next scene: the player
 * select scene comes first, and then the sport, the training menu or the
 * fitness test menu.
 */
class RPSportsMainScene : public RPSysScene {
public:
    virtual ~RPSportsMainScene(); // at 0x8

    virtual void UserDraw(); // at 0x5C

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54

private:
    //! Screen of the 2D view with the layouts
    RPGrpScreen* mpScreen; // at 0x44
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x48
    //! Logo model, follows the logo pane of the frame
    RPSportsLogoModel* mpLogoModel; // at 0x4C
    //! Background layout, drawn behind the menu
    RPSysLayout* mpBgLayout; // at 0x50
    //! Menu frame, updated and drawn by RPSportsLytTopMenu
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x54
};

//! @}

#endif
