#ifndef RP_SPORTS_COMMON_PHYSICAL_MENU_SCENE_H
#define RP_SPORTS_COMMON_PHYSICAL_MENU_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSysScene.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpScreen;
class RPSportsLytMenuFrame;
class RPSportsLytPhysicalMenu;
class RPSportsMenuBgModel;
class RPSysLayout;
class RPSysLytResAccessor;

// NOTE: Only the class name is official. The member names are guesses.

/**
 * @brief Sports Pack Wii Fitness menu scene
 * @details Shows the past results and the button that starts a fitness test.
 * RPSportsLytPhysicalMenu handles the input, chooses the events and changes to
 * the preview of the first event. The scene draws it and changes to the main
 * menu when the player goes back.
 */
class RPSportsPhysicalMenuScene : public RPSysScene {
public:
    virtual ~RPSportsPhysicalMenuScene(); // at 0x8

    virtual void UserDraw(); // at 0x5C

    virtual void Configure();    // at 0x44
    virtual void LoadResource(); // at 0x48
    virtual void Reset();        // at 0x4C
    virtual void Calculate();    // at 0x50
    virtual void Exit();         // at 0x54

private:
    //! Fitness menu layout
    RPSportsLytPhysicalMenu* mpMenuLyt; // at 0x44
    //! Menu frame layout. It is never loaded or drawn
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x48
    //! Screen of the background layout, the menu and the graphs
    RPGrpScreen* mpScreen; // at 0x4C
    //! Layout resource accessor (not used)
    RPSysLytResAccessor* mpResAccessor; // at 0x50
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x54
    //! Menu background layout
    RPSysLayout* mpBgLayout; // at 0x58
};

//! @}

#endif
