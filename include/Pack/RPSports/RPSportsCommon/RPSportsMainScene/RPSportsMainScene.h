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
 * @brief Sports Pack main menu scene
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
    //! Screen of the menu background
    RPGrpScreen* mpScreen; // at 0x44
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x48
    //! Wii Sports logo model
    RPSportsLogoModel* mpLogoModel; // at 0x4C
    //! Menu background layout
    RPSysLayout* mpBgLayout; // at 0x50
    //! Menu frame layout
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x54
};

//! @}

#endif
