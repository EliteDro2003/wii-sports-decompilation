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
    //! Menu frame layout
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x48
    //! Screen of the background and the menu
    RPGrpScreen* mpScreen; // at 0x4C
    //! Layout resource accessor
    RPSysLytResAccessor* mpResAccessor; // at 0x50
    //! Menu background model
    RPSportsMenuBgModel* mpBgModel; // at 0x54
    //! Menu background layout
    RPSysLayout* mpBgLayout; // at 0x58
};

//! @}

#endif
